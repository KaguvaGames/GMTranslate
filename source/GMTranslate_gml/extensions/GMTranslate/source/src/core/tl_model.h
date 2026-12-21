// One direction of translation, for example English -> Spanish: reads the model files of Firefox Translations and runs them.
// The files are Marian's: a transformer that reads the sentence, and a small recurrent part that writes the translation.
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "tl_spm.h"

namespace tl {

using Bytes = std::vector<uint8_t>;

struct ModelFiles {
  Bytes model, source_vocab, target_vocab;  // `target_vocab` is empty when both languages share one
};

class Model {
 public:
  Model();
  ~Model();
  // Checks everything before it is used. False: `error` says what is wrong, in simple words.
  bool load(ModelFiles&& files, std::string& error);

  const Vocab& source() const;
  const Vocab& target() const;
  size_t memory() const;  // bytes

  // `in` without the end mark. Writes the target pieces, and for each the source piece that it comes from (in.size(): the end mark).
  // `stop` is asked between steps. False: it said stop.
  bool translate(const std::vector<Token>& in, std::vector<uint32_t>& out, std::vector<uint32_t>& from, const std::function<bool()>& stop);

 private:
  struct Data;
  std::unique_ptr<Data> d_;
};

}  // namespace tl
