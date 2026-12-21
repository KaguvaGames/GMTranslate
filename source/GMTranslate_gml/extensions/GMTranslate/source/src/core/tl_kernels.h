// The one calculation that takes nearly all the time: 8-bit dot products, in the best form that this processor has.
#pragma once
#include <cstdint>

namespace tl {

// out[r] = a . w[r] for `rows` rows of `n` numbers. `index` picks rows of w; null: the first `rows` rows.
// Exact on every processor. No number of a or w may be -128.
using DotRows = void (*)(const int8_t* a, const int8_t* w, const uint32_t* index, int rows, int n, int32_t* out);

DotRows dot_rows();             // the best one for this processor
const char* dot_rows_name();    // "avx2", "neon-dot", ...
bool dot_rows_force(const char* name);  // tests: false when this processor can't
void dot_rows_plain(const int8_t* a, const int8_t* w, const uint32_t* index, int rows, int n, int32_t* out);

}  // namespace tl
