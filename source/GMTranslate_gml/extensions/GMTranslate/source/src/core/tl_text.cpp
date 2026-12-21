#include "tl_text.h"

#include <algorithm>
#include <cmath>

#include "tl_spm.h"

namespace tl {
namespace {

bool digit(uint32_t c) { return c >= '0' && c <= '9'; }
bool ascii_letter(uint32_t c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
uint8_t byte_at(std::string_view s, size_t i) { return static_cast<uint8_t>(s[i]); }
bool inside(std::string_view s, size_t i) { return (byte_at(s, i) & 0xC0) == 0x80; }  // not the first byte of a letter
bool blank(uint32_t c) { return c == ' ' || c == '\t' || c == 0xA0 || c == 0x3000 || (c >= 0x2000 && c <= 0x200A) || c == 0x202F; }
bool picture(uint32_t c) {
  return (c >= 0x1F000 && c <= 0x1FBFF) || (c >= 0x2600 && c <= 0x27BF) || (c >= 0x2B00 && c <= 0x2BFF) || (c >= 0x2190 && c <= 0x21FF) || (c >= 0x2300 && c <= 0x23FF) ||
         (c >= 0x25A0 && c <= 0x25FF) || (c >= 0xE000 && c <= 0xF8FF) || c == 0x3297 || c == 0x3299;  // E000: a game's own icon letters
}
bool joins_picture(uint32_t c) { return c == 0xFE0F || c == 0xFE0E || c == 0x200D || c == 0x20E3 || (c >= 0xE0020 && c <= 0xE007F); }
bool name_letter(char c) { return ascii_letter(static_cast<uint8_t>(c)) || digit(static_cast<uint8_t>(c)) || c == '_'; }

uint32_t before(std::string_view s, size_t at) {  // the letter that ends at `at`; 0: the start
  if (at == 0) return 0;
  size_t i = at - 1, n;
  while (i > 0 && at - i < 4 && inside(s, i)) --i;
  return utf8_at(s, i, n);
}
size_t step_back(std::string_view s, size_t at) {
  --at;
  while (at > 0 && inside(s, at)) --at;
  return at;
}
uint32_t here(std::string_view s, size_t at) {
  size_t n;
  return at < s.size() ? utf8_at(s, at, n) : 0;
}
size_t step(std::string_view s, size_t at) {
  size_t n;
  (void)utf8_at(s, at, n);
  return at + n;
}
bool wordy(uint32_t c) { return c != 0 && (is_letter(c) || digit(c) || c == '_'); }
// Japanese, Chinese and Korean write words without spaces, or glue endings to them: a kept part beside such a letter is still a part of its own
bool east(uint32_t c) { return (c >= 0x2E80 && c <= 0xA4CF) || (c >= 0xAC00 && c <= 0xD7AF) || (c >= 0xF900 && c <= 0xFAFF) || (c >= 0xFF00 && c <= 0xFFEF) || c >= 0x20000; }
bool in(uint32_t c, std::string_view set) { return c != 0 && c < 0x80 && set.find(static_cast<char>(c)) != std::string_view::npos; }

size_t printf_mark(std::string_view s, size_t i) {  // %d %5.2f %s %name%
  size_t k = i + 1;
  if (k < s.size() && s[k] == '%') return 0;
  size_t n = k;
  while (n < s.size() && name_letter(s[n])) ++n;
  if (n > k && n < s.size() && s[n] == '%' && !digit(byte_at(s, k))) return n + 1;
  while (k < s.size() && (digit(byte_at(s, k)) || s[k] == '.' || s[k] == '+' || s[k] == '-' || s[k] == '$' || s[k] == 'l')) ++k;
  if (k < s.size() && in(byte_at(s, k), "sdifuxXcgG") && !name_letter(k + 1 < s.size() ? s[k + 1] : ' ')) return k + 1;
  return 0;
}

// A run of letters, digits and _ (and what holds numbers together) at `i`. Does it look like something that has no translation?
size_t odd_word(std::string_view s, size_t i, Span::Kind& kind) {
  size_t n = i;
  bool digits = false, letters = false, line = false, mixed = false, joined = false;
  while (n < s.size()) {
    const uint8_t c = byte_at(s, n);
    if (digit(c)) {
      digits = true;
    } else if (ascii_letter(c)) {
      if (n > i && c >= 'A' && c <= 'Z' && s[n - 1] >= 'a' && s[n - 1] <= 'z') mixed = true;  // DragonSlayer
      letters = true;
    } else if (c == '_') {
      line = true;
    } else if (n > i && n + 1 < s.size() && in(c, ".,:/-'") && digit(byte_at(s, n - 1)) && digit(byte_at(s, n + 1))) {
      joined = true;  // 1,250.75  10:30
    } else {
      break;
    }
    ++n;
  }
  if (n == i) return 0;
  const uint32_t next = here(s, n);
  if (is_letter(next) && !east(next)) return 0;
  kind = Span::Word;
  if (line && n - i > 1) return n;
  if (digits && !letters) {
    if (!joined) return 0;
    if (n < s.size() && s[n] == '%') ++n;
    kind = Span::Number;
    return n;
  }
  if (digits && letters) {
    const std::string_view w = s.substr(i, n - i);
    if (digit(byte_at(w, 0))) {  // 3rd, 10pm: the model knows them. 3x: a number
      std::string tail(w.substr(w.find_first_not_of("0123456789")));
      for (char& c : tail) c = static_cast<char>(c | 32);
      if (tail == "x") {
        kind = Span::Number;
        return n;
      }
      for (const char* t : {"st", "nd", "rd", "th", "am", "pm", "h", "s", "o", "a", "e", "er", "ers"})
        if (tail == t) return 0;
    }
    return n;
  }
  return mixed && n - i > 3 ? n : 0;
}

size_t bracket(std::string_view s, size_t i) {
  const char open = s[i], close = open == '{' ? '}' : open == '[' ? ']' : '>';
  const size_t most = open == '[' ? 32 : 64;
  if (open == '<' && !(i + 1 < s.size() && (ascii_letter(byte_at(s, i + 1)) || s[i + 1] == '/' || s[i + 1] == '#'))) return 0;
  for (size_t n = i + 1; n < s.size() && n - i <= most; ++n) {
    if (s[n] == close) return n > i + 1 ? n + 1 : 0;
    if (s[n] == open || (s[n] == ' ' && open == '[')) return 0;  // [a remark] is text
  }
  return 0;
}

const char* const kShort[] = {"mr", "mrs", "ms", "dr", "prof", "st", "vs", "no", "nr", "sr", "sra", "dra", "fig", "lv", "lvl", "max", "min", "approx", "ca", "bzw", "z.b", "e.g", "i.e", "p.ej", "ex", "jr", "vol", "str", "tel"};

size_t link(std::string_view s, size_t i) {
  const auto starts = [&](std::string_view w) { return s.compare(i, w.size(), w) == 0; };
  if (!starts("http://") && !starts("https://") && !starts("www.")) return 0;
  size_t e = i;
  while (e < s.size() && byte_at(s, e) > ' ' && s[e] != '"' && s[e] != '<' && !east(here(s, e))) e = step(s, e);
  while (e > i && in(byte_at(s, e - 1), ".,!?;:)'")) --e;
  return e;
}

size_t mail_address(std::string_view s, size_t i) {
  size_t e = i;
  while (e < s.size() && (name_letter(s[e]) || s[e] == '.' || s[e] == '-' || s[e] == '+')) ++e;
  if (e == i || e + 1 >= s.size() || s[e] != '@' || !name_letter(s[e + 1])) return 0;
  size_t d = e + 1;
  while (d < s.size() && (name_letter(s[d]) || ((s[d] == '.' || s[d] == '-') && d + 1 < s.size() && name_letter(s[d + 1])))) ++d;
  return s.substr(e, d - e).find('.') != std::string_view::npos ? d : 0;
}

}  // namespace

bool is_letter(uint32_t c) {
  if (c < 0x80) return ascii_letter(c);
  if (c < 0xC0) return c == 0xAA || c == 0xB5 || c == 0xBA;
  if (c == 0xD7 || c == 0xF7) return false;
  if (c == 0x60C || c == 0x61B || c == 0x61F || (c >= 0x660 && c <= 0x66D) || c == 0x6D4 || (c >= 0x6F0 && c <= 0x6F9) || c == 0x964 || c == 0x965 || (c >= 0x966 && c <= 0x96F)) return false;
  if (c >= 0x2000 && c < 0x2C00) return false;
  if (c >= 0x3000 && c < 0x3040) return c == 0x3005 || c == 0x3006;
  if (c == 0x30FB) return false;
  if (c >= 0xE000 && c < 0xF900) return false;
  if (c >= 0xFE00 && c < 0xFE50) return false;
  if (c >= 0xFF00 && c < 0xFF21) return false;
  if (c >= 0xFFF0 && c < 0x10000) return false;
  return !(c >= 0x1F000 && c < 0x20000) && c < 0xE0000;
}

uint32_t to_lower(uint32_t c) {
  if (c < 0x80) return c >= 'A' && c <= 'Z' ? c + 32 : c;
  if ((c >= 0xC0 && c <= 0xDE && c != 0xD7) || (c >= 0x391 && c <= 0x3A9) || (c >= 0x410 && c <= 0x42F)) return c + 32;
  if (c == 0x130) return 'i';
  if (c == 0x178) return 0xFF;
  if ((c >= 0x100 && c <= 0x137) || (c >= 0x14A && c <= 0x177) || (c >= 0x218 && c <= 0x21B) || (c >= 0x1E00 && c <= 0x1E95) || (c >= 0x1EA0 && c <= 0x1EFF) || (c >= 0x460 && c <= 0x481) ||
      (c >= 0x48A && c <= 0x4BF) || (c >= 0x4D0 && c <= 0x52F))
    return c == 0x131 ? c : c | 1;
  if ((c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17E)) return c & 1 ? c + 1 : c;
  if (c >= 0x400 && c <= 0x40F) return c + 80;
  switch (c) {
    case 0x386: return 0x3AC;
    case 0x388: return 0x3AD;
    case 0x389: return 0x3AE;
    case 0x38A: return 0x3AF;
    case 0x38C: return 0x3CC;
    case 0x38E: return 0x3CD;
    case 0x38F: return 0x3CE;
    case 0x18F: return 0x259;
    case 0x1A0: return 0x1A1;
    case 0x1AF: return 0x1B0;
    default: return c;
  }
}

uint32_t to_upper(uint32_t c) {
  if (c < 0x80) return c >= 'a' && c <= 'z' ? c - 32 : c;
  if ((c >= 0xE0 && c <= 0xFE && c != 0xF7) || (c >= 0x3B1 && c <= 0x3C9 && c != 0x3C2) || (c >= 0x430 && c <= 0x44F)) return c - 32;
  if (c == 0x3C2) return 0x3A3;
  if (c == 0xFF) return 0x178;
  if (c == 0x131) return 'I';
  if ((c >= 0x100 && c <= 0x137) || (c >= 0x14A && c <= 0x177) || (c >= 0x218 && c <= 0x21B) || (c >= 0x1E00 && c <= 0x1E95) || (c >= 0x1EA0 && c <= 0x1EFF) || (c >= 0x460 && c <= 0x481) ||
      (c >= 0x48A && c <= 0x4BF) || (c >= 0x4D0 && c <= 0x52F))
    return c == 0x130 ? c : c & ~1u;
  if ((c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17E)) return c & 1 ? c : c - 1;
  if (c >= 0x450 && c <= 0x45F) return c - 80;
  switch (c) {
    case 0x3AC: return 0x386;
    case 0x3AD: return 0x388;
    case 0x3AE: return 0x389;
    case 0x3AF: return 0x38A;
    case 0x3CC: return 0x38C;
    case 0x3CD: return 0x38E;
    case 0x3CE: return 0x38F;
    case 0x259: return 0x18F;
    case 0x1A1: return 0x1A0;
    case 0x1B0: return 0x1AF;
    default: return c;
  }
}

std::string clean_utf8(std::string_view s) {
  std::string out;
  out.reserve(s.size());
  const auto half = [&](size_t i, uint32_t& v) {
    if (i + 3 > s.size() || byte_at(s, i) != 0xED || (byte_at(s, i + 1) & 0xE0) != 0xA0 || !inside(s, i + 2)) return false;
    v = 0xD000u | static_cast<uint32_t>(byte_at(s, i + 1) & 0x3F) << 6 | static_cast<uint32_t>(byte_at(s, i + 2) & 0x3F);
    return true;
  };
  for (size_t i = 0; i < s.size();) {
    uint32_t a = 0, b = 0;
    if (half(i, a)) {
      if (a < 0xDC00 && half(i + 3, b) && b >= 0xDC00) {
        utf8_add(out, 0x10000 + ((a - 0xD800) << 10) + (b - 0xDC00));
        i += 6;
      } else {
        utf8_add(out, 0xFFFD);
        i += 3;
      }
      continue;
    }
    if (const size_t n = utf8_length(s, i)) {
      if (s[i] != 0) out.append(s, i, n);
      i += n;
      continue;
    }
    utf8_add(out, 0xFFFD);
    ++i;
  }
  return out;
}

std::vector<Span> find_spans(std::string_view s, const std::vector<std::string>& names) {
  std::vector<Span> out;
  const auto add = [&](size_t a, size_t b, Span::Kind k) {
    if (!out.empty() && out.back().end == a && k == Span::Edge && out.back().kind == Span::Edge) out.back().end = static_cast<uint32_t>(b);
    else out.push_back({static_cast<uint32_t>(a), static_cast<uint32_t>(b), k});
    return b;
  };
  for (size_t i = 0; i < s.size();) {
    const uint32_t c = here(s, i), last = before(s, i);
    size_t e = 0;
    if (!wordy(last) || east(last) || east(c)) {  // a word can start here
      for (const std::string& name : names)
        if (name.size() > e && s.compare(i, name.size(), name) == 0) {
          const uint32_t l = before(s, i + name.size()), r = here(s, i + name.size());
          if (!wordy(l) || !wordy(r) || east(l) || east(r)) e = name.size();
        }
      if (e) {
        i = add(i, i + e, Span::Word);
        continue;
      }
      if ((e = link(s, i)) != 0 || (e = mail_address(s, i)) != 0) {
        i = add(i, e, Span::Word);
        continue;
      }
      if ((c == '@' || c == '#' || (c == '/' && (last == 0 || blank(last)))) && wordy(here(s, i + 1))) {
        e = i + 1;
        while (e < s.size() && (wordy(here(s, e)) || (s[e] == '-' && wordy(here(s, e + 1))))) e = step(s, e);
        i = add(i, e, Span::Word);
        continue;
      }
      if (digit(c) && (here(s, i + 1) == 0xFE0F || here(s, i + 1) == 0x20E3)) {  // a digit as a picture
        e = i + 1;
        while (e < s.size() && joins_picture(here(s, e))) e = step(s, e);
        i = add(i, e, Span::Edge);
        continue;
      }
      if (wordy(c) && c < 0xE00) {  // aaaaaaa...: no word is that long where words have spaces between them, and it would cost seconds
        int letters = 0;
        for (e = i; e < s.size() && wordy(here(s, e)) && here(s, e) < 0xE00; e = step(s, e)) ++letters;
        if (letters > 60) {
          i = add(i, e, Span::Word);
          continue;
        }
      }
      if (c < 0x80 && name_letter(static_cast<char>(c))) {
        Span::Kind kind = Span::Word;
        if ((e = odd_word(s, i, kind)) != 0) {
          i = add(i, e, kind);
          continue;
        }
        while (i < s.size() && wordy(here(s, i)) && !east(here(s, i))) i = step(s, i);
        continue;
      }
    }
    if ((c == '{' || c == '[' || c == '<') && (e = bracket(s, i)) != 0) {
      i = add(i, e, c == '{' ? Span::Word : Span::Edge);
      continue;
    }
    if (c == '%' && (e = printf_mark(s, i)) != 0) {
      i = add(i, e, s[e - 1] == 's' || s[e - 1] == '%' || s[e - 1] == 'c' ? Span::Word : Span::Number);
      continue;
    }
    if (c == '$') {  // $name$ ${name}
      e = i + 1;
      if (e < s.size() && s[e] == '{') {
        e = bracket(s, e);
      } else {
        while (e < s.size() && name_letter(s[e])) ++e;
        e = e > i + 1 && e < s.size() && s[e] == '$' ? e + 1 : 0;
      }
      if (e) {
        i = add(i, e, Span::Word);
        continue;
      }
    }
    if (c == '\\' && i + 1 < s.size() && ascii_letter(byte_at(s, i + 1))) {  // a written \n
      i = add(i, i + 2, Span::Edge);
      continue;
    }
    if (picture(c)) {
      e = step(s, i);
      while (e < s.size() && (picture(here(s, e)) || joins_picture(here(s, e)))) e = step(s, e);
      i = add(i, e, Span::Edge);
      continue;
    }
    i = step(s, i);
  }
  return out;
}

std::vector<std::pair<size_t, size_t>> split_sentences(std::string_view s, const std::vector<Span>& spans) {
  std::vector<std::pair<size_t, size_t>> out;
  const auto skip = [&](size_t i) {
    while (i < s.size() && blank(here(s, i))) i = step(s, i);
    return i;
  };
  const auto add = [&](size_t a, size_t b) {
    while (b > a && blank(before(s, b))) b = step_back(s, b);
    if (b > a) out.emplace_back(a, b);
  };
  size_t start = skip(0), next = 0;
  for (size_t i = start; i < s.size();) {
    while (next < spans.size() && spans[next].end <= i) ++next;
    if (next < spans.size() && spans[next].start <= i) {
      i = spans[next].end;
      continue;
    }
    const uint32_t c = here(s, i);
    const bool wide = c == 0x3002 || c == 0xFF01 || c == 0xFF1F, dot = c == '.' || c == 0x2026;
    if (!wide && !dot && c != '!' && c != '?' && c != 0x61F && c != 0x6D4 && c != 0x964) {
      i = step(s, i);
      continue;
    }
    size_t e = step(s, i);
    while (e < s.size()) {  // the rest of "?!..." and what closes the sentence
      const uint32_t d = here(s, e);
      if (!(in(d, ".!?\"')") || d == 0x2026 || d == 0x3002 || d == 0xFF01 || d == 0xFF1F || d == 0xBB || d == 0x201D || d == 0x2019 || d == 0x300D || d == 0x300F)) break;
      e = step(s, e);
    }
    const size_t to = skip(e);
    bool cut = wide || to > e || e == s.size();
    if (cut && dot && e < s.size()) {
      const uint32_t d = here(s, to);
      if (is_letter(d) && to_upper(d) != d) cut = false;  // goes on with a small letter
      size_t w = i;
      while (w > start && !blank(before(s, w))) w = step_back(s, w);
      std::string word;
      for (char x : s.substr(w, i - w)) word += static_cast<char>(ascii_letter(static_cast<uint8_t>(x)) ? x | 32 : x);
      if (word.size() == 1 && ascii_letter(static_cast<uint8_t>(word[0])) && word != "i") cut = false;
      for (const char* a : kShort)
        if (word == a) cut = false;
      if (w == start && !word.empty() && word.find_first_not_of("0123456789") == std::string::npos) cut = false;  // "1. Open the door"
    }
    if (cut) {
      add(start, e);
      start = to;
    }
    i = cut ? to : e;
  }
  add(start, s.size());
  return out;
}

namespace {

struct Mark {
  std::string stand_in, original;
  bool glue_left = false, glue_right = false;  // a space was put between it and the letter beside it
};

std::string lower_ascii(std::string s) {
  for (char& c : s)
    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
  return s;
}

std::string small(std::string_view s, bool dotted) {
  std::string out;
  for (size_t i = 0; i < s.size(); i = step(s, i)) utf8_add(out, dotted && s[i] == 'I' ? 0x131 : to_lower(here(s, i)));
  return out;
}
std::string large(std::string_view s, bool dotted) {
  std::string out;
  for (size_t i = 0; i < s.size(); i = step(s, i)) utf8_add(out, dotted && s[i] == 'i' ? 0x130 : to_upper(here(s, i)));
  return out;
}

std::string capital_first(const std::string& s, bool dotted) {
  for (size_t i = 0; i < s.size(); i = step(s, i))
    if (is_letter(here(s, i))) {
      std::string up = s.substr(0, i);
      up += large(s.substr(i, step(s, i) - i), dotted);
      return up + s.substr(step(s, i));
    }
  return s;
}

std::vector<std::string> digit_runs(std::string_view s) {
  std::vector<std::string> out;
  for (size_t i = 0; i < s.size();) {
    size_t n = i;
    while (n < s.size() && digit(byte_at(s, n))) ++n;
    if (n > i) out.emplace_back(s.substr(i, n - i));
    i = std::max(n, i + 1);
  }
  return out;
}

class Work {
 public:
  Work(const TextOptions& o, const Sentences& s) : o_(o), s_(s) {}

