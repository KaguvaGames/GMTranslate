// Which language is a text in? Letters that only one language uses decide at once; the rest is told apart by groups of letters, with a
// small table that tools/detect/train.py learned.
#pragma once
#include <string>
#include <string_view>
#include <vector>

namespace tl {

struct Guess {
  std::string code;
  float p = 0;
};
// The best guesses, the best first. Empty: no letters in the text. `likely`: languages to prefer when the text leaves it open
std::vector<Guess> detect(std::string_view text, const std::vector<std::string>& likely, size_t most = 5);

}  // namespace tl
