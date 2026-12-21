#include "tl_spm.h"

#include <cstddef>
#include <algorithm>
#include <cmath>
#include <cstring>

namespace tl {

static const char SPACE[] = "\xE2\x96\x81";

size_t utf8_length(std::string_view s, size_t at) {
  const size_t left = s.size() - at;
  const auto b = [&](size_t i) { return static_cast<uint8_t>(s[at + i]); };
  const auto more = [&](size_t i) { return (b(i) & 0xC0) == 0x80; };
  if (left == 0) return 0;
  const uint8_t c = b(0);
  if (c < 0x80) return 1;
  if (c >= 0xC2 && c < 0xE0) return left > 1 && more(1) ? 2 : 0;
  if (c >= 0xE0 && c < 0xF0) {
    if (left < 3 || !more(1) || !more(2)) return 0;
    if (c == 0xE0 && b(1) < 0xA0) return 0;
    if (c == 0xED && b(1) >= 0xA0) return 0;
    return 3;
  }
  if (c >= 0xF0 && c < 0xF5) {
    if (left < 4 || !more(1) || !more(2) || !more(3)) return 0;
    if (c == 0xF0 && b(1) < 0x90) return 0;
    if (c == 0xF4 && b(1) >= 0x90) return 0;
    return 4;
  }
  return 0;
}

uint32_t utf8_at(std::string_view s, size_t at, size_t& length) {
  length = utf8_length(s, at);
  const auto b = [&](size_t i) { return static_cast<uint32_t>(static_cast<uint8_t>(s[at + i])); };
  switch (length) {
    case 1: return b(0);
    case 2: return (b(0) & 31) << 6 | (b(1) & 63);
    case 3: return (b(0) & 15) << 12 | (b(1) & 63) << 6 | (b(2) & 63);
    case 4: return (b(0) & 7) << 18 | (b(1) & 63) << 12 | (b(2) & 63) << 6 | (b(3) & 63);
    default: length = 1; return 0xFFFD;
  }
}

void utf8_add(std::string& s, uint32_t c) {
  if (c < 0x80) {
    s += static_cast<char>(c);
  } else if (c < 0x800) {
    s += static_cast<char>(0xC0 | c >> 6);
    s += static_cast<char>(0x80 | (c & 63));
  } else if (c < 0x10000) {
    s += static_cast<char>(0xE0 | c >> 12);
    s += static_cast<char>(0x80 | (c >> 6 & 63));
    s += static_cast<char>(0x80 | (c & 63));
  } else {
    s += static_cast<char>(0xF0 | c >> 18);
    s += static_cast<char>(0x80 | (c >> 12 & 63));
    s += static_cast<char>(0x80 | (c >> 6 & 63));
    s += static_cast<char>(0x80 | (c & 63));
  }
}

namespace {
// Just enough of protocol buffers to read a .spm file
struct Reader {
  const uint8_t *p, *end;
  bool bad = false;
  uint32_t field = 0, wire = 0;
  uint64_t number = 0;
  const uint8_t* data = nullptr;
  size_t size = 0;

