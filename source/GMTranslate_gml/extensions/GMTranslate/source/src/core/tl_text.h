// Everything around the model: lines and sentences, and the parts of a text that must come out as they went in (names, placeholders,
// tags, links, emojis, numbers).
#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace tl {

struct Sentences {
  // Translates one sentence. False: stop everything (cancelled).
  std::function<bool(const std::string& in, std::string& out)> translate;
  // How many pieces the sentence has for the model
  std::function<size_t(const std::string& in)> length;
};

struct TextOptions {
  std::vector<std::string> names;   // kept as they are
  bool join_without_space = false;  // Japanese and Chinese
  bool dotted_i_source = false, dotted_i = false;  // Turkish and Azerbaijani: i and I are not one letter
};

struct Span {
  enum Kind : uint8_t { Word, Number, Edge };  // Edge: emojis and tags, which can also be cut off at the start or the end
  uint32_t start = 0, end = 0;
  Kind kind = Word;
};

std::vector<Span> find_spans(std::string_view line, const std::vector<std::string>& names);
// Start and end of each sentence; the spaces between them are left out
std::vector<std::pair<size_t, size_t>> split_sentences(std::string_view line, const std::vector<Span>& spans);
bool translate_all(const std::string& text, const TextOptions& o, const Sentences& s, std::string& out);

bool is_letter(uint32_t c);
uint32_t to_lower(uint32_t c);
uint32_t to_upper(uint32_t c);
std::string clean_utf8(std::string_view s);  // joins the halves of emojis that a browser sends, replaces broken bytes

}  // namespace tl
