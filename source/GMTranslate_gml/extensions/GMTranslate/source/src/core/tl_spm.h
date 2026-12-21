// Cuts text into the pieces that a model knows, and back. Reads SentencePiece's .spm files (unigram models) by itself.
#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace tl {

struct Token {
  uint32_t id = 0;
  uint32_t start = 0, end = 0;  // the bytes of the normalised text that it stands for
};

class Vocab {
 public:
  // Keeps pointers into the data: it must stay alive as long as this object. False: `error` says why.
  bool load(const uint8_t* data, size_t size, std::string& error);

  size_t size() const { return pieces_.size(); }
  uint32_t eos() const { return eos_; }
  uint32_t unk() const { return unk_; }
  std::string normalize(std::string_view text) const;  // spaces become U+2581
  void encode(std::string_view text, std::vector<Token>& out) const;
  std::string decode(const uint32_t* ids, size_t n) const;
  std::string_view piece(uint32_t id) const { return pieces_[id].text; }

 private:
  enum Kind : uint8_t { Normal = 1, Unknown = 2, Control = 3, UserDefined = 4, Unused = 5, Byte = 6 };
  struct Piece {
    std::string_view text;
    float score = 0;
    Kind kind = Normal;
    uint8_t byte = 0;
  };
  size_t replace(std::string_view in, std::string_view& out) const;

  std::vector<Piece> pieces_;
  std::vector<uint32_t> sorted_;  // normal pieces by their bytes
  int32_t bytes_[256];
  std::vector<uint32_t> trie_;  // the double array of the normaliser
  std::string_view replacements_;
  float unk_score_ = 0;
  uint32_t eos_ = 0, unk_ = 1;
  bool dummy_prefix_ = true, trim_ = true;
};

size_t utf8_length(std::string_view s, size_t at);  // 1 to 4; 0: not valid here
uint32_t utf8_at(std::string_view s, size_t at, size_t& length);  // not valid: U+FFFD, length 1
void utf8_add(std::string& s, uint32_t c);

}  // namespace tl
