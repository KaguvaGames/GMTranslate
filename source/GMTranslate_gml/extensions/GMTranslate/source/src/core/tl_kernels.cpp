#include "tl_kernels.h"

#include <cstring>

#if defined(_M_X64) || defined(__x86_64__)
#define TL_X86 1
#include <immintrin.h>
#if defined(_MSC_VER) && !defined(__clang__)
#include <intrin.h>
#define TL_TARGET(x)
#else
#include <cpuid.h>
#define TL_TARGET(x) __attribute__((target(x)))
#endif
#elif defined(__ARM_NEON) || defined(__aarch64__) || defined(_M_ARM64)
#define TL_NEON 1
#include <arm_neon.h>
#if defined(__APPLE__)
#include <sys/sysctl.h>
#elif defined(__linux__)
#include <sys/auxv.h>
#endif
#elif defined(__wasm_simd128__)
#define TL_WASM 1
#include <wasm_simd128.h>
#endif

namespace tl {

static inline const int8_t* row_at(const int8_t* w, const uint32_t* index, int r, int n) {
  return w + static_cast<size_t>(index ? index[r] : static_cast<uint32_t>(r)) * static_cast<size_t>(n);
}

static inline int32_t tail(const int8_t* a, const int8_t* w, int i, int n) {
  int32_t s = 0;
  for (; i < n; ++i) s += static_cast<int32_t>(a[i]) * w[i];
  return s;
}

void dot_rows_plain(const int8_t* a, const int8_t* w, const uint32_t* index, int rows, int n, int32_t* out) {
  for (int r = 0; r < rows; ++r) out[r] = tail(a, row_at(w, index, r, n), 0, n);
}

#if TL_X86
// |a| * (w with the sign of a): two products of at most 127 * 127 always fit 16 bits, so nothing is ever cut off.
TL_TARGET("ssse3")
static void rows_ssse3(const int8_t* a, const int8_t* w, const uint32_t* index, int rows, int n, int32_t* out) {
  const __m128i one = _mm_set1_epi16(1);
  const int m = n & ~15;
  for (int r = 0; r < rows; ++r) {
    const int8_t* p = row_at(w, index, r, n);
    __m128i s = _mm_setzero_si128();
    for (int i = 0; i < m; i += 16) {
      const __m128i x = _mm_loadu_si128(reinterpret_cast<const __m128i*>(a + i));
      const __m128i y = _mm_loadu_si128(reinterpret_cast<const __m128i*>(p + i));
      s = _mm_add_epi32(s, _mm_madd_epi16(_mm_maddubs_epi16(_mm_abs_epi8(x), _mm_sign_epi8(y, x)), one));
    }
    s = _mm_add_epi32(s, _mm_shuffle_epi32(s, 0x4E));
    s = _mm_add_epi32(s, _mm_shuffle_epi32(s, 0xB1));
    out[r] = _mm_cvtsi128_si32(s) + tail(a, p, m, n);
  }
}

TL_TARGET("avx2")
static void rows_avx2(const int8_t* a, const int8_t* w, const uint32_t* index, int rows, int n, int32_t* out) {
  const __m256i one = _mm256_set1_epi16(1);
  const int m = n & ~31;
  int r = 0;
  for (; r + 4 <= rows; r += 4) {
    const int8_t *p0 = row_at(w, index, r, n), *p1 = row_at(w, index, r + 1, n), *p2 = row_at(w, index, r + 2, n), *p3 = row_at(w, index, r + 3, n);
    __m256i s0 = _mm256_setzero_si256(), s1 = s0, s2 = s0, s3 = s0;
    for (int i = 0; i < m; i += 32) {
      const __m256i x = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(a + i));
      const __m256i u = _mm256_abs_epi8(x);
#define TL_STEP(s, p) s = _mm256_add_epi32(s, _mm256_madd_epi16(_mm256_maddubs_epi16(u, _mm256_sign_epi8(_mm256_loadu_si256(reinterpret_cast<const __m256i*>(p + i)), x)), one))
      TL_STEP(s0, p0);
      TL_STEP(s1, p1);
      TL_STEP(s2, p2);
      TL_STEP(s3, p3);
#undef TL_STEP
    }
    const __m256i h = _mm256_hadd_epi32(_mm256_hadd_epi32(s0, s1), _mm256_hadd_epi32(s2, s3));
    _mm_storeu_si128(reinterpret_cast<__m128i*>(out + r), _mm_add_epi32(_mm256_castsi256_si128(h), _mm256_extracti128_si256(h, 1)));
    if (m < n) {
      out[r] += tail(a, p0, m, n);
      out[r + 1] += tail(a, p1, m, n);
      out[r + 2] += tail(a, p2, m, n);
      out[r + 3] += tail(a, p3, m, n);
    }
  }
  if (r < rows) {
    if (index) rows_ssse3(a, w, index + r, rows - r, n, out + r);
    else rows_ssse3(a, w + static_cast<size_t>(r) * n, nullptr, rows - r, n, out + r);
  }
}