  // One sentence, `spans` relative to it. False: cancelled
  bool sentence(std::string_view text, std::vector<Span> spans, std::string& out) {
    // emojis and tags at the ends stay where they are, and so does an @name that is called at the start
    size_t a = 0, b = text.size();
    while (!spans.empty() && spans.front().start == a && (spans.front().kind == Span::Edge || text[a] == '@') && !wordy(here(text, spans.front().end))) {
      a = spans.front().end;
      spans.erase(spans.begin());
      while (a < b && blank(here(text, a))) a = step(text, a);
    }
    while (!spans.empty() && spans.back().end == b && spans.back().kind == Span::Edge && spans.back().start >= a && !wordy(before(text, spans.back().start))) {
      b = spans.back().start;
      spans.pop_back();
      while (b > a && blank(before(text, b))) b = step_back(text, b);
    }
    for (Span& x : spans) x.start -= static_cast<uint32_t>(a), x.end -= static_cast<uint32_t>(a);
    const std::string_view core = text.substr(a, b - a);

    // Is there anything to translate, and is it SHOUTED? Models know shouting badly
    size_t letters = 0, capitals = 0, k = 0;
    for (size_t i = 0; i < core.size(); i = step(core, i)) {
      while (k < spans.size() && spans[k].end <= i) ++k;
      const uint32_t c = here(core, i);
      if ((k < spans.size() && spans[k].start <= i) || !is_letter(c)) continue;
      ++letters;
      capitals += to_lower(c) != c;
    }
    if (letters == 0) {
      out = text;
      return true;
    }
    const bool shout = capitals == letters && letters >= 4;

    std::string t;
    bool done = false;
    if (!attempt(core, spans, shout, 0, t, done)) return false;
    if (!done && !attempt(core, spans, shout, 1, t, done)) return false;
    if (!done && !in_parts(core, spans, shout, t)) return false;
    if (t.compare(0, 2, "- ") == 0 && core[0] != '-') t.erase(0, 2);  // learned from film subtitles
    out = std::string(text.substr(0, a)) + t + std::string(text.substr(b));
    return true;
  }

