// Names and codes of languages
#pragma once
#include <string>
#include <string_view>
#include <vector>

namespace tl {

struct Language {
  const char *code, *name, *own;
};
const std::vector<Language>& languages();
const Language* find_language(std::string_view code);

// "EN_us" -> "en", "zh-TW" -> "zh-hant", "nb" -> "no". Codes that are not known stay as they are, in small letters
std::string clean_code(std::string_view code);
// Can a model that reads `model` read texts in `language`? 2: yes, 1: well enough ("zh" reads "zh-hant"), 0: no
int reads(const std::string& model, const std::string& language);

}  // namespace tl
