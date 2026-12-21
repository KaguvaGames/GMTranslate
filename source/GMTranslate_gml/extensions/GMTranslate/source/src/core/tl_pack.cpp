#include "tl_pack.h"

#include <cstring>
#include <new>

namespace tl {
namespace {

// Finds a symbol with one look for codes up to 10 bits, and bit by bit for the few longer ones
struct Tree {
  uint16_t quick[1024];  // symbol << 4 | length
  uint16_t count[16], symbols[288];

  bool make(const uint8_t* lengths, int n) {
    memset(count, 0, sizeof count);
    memset(quick, 0, sizeof quick);
    for (int i = 0; i < n; ++i) ++count[lengths[i]];
    count[0] = 0;
    int left = 1;
    for (int l = 1; l < 16; ++l) {
      left = left * 2 - count[l];
      if (left < 0) return false;
    }
    uint16_t at[16], code[16];
    at[1] = code[1] = 0;
    for (int l = 1; l < 15; ++l) at[l + 1] = static_cast<uint16_t>(at[l] + count[l]), code[l + 1] = static_cast<uint16_t>((code[l] + count[l]) << 1);
    for (int i = 0; i < n; ++i) {
      const int l = lengths[i];
      if (l == 0) continue;
      symbols[at[l]++] = static_cast<uint16_t>(i);
      const uint32_t c = code[l]++;
      if (l > 10) continue;
      uint32_t turned = 0;
      for (int b = 0; b < l; ++b) turned |= (c >> b & 1u) << (l - 1 - b);
      for (uint32_t k = turned; k < 1024; k += 1u << l) quick[k] = static_cast<uint16_t>(i << 4 | l);
    }
    return true;
  }
};

struct Bits {
  const uint8_t *p, *end;
  uint64_t hold = 0;
  int have = 0;