  uint64_t varint() {
    uint64_t v = 0;
    for (int shift = 0; shift < 64; shift += 7) {
      if (p >= end) break;
      const uint8_t c = *p++;
      v |= static_cast<uint64_t>(c & 127) << shift;
      if (c < 128) return v;
    }
    bad = true;
    return 0;
  }
  bool next() {
    if (bad || p >= end) return false;
    const uint64_t tag = varint();
    field = static_cast<uint32_t>(tag >> 3);
    wire = tag & 7;
    size = 0;
    if (wire == 0) {
      number = varint();
    } else if (wire == 2 || wire == 5 || wire == 1) {
      const uint64_t n = wire == 2 ? varint() : wire == 5 ? 4 : 8;
      if (bad || n > static_cast<uint64_t>(end - p)) return bad = true, false;
      data = p;
      size = static_cast<size_t>(n);
      p += size;
    } else {
      bad = true;
    }
    return !bad;
  }
  std::string_view text() const { return {reinterpret_cast<const char*>(data), size}; }
};
}  // namespace

bool Vocab::load(const uint8_t* data, size_t size, std::string& error) {
  pieces_.clear();
  sorted_.clear();
  trie_.clear();
  replacements_ = {};
  std::fill(bytes_, bytes_ + 256, -1);
  int kind_of_model = 1;
  bool have_eos = false, have_unk = false;
  Reader r{data, data + size};
  while (r.next()) {
    if (r.field == 1 && r.wire == 2) {
      Reader q{r.data, r.data + r.size};
      Piece x;
      while (q.next()) {
        if (q.field == 1 && q.wire == 2) x.text = q.text();
        else if (q.field == 2 && q.wire == 5) memcpy(&x.score, q.data, 4);
        else if (q.field == 3 && q.wire == 0) x.kind = q.number >= 1 && q.number <= 6 ? static_cast<Kind>(q.number) : Unused;
      }
      if (q.bad || !std::isfinite(x.score) || pieces_.size() > 1000000) return error = "the vocabulary is damaged", false;
      const uint32_t id = static_cast<uint32_t>(pieces_.size());
      if (x.kind == Control && x.text == "</s>") eos_ = id, have_eos = true;
      if (x.kind == Unknown) unk_ = id, have_unk = true;
      if (x.kind == Byte) {
        unsigned v = 256;
        if (x.text.size() == 6 && x.text.substr(0, 3) == "<0x") {
          v = 0;
          for (int i = 3; i < 5; ++i) {
            const char c = x.text[static_cast<size_t>(i)];
            v = v * 16 + static_cast<unsigned>(c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : 256);
          }
        }
        if (v > 255) return error = "the vocabulary is damaged", false;
        x.byte = static_cast<uint8_t>(v);
        bytes_[v] = static_cast<int32_t>(id);
      }
      pieces_.push_back(x);
    } else if (r.field == 2 && r.wire == 2) {
      Reader q{r.data, r.data + r.size};
      while (q.next())
        if (q.field == 3 && q.wire == 0) kind_of_model = static_cast<int>(q.number);
    } else if (r.field == 3 && r.wire == 2) {
      Reader q{r.data, r.data + r.size};
      while (q.next()) {
        if (q.field == 2 && q.wire == 2 && q.size > 4) {
          uint32_t n;
          memcpy(&n, q.data, 4);
          if (n > q.size - 4 || n % 4) return error = "the vocabulary is damaged", false;
          trie_.resize(n / 4);
          memcpy(trie_.data(), q.data + 4, n);
          replacements_ = q.text().substr(4 + n);
          if (!replacements_.empty() && replacements_.back() != 0) return error = "the vocabulary is damaged", false;
        } else if (q.field == 3 && q.wire == 0) {
          dummy_prefix_ = q.number != 0;
        } else if (q.field == 4 && q.wire == 0) {
          trim_ = q.number != 0;
        }
      }
      if (q.bad) return error = "the vocabulary is damaged", false;
    }
  }
  if (r.bad || pieces_.empty()) return error = "the vocabulary is damaged", false;
  if (kind_of_model != 1) return error = "this kind of vocabulary is not supported", false;
  if (!have_eos || !have_unk) return error = "the vocabulary has no end or unknown piece", false;

  float lowest = 0;
  for (uint32_t i = 0; i < pieces_.size(); ++i)
    if (pieces_[i].kind == Normal && !pieces_[i].text.empty()) {
      sorted_.push_back(i);
      lowest = std::min(lowest, pieces_[i].score);
    }
  std::sort(sorted_.begin(), sorted_.end(), [&](uint32_t a, uint32_t b) { return pieces_[a].text < pieces_[b].text; });
  unk_score_ = lowest - 10.0f;
  return true;
}

// The normaliser's table is a "double array": the longest entry that the text starts with. Returns how many bytes it covers.
size_t Vocab::replace(std::string_view in, std::string_view& out) const {
  if (trie_.empty()) return 0;
  const auto at = [&](uint32_t i) { return i < trie_.size() ? trie_[i] : 0u; };
  const auto offset = [](uint32_t u) { return (u >> 10) << ((u & (1u << 9)) >> 6); };
  size_t best = 0;
  uint32_t value = 0, node = 0, unit = at(0);
  node ^= offset(unit);
  for (size_t i = 0; i < in.size(); ++i) {
    const uint8_t c = static_cast<uint8_t>(in[i]);
    node ^= c;
    unit = at(node);
    if ((unit & ((1u << 31) | 255u)) != c || node >= trie_.size()) break;
    node ^= offset(unit);
    if (unit >> 8 & 1) best = i + 1, value = at(node) & 0x7FFFFFFFu;
  }
  if (best && value < replacements_.size()) {
    out = std::string_view(replacements_.data() + value);  // ends with a zero, checked when loading
    return best;
  }
  return 0;
}

std::string Vocab::normalize(std::string_view text) const {
  std::string out;
  out.reserve(text.size() + 16);
  bool space = true;  // spaces at the start go
  if (dummy_prefix_) out += SPACE;
  const auto add = [&](std::string_view s) {
    for (char c : s) {
      if (c == ' ') {
        if (space && trim_) continue;
        out += SPACE;
        space = true;
      } else {
        out += c;
        space = false;
      }
    }
  };
  for (size_t i = 0; i < text.size();) {
    std::string_view r;
    if (const size_t n = replace(text.substr(i), r)) {
      add(r);
      i += n;
    } else if (const size_t k = utf8_length(text, i)) {
      add(text.substr(i, k));
      i += k;
    } else {
      add("\xEF\xBF\xBD");
      ++i;
    }
  }
  if (trim_)
    while (out.size() >= 3 && out.compare(out.size() - 3, 3, SPACE) == 0) out.resize(out.size() - 3);
  return out;
}

// The best way to cut the text: the highest sum of the pieces' scores.
void Vocab::encode(std::string_view text, std::vector<Token>& out) const {
  struct Best {
    float score = 0;
    int32_t from = -1;
    uint32_t id = 0;
  };
  out.clear();
  std::vector<Best> best(text.size() + 1);
  best[0].from = 0;
  for (size_t i = 0; i < text.size();) {
    const size_t one = std::max<size_t>(utf8_length(text, i), 1);
    const float here = best[i].score;
    bool single = false;
    size_t lo = 0, hi = sorted_.size();
    for (size_t k = 0; i + k < text.size() && lo < hi; ++k) {
      const uint8_t c = static_cast<uint8_t>(text[i + k]);
      const auto key = [&](uint32_t id) { return pieces_[id].text.size() <= k ? -1 : static_cast<int>(static_cast<uint8_t>(pieces_[id].text[k])); };
      const auto b = sorted_.begin();
      lo = static_cast<size_t>(std::partition_point(b + static_cast<std::ptrdiff_t>(lo), b + static_cast<std::ptrdiff_t>(hi), [&](uint32_t id) { return key(id) < c; }) - b);
      hi = static_cast<size_t>(std::partition_point(b + static_cast<std::ptrdiff_t>(lo), b + static_cast<std::ptrdiff_t>(hi), [&](uint32_t id) { return key(id) <= c; }) - b);
      if (lo < hi && pieces_[sorted_[lo]].text.size() == k + 1) {
        const float s = here + pieces_[sorted_[lo]].score;
        Best& e = best[i + k + 1];
        if (e.from < 0 || s > e.score) e = {s, static_cast<int32_t>(i), sorted_[lo]};
        if (k + 1 == one) single = true;
      }
    }
    if (!single) {
      const float s = here + unk_score_;
      Best& e = best[i + one];
      if (e.from < 0 || s > e.score) e = {s, static_cast<int32_t>(i), unk_};
    }
    i += one;
  }
  for (size_t i = text.size(); i > 0;) {
    const Best& e = best[i];
    const uint32_t from = static_cast<uint32_t>(e.from), to = static_cast<uint32_t>(i);
    if (e.id != unk_) {
      out.push_back({e.id, from, to});
    } else {
      bool all = true;
      for (uint32_t k = from; k < to; ++k) all = all && bytes_[static_cast<uint8_t>(text[k])] >= 0;
      if (all)
        for (uint32_t k = to; k-- > from;) out.push_back({static_cast<uint32_t>(bytes_[static_cast<uint8_t>(text[k])]), from, to});
      else if (out.empty() || out.back().id != unk_)
        out.push_back({unk_, from, to});
      else
        out.back().start = from;
    }
    i = from;
  }
  std::reverse(out.begin(), out.end());
}

std::string Vocab::decode(const uint32_t* ids, size_t n) const {
  std::string s, raw, out;
  const auto flush = [&] {
    for (size_t i = 0; i < raw.size();) {
      const size_t k = utf8_length(raw, i);
      if (k) s.append(raw, i, k);
      i += k ? k : 1;  // half a character: leave it out
    }
    raw.clear();
  };
  for (size_t i = 0; i < n; ++i) {
    if (ids[i] >= pieces_.size()) continue;
    const Piece& p = pieces_[ids[i]];
    if (p.kind == Byte) {
      raw += static_cast<char>(p.byte);
      continue;
    }
    flush();
    if (p.kind == Normal) s += p.text;
  }
  flush();
  for (size_t i = 0; i < s.size();) {
    if (s.compare(i, 3, SPACE) == 0) {
      if (!out.empty() || i > 0) out += ' ';
      i += 3;
    } else {
      out += s[i++];
    }
  }
  return out;
}

}  // namespace tl