static void cpuid(int leaf, int sub, unsigned r[4]) {
#if defined(_MSC_VER) && !defined(__clang__)
  int v[4];
  __cpuidex(v, leaf, sub);
  for (int i = 0; i < 4; ++i) r[i] = static_cast<unsigned>(v[i]);
#else
  __cpuid_count(leaf, sub, r[0], r[1], r[2], r[3]);
#endif
}

TL_TARGET("xsave")
static unsigned long long xcr0() { return _xgetbv(0); }

static bool has_avx2() {
  unsigned r[4];
  cpuid(0, 0, r);
  if (r[0] < 7) return false;
  cpuid(1, 0, r);
  if (!(r[2] & (1u << 27)) || !(r[2] & (1u << 28))) return false;  // the system saves these registers, and AVX
  if ((xcr0() & 6) != 6) return false;
  cpuid(7, 0, r);
  return (r[1] & (1u << 5)) != 0;
}
static bool has_ssse3() {
  unsigned r[4];
  cpuid(1, 0, r);
  return (r[2] & (1u << 9)) != 0;
}
#endif

#if TL_NEON
static inline int32_t across(int32x4_t s) {
#if defined(__aarch64__) || defined(_M_ARM64)
  return vaddvq_s32(s);
#else
  const int32x2_t h = vadd_s32(vget_low_s32(s), vget_high_s32(s));
  return vget_lane_s32(vpadd_s32(h, h), 0);
#endif
}

static void rows_neon(const int8_t* a, const int8_t* w, const uint32_t* index, int rows, int n, int32_t* out) {
  const int m = n & ~15;
  for (int r = 0; r < rows; ++r) {
    const int8_t* p = row_at(w, index, r, n);
    int32x4_t s = vdupq_n_s32(0);
    for (int i = 0; i < m; i += 16) {
      const int8x16_t x = vld1q_s8(a + i), y = vld1q_s8(p + i);
      int16x8_t t = vmull_s8(vget_low_s8(x), vget_low_s8(y));
      t = vmlal_s8(t, vget_high_s8(x), vget_high_s8(y));  // two products of at most 127 * 127 fit
      s = vpadalq_s16(s, t);
    }
    out[r] = across(s) + tail(a, p, m, n);
  }
}

#if defined(__aarch64__) && (defined(__clang__) || defined(__GNUC__))
#define TL_NEON_DOT 1
#if defined(__clang__)
__attribute__((target("dotprod")))
#else
__attribute__((target("arch=armv8.2-a+dotprod")))
#endif
static void rows_neon_dot(const int8_t* a, const int8_t* w, const uint32_t* index, int rows, int n, int32_t* out) {
  const int m = n & ~15;
  int r = 0;
  for (; r + 4 <= rows; r += 4) {
    const int8_t *p0 = row_at(w, index, r, n), *p1 = row_at(w, index, r + 1, n), *p2 = row_at(w, index, r + 2, n), *p3 = row_at(w, index, r + 3, n);
    int32x4_t s0 = vdupq_n_s32(0), s1 = s0, s2 = s0, s3 = s0;
    for (int i = 0; i < m; i += 16) {
      const int8x16_t x = vld1q_s8(a + i);
      s0 = vdotq_s32(s0, x, vld1q_s8(p0 + i));
      s1 = vdotq_s32(s1, x, vld1q_s8(p1 + i));
      s2 = vdotq_s32(s2, x, vld1q_s8(p2 + i));
      s3 = vdotq_s32(s3, x, vld1q_s8(p3 + i));
    }
    vst1q_s32(out + r, vpaddq_s32(vpaddq_s32(s0, s1), vpaddq_s32(s2, s3)));
    if (m < n) {
      out[r] += tail(a, p0, m, n);
      out[r + 1] += tail(a, p1, m, n);
      out[r + 2] += tail(a, p2, m, n);
      out[r + 3] += tail(a, p3, m, n);
    }
  }
  if (r < rows) {
    if (index) rows_neon(a, w, index + r, rows - r, n, out + r);
    else rows_neon(a, w + static_cast<size_t>(r) * n, nullptr, rows - r, n, out + r);
  }
}
static bool has_neon_dot() {
#if defined(__APPLE__)
  int v = 0;
  size_t len = sizeof v;
  return sysctlbyname("hw.optional.arm.FEAT_DotProd", &v, &len, nullptr, 0) == 0 && v != 0;
#elif defined(__linux__)
  return (getauxval(AT_HWCAP) & (1ul << 20)) != 0;  // HWCAP_ASIMDDP
#else
  return false;
#endif
}
#endif
#endif