 private:
  const TextOptions& o_;
  const Sentences& s_;

  // Too long for the model: in two halves, at a comma or a space near the middle
  bool model(const std::string& text, std::string& out) {
    if (s_.length(text) <= 110) return s_.translate(text, out);
    size_t best = 0;
    double cost = 1e18;
    for (size_t i = step(text, 0); i < text.size(); i = step(text, i)) {
      const uint32_t c = here(text, i), last = before(text, i);
      double v = std::abs(static_cast<double>(i) - static_cast<double>(text.size()) / 2) / static_cast<double>(text.size());
      if (in(last, ",;") || last == 0x3001 || last == 0xFF0C || last == 0x60C) v += 0;
      else if (blank(c)) v += 0.2;
      else v += 5;  // no spaces at all: anywhere
      if (v < cost) cost = v, best = i;
    }
    if (best == 0) return s_.translate(text, out);
    size_t rest = best;
    while (rest < text.size() && blank(here(text, rest))) rest = step(text, rest);
    std::string x, y;
    if (!model(text.substr(0, best), x)) return false;
    if (rest < text.size() && !model(text.substr(rest), y)) return false;
    out = x + (o_.join_without_space || rest == best ? "" : " ") + y;
    return true;
  }

  bool attempt(std::string_view core, const std::vector<Span>& spans, bool shout, size_t round, std::string& out, bool& good) {
    const std::string low = lower_ascii(std::string(core));
    std::vector<Span> all = spans;
    if (round == 1) {  // now also the plain numbers
      all.clear();
      size_t k = 0;
      for (size_t i = 0; i < core.size();) {
        if (k < spans.size() && spans[k].start <= i) {
          all.push_back(spans[k]);
          i = std::max<size_t>(spans[k++].end, i);
          continue;
        }
        size_t n = i;
        while (n < core.size() && digit(byte_at(core, n))) ++n;
        if (n > i) all.push_back({static_cast<uint32_t>(i), static_cast<uint32_t>(n), Span::Number});
        i = std::max(n, i + 1);
      }
    }
    // Stand-ins that every model copies: "QZ1" for a word, a rare number for a number
    static const char* const heads[] = {"QZ", "ZX", "XQ", "QX", "ZQ", "XZ"};
    static const char* const numbers[] = {"7713", "8624", "9341", "6857", "5972", "4783", "3694", "2956", "8167", "7429", "9518", "6283"};
    std::string head;
    for (size_t i = 0; i < 6 && head.empty(); ++i)
      if (low.find(lower_ascii(heads[(i + round * 2) % 6])) == std::string::npos) head = heads[(i + round * 2) % 6];
    if (head.empty() || all.size() > 30) return true;

    std::vector<Mark> marks;
    std::string given;
    size_t at = 0, number = round * 5, word = 0;
    for (const Span& x : all) {
      given += core.substr(at, x.start - at);
      Mark m;
      m.original = core.substr(x.start, x.end - x.start);
      if (x.kind == Span::Number)
        for (size_t tries = 0; tries < 12 && m.stand_in.empty(); ++tries, ++number) {
          const char* const n = numbers[number % 12];
          if (low.find(n) == std::string::npos && given.find(n) == std::string::npos) m.stand_in = n;
        }
      if (m.stand_in.empty()) m.stand_in = head + std::to_string(++word);
      const uint32_t l = before(core, x.start), r = here(core, x.end);
      m.glue_left = wordy(l) && !east(l) && x.start > 0;
      m.glue_right = wordy(r) && !east(r);
      if (m.glue_left && !given.empty() && given.back() != ' ') given += ' ';
      given += m.stand_in;
      if (m.glue_right) given += ' ';
      marks.push_back(std::move(m));
      at = x.end;
    }
    given += core.substr(at);
    if (shout) {
      std::string calm = small(given, o_.dotted_i_source);
      size_t p = 0;
      for (const Mark& m : marks) {  // the stand-ins keep their capitals
        p = calm.find(lower_ascii(m.stand_in), p);
        if (p == std::string::npos) return true;
        calm.replace(p, m.stand_in.size(), m.stand_in);
        p += m.stand_in.size();
      }
      given = capital_first(calm, o_.dotted_i_source);
    }

    std::string t;
    if (!model(given, t)) return false;
    if (t.empty()) return true;
    if (shout) t = large(t, o_.dotted_i);

    if (round == 0) {  // each number that the player wrote must still be there
      std::vector<std::string> have = digit_runs(t);
      for (const std::string& r : digit_runs(given)) {
        const auto i = std::find(have.begin(), have.end(), r);
        if (i == have.end()) return true;
        have.erase(i);
      }
    }
    std::vector<std::pair<size_t, size_t>> where;  // place, mark
    const std::string lt = lower_ascii(t);
    for (size_t k = 0; k < marks.size(); ++k) {
      const std::string w = lower_ascii(marks[k].stand_in);
      size_t found = std::string::npos;
      for (size_t i = lt.find(w); i != std::string::npos; i = lt.find(w, i + 1)) {
        const uint32_t l = before(lt, i), r = here(lt, i + w.size());
        if (digit(r) || digit(l) || ascii_letter(l)) continue;
        if (found != std::string::npos) return true;  // twice
        found = i;
      }
      if (found == std::string::npos) return true;  // lost
      where.emplace_back(found, k);
    }
    std::sort(where.begin(), where.end());
    out.clear();
    at = 0;
    for (const auto& [place, k] : where) {
      const Mark& m = marks[k];
      size_t from = place;
      if (m.glue_left && from > at && t[from - 1] == ' ') --from;
      out += t.substr(at, from - at);
      out += m.original;
      at = place + m.stand_in.size();
      if (m.glue_right && at < t.size() && t[at] == ' ') ++at;
    }
    out += t.substr(at);
    good = true;
    return true;
  }