  void fill() {
    while (have <= 56 && p < end) hold |= static_cast<uint64_t>(*p++) << have, have += 8;
  }
  int take(int n) {  // n <= 16. After the end come zeros, and `have` gets negative
    if (have < n) fill();
    const int v = static_cast<int>(hold & ((1u << n) - 1));
    hold >>= n;
    have -= n;
    return v;
  }
  int symbol(const Tree& t) {
    if (have < 15) fill();
    if (const int q = t.quick[hold & 1023]) {
      hold >>= q & 15;
      have -= q & 15;
      return q >> 4;
    }
    int code = 0, first = 0, index = 0;
    for (int l = 1; l < 16; ++l) {
      code |= static_cast<int>(hold >> (l - 1) & 1);
      const int c = t.count[l];
      if (code - c < first) {
        hold >>= l;
        have -= l;
        return t.symbols[index + code - first];
      }
      index += c;
      first = (first + c) << 1;
      code <<= 1;
    }
    return -1;
  }
};

uint32_t u32(const uint8_t* p) { return static_cast<uint32_t>(p[0]) | static_cast<uint32_t>(p[1]) << 8 | static_cast<uint32_t>(p[2]) << 16 | static_cast<uint32_t>(p[3]) << 24; }

}  // namespace

bool inflate(const uint8_t* from, size_t from_size, uint8_t* to, size_t to_size) {
  static const uint16_t length_base[] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
  static const uint8_t length_bits[] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
  static const uint8_t order[] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
  Bits b{from, from + from_size};
  Tree lit, dist;
  size_t o = 0;
  for (bool last = false; !last;) {
    last = b.take(1) != 0;
    const int type = b.take(2);
    if (b.have < 0) return false;
    if (type == 0) {
      (void)b.take(b.have & 7);
      const int n = b.take(16), m = b.take(16);
      if (b.have < 0 || (n ^ m) != 0xFFFF) return false;
      b.p -= b.have / 8;  // give back what was looked at too early
      b.hold = 0;
      b.have = 0;
      if (static_cast<size_t>(b.end - b.p) < static_cast<size_t>(n) || to_size - o < static_cast<size_t>(n)) return false;
      memcpy(to + o, b.p, static_cast<size_t>(n));
      o += static_cast<size_t>(n);
      b.p += n;
      continue;
    }
    uint8_t lengths[320] = {};
    if (type == 1) {
      for (int i = 0; i < 288; ++i) lengths[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
      (void)lit.make(lengths, 288);
      memset(lengths, 5, 30);
      (void)dist.make(lengths, 30);
    } else if (type == 2) {
      const int nl = b.take(5) + 257, nd = b.take(5) + 1, nc = b.take(4) + 4;
      if (nl > 286 || nd > 30) return false;
      uint8_t first[19] = {};
      for (int i = 0; i < nc; ++i) first[order[i]] = static_cast<uint8_t>(b.take(3));
      if (!lit.make(first, 19)) return false;
      for (int i = 0; i < nl + nd;) {
        const int s = b.symbol(lit);
        if (s < 0 || b.have < 0 || (s == 16 && i == 0)) return false;
        if (s < 16) {
          lengths[i++] = static_cast<uint8_t>(s);
          continue;
        }
        const uint8_t v = s == 16 ? lengths[i - 1] : uint8_t{0};
        int r = s == 16 ? 3 + b.take(2) : s == 17 ? 3 + b.take(3) : 11 + b.take(7);
        if (i + r > nl + nd) return false;
        while (r--) lengths[i++] = v;
      }
      if (!lit.make(lengths, nl) || !dist.make(lengths + nl, nd)) return false;
    } else {
      return false;
    }
    for (;;) {
      const int s = b.symbol(lit);
      if (s < 0 || b.have < 0) return false;
      if (s < 256) {
        if (o == to_size) return false;
        to[o++] = static_cast<uint8_t>(s);
        continue;
      }
      if (s == 256) break;
      if (s > 285) return false;
      const size_t n = static_cast<size_t>(length_base[s - 257] + b.take(length_bits[s - 257]));
      const int d = b.symbol(dist);
      if (d < 0 || d > 29) return false;
      const int extra = d < 4 ? 0 : (d >> 1) - 1;
      const size_t back = static_cast<size_t>(d < 4 ? d + 1 : ((2 + (d & 1)) << extra) + 1 + b.take(extra));
      if (b.have < 0 || back > o || n > to_size - o) return false;
      for (size_t i = 0; i < n; ++i) to[o + i] = to[o + i - back];
      o += n;
    }
  }
  return o == to_size;
}

uint32_t crc32(const uint8_t* data, size_t size) {
  uint32_t table[8][256];
  for (uint32_t i = 0; i < 256; ++i) {
    uint32_t c = i;
    for (int k = 0; k < 8; ++k) c = c & 1 ? 0xEDB88320u ^ c >> 1 : c >> 1;
    table[0][i] = c;
  }
  for (uint32_t i = 0; i < 256; ++i)
    for (int k = 1; k < 8; ++k) table[k][i] = table[k - 1][i] >> 8 ^ table[0][table[k - 1][i] & 255];
  uint32_t c = 0xFFFFFFFFu;
  for (; size >= 8; size -= 8, data += 8) {
    const uint32_t a = u32(data) ^ c, b = u32(data + 4);
    c = table[7][a & 255] ^ table[6][a >> 8 & 255] ^ table[5][a >> 16 & 255] ^ table[4][a >> 24] ^ table[3][b & 255] ^ table[2][b >> 8 & 255] ^ table[1][b >> 16 & 255] ^ table[0][b >> 24];
  }
  for (; size; --size) c = table[0][(c ^ *data++) & 255] ^ c >> 8;
  return ~c;
}

bool read_pack(const uint8_t* data, size_t size, ModelFiles& files, PackFacts& facts, std::string& error) {
  const auto fail = [&](const char* why) {
    error = why;
    return false;
  };
  if (size < 16 || memcmp(data, "GMTR", 4) != 0) return fail("this is not a .gmtr model file (make one with tools/get_model.py)");
  if (u32(data + 4) != 1) return fail("the model file is of a newer version than this extension");
  const size_t text = u32(data + 8), parts = u32(data + 12);
  if (text > 100000 || parts < 2 || parts > 3 || 16 + text > size) return fail("the model file is damaged");
  const std::string about(reinterpret_cast<const char*>(data) + 16, text);
  for (size_t i = 0; i < about.size();) {
    size_t e = about.find('\n', i);
    if (e == std::string::npos) e = about.size();
    const std::string line = about.substr(i, e - i);
    const size_t q = line.find('=');
    if (q != std::string::npos) {
      const std::string key = line.substr(0, q), value = line.substr(q + 1);
      if (key == "from") facts.from = value;
      else if (key == "to") facts.to = value;
      else if (key == "name") facts.name = value;
      else if (key == "license") facts.license = value;
      else if (key == "source") facts.source = value;
    }
    i = e + 1;
  }
  if (facts.from.empty() || facts.to.empty()) return fail("the model file doesn't say its languages");
  size_t at = 16 + text;
  for (size_t i = 0; i < parts; ++i) {
    if (size - at < 20) return fail("the model file is cut short");
    const uint32_t kind = u32(data + at), way = u32(data + at + 4), raw = u32(data + at + 8), packed = u32(data + at + 12), sum = u32(data + at + 16);
    at += 20;
    if (kind < 1 || kind > 3 || way > 1 || raw > (1u << 30)) return fail("the model file is damaged");
    if (packed > size - at) return fail("the model file is cut short");
    // Deflate can't shrink more than about a thousand times: a damaged size must not ask for a gigabyte
    if (raw / 1100 > packed || (way == 0 && raw != packed)) return fail("the model file is damaged");
    Bytes& to = kind == 1 ? files.model : kind == 2 ? files.source_vocab : files.target_vocab;
    to.resize(raw);
    if (way == 0) memcpy(to.data(), data + at, raw);
    else if (!inflate(data + at, packed, to.data(), raw)) return fail("the model file is damaged");
    if (crc32(to.data(), raw) != sum) return fail("the model file is damaged (a checksum is wrong)");
    at += packed;
  }
  return true;
}

}  // namespace tl