#if TL_WASM
// `a` is widened to 16 bits once; browsers turn "load and widen" and "multiply and add pairs" into one instruction each.
static void rows_wasm(const int8_t* a, const int8_t* w, const uint32_t* index, int rows, int n, int32_t* out) {
  static int16_t wide[16384];
  const int m = n > 16384 ? 0 : n & ~7;
  for (int i = 0; i < m; i += 8) wasm_v128_store(wide + i, wasm_i16x8_load8x8(a + i));
  int r = 0;
  for (; r + 4 <= rows; r += 4) {
    const int8_t *p0 = row_at(w, index, r, n), *p1 = row_at(w, index, r + 1, n), *p2 = row_at(w, index, r + 2, n), *p3 = row_at(w, index, r + 3, n);
    v128_t s0 = wasm_i32x4_splat(0), s1 = s0, s2 = s0, s3 = s0;
    for (int i = 0; i < m; i += 8) {
      const v128_t x = wasm_v128_load(wide + i);
      s0 = wasm_i32x4_add(s0, wasm_i32x4_dot_i16x8(x, wasm_i16x8_load8x8(p0 + i)));
      s1 = wasm_i32x4_add(s1, wasm_i32x4_dot_i16x8(x, wasm_i16x8_load8x8(p1 + i)));
      s2 = wasm_i32x4_add(s2, wasm_i32x4_dot_i16x8(x, wasm_i16x8_load8x8(p2 + i)));
      s3 = wasm_i32x4_add(s3, wasm_i32x4_dot_i16x8(x, wasm_i16x8_load8x8(p3 + i)));
    }
    const v128_t a0 = wasm_i32x4_add(wasm_i32x4_shuffle(s0, s1, 0, 4, 1, 5), wasm_i32x4_shuffle(s0, s1, 2, 6, 3, 7));
    const v128_t a1 = wasm_i32x4_add(wasm_i32x4_shuffle(s2, s3, 0, 4, 1, 5), wasm_i32x4_shuffle(s2, s3, 2, 6, 3, 7));
    wasm_v128_store(out + r, wasm_i32x4_add(wasm_i32x4_shuffle(a0, a1, 0, 1, 4, 5), wasm_i32x4_shuffle(a0, a1, 2, 3, 6, 7)));
    if (m < n) {
      out[r] += tail(a, p0, m, n);
      out[r + 1] += tail(a, p1, m, n);
      out[r + 2] += tail(a, p2, m, n);
      out[r + 3] += tail(a, p3, m, n);
    }
  }
  for (; r < rows; ++r) out[r] = tail(a, row_at(w, index, r, n), 0, n);
}
#endif

struct Kernel {
  const char* name;
  DotRows f;
};

static bool find(const char* name, Kernel& k) {  // null: the best one
#if TL_X86
  if ((!name || !strcmp(name, "avx2")) && has_avx2()) return k = {"avx2", rows_avx2}, true;
  if ((!name || !strcmp(name, "ssse3")) && has_ssse3()) return k = {"ssse3", rows_ssse3}, true;
#endif
#if TL_NEON_DOT
  if ((!name || !strcmp(name, "neon-dot")) && has_neon_dot()) return k = {"neon-dot", rows_neon_dot}, true;
#endif
#if TL_NEON
  if (!name || !strcmp(name, "neon")) return k = {"neon", rows_neon}, true;
#endif
#if TL_WASM
  if (!name || !strcmp(name, "wasm-simd")) return k = {"wasm-simd", rows_wasm}, true;
#endif
  if (!name || !strcmp(name, "plain")) return k = {"plain", dot_rows_plain}, true;
  return false;
}

static Kernel& current() {
  static Kernel k = [] {
    Kernel b{"plain", dot_rows_plain};
    find(nullptr, b);
    return b;
  }();
  return k;
}

DotRows dot_rows() { return current().f; }
const char* dot_rows_name() { return current().name; }
bool dot_rows_force(const char* name) {
  Kernel k{};
  if (!find(name, k)) return false;
  current() = k;
  return true;
}

}  // namespace tl