  // The last way: what is between the kept parts, one after the other. The order of the words can suffer, nothing gets lost
  bool in_parts(std::string_view core, const std::vector<Span>& spans, bool shout, std::string& out) {
    out.clear();
    const auto part = [&](std::string_view p) {
      size_t a = 0, b = p.size();
      while (a < b && !is_letter(here(p, a))) a = step(p, a);
      while (b > a && !is_letter(before(p, b))) b = step_back(p, b);
      std::string t;
      if (b > a) {
        const std::string given(p.substr(a, b - a));
        if (!model(shout ? capital_first(small(given, o_.dotted_i_source), o_.dotted_i_source) : given, t)) return false;
        if (shout) t = large(t, o_.dotted_i);
      }
      out += std::string(p.substr(0, a)) + t + std::string(p.substr(b));
      return true;
    };
    size_t at = 0;
    for (const Span& x : spans) {
      if (!part(core.substr(at, x.start - at))) return false;
      out += core.substr(x.start, x.end - x.start);
      at = x.end;
    }
    return part(core.substr(at));
  }
};

}  // namespace

bool translate_all(const std::string& text, const TextOptions& o, const Sentences& s, std::string& out) {
  out.clear();
  Work work(o, s);
  for (size_t i = 0; i < text.size();) {
    size_t e = text.find_first_of("\r\n", i);
    if (e == std::string::npos) e = text.size();
    const std::string_view line = std::string_view(text).substr(i, e - i);
    const std::vector<Span> spans = find_spans(line, o.names);
    size_t at = 0, k = 0;
    for (const auto& [a, b] : split_sentences(line, spans)) {
      std::vector<Span> mine;
      while (k < spans.size() && spans[k].end <= b) {
        if (spans[k].start >= a) mine.push_back({static_cast<uint32_t>(spans[k].start - a), static_cast<uint32_t>(spans[k].end - a), spans[k].kind});
        ++k;
      }
      const std::string_view gap = line.substr(at, a - at);
      if (at > 0 && gap.empty() && !o.join_without_space) out += ' ';  // 。 has no space behind it, a full stop has
      else if (!(o.join_without_space && at > 0 && gap == " ")) out += gap;
      std::string t;
      if (!work.sentence(line.substr(a, b - a), std::move(mine), t)) return false;
      out += t;
      at = b;
    }
    out += line.substr(at);
    while (e < text.size() && (text[e] == '\r' || text[e] == '\n')) out += text[e++];
    i = e;
  }
  return true;
}

}  // namespace tl
