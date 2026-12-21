#include "tl_detect.h"

#include <algorithm>
#include <cmath>
#include <map>

#include "tl_lang.h"
#include "tl_spm.h"
#include "tl_text.h"

namespace tl {
namespace {

#include "tl_detect_data.inc"

enum Script { None, Latin, Cyrillic, Arabic, Indian, Own };

Script script(uint32_t c, const char*& own) {
  static const struct {
    uint32_t from, to;
    const char* code;
  } ranges[] = {{0x370, 0x3FF, "el"}, {0x530, 0x58F, "hy"}, {0x590, 0x5FF, "he"}, {0x980, 0x9FF, "bn"}, {0xA00, 0xA7F, "pa"}, {0xA80, 0xAFF, "gu"}, {0xB80, 0xBFF, "ta"},
                {0xC00, 0xC7F, "te"}, {0xC80, 0xCFF, "kn"}, {0xD00, 0xD7F, "ml"}, {0xD80, 0xDFF, "si"}, {0xE00, 0xE7F, "th"}, {0xE80, 0xEFF, "lo"}, {0x1000, 0x109F, "my"},
                {0x10A0, 0x10FF, "ka"}, {0x1100, 0x11FF, "ko"}, {0x1780, 0x17FF, "km"}, {0x1F00, 0x1FFF, "el"}, {0x3005, 0x3006, "zh"}, {0x3041, 0x30FF, "ja"}, {0x3130, 0x318F, "ko"},
                {0x3400, 0x9FFF, "zh"}, {0xAC00, 0xD7AF, "ko"}, {0xF900, 0xFAFF, "zh"}, {0xFF66, 0xFF9F, "ja"}, {0x20000, 0x3FFFF, "zh"}};
  if (c < 0x250 || (c >= 0x1E00 && c < 0x1F00)) return Latin;
  if (c >= 0x400 && c < 0x530) return Cyrillic;
  if ((c >= 0x600 && c < 0x780) || (c >= 0xFB50 && c < 0xFE00) || (c >= 0xFE70 && c < 0xFF00)) return Arabic;
  if (c >= 0x900 && c < 0x980) return Indian;
  for (const auto& r : ranges)
    if (c >= r.from && c <= r.to) return own = r.code, Own;
  return None;
}

// Common characters that only one way of writing Chinese has
bool only_traditional(uint32_t c) {
  static const std::string_view all = "們這個來說時為國對會後過麼還學開沒見長問點現樣經頭發實愛當動機關無電話親媽聽書車馬門錢間東視覺讓從應該歡謝請誰嗎難處業總體認識買賣寫讀遊戲隊戰贏輸殺敵邊進遠線級錯誤給裡樂場務號備獲";
  for (size_t i = 0, n; i < all.size(); i += n)
    if (utf8_at(all, i, n) == c) return true;
  return false;
}
bool only_simplified(uint32_t c) {
  static const std::string_view all = "们这个来说时为国对会后过么还学开没见长问点现样经头发实爱当动机关无电话亲妈听书车马门钱间东视觉让从应该欢谢请谁吗难处业总体认识买卖写读游戏队战赢输杀敌边进远线级错误给里乐场务号备获";
  for (size_t i = 0, n; i < all.size(); i += n)
    if (utf8_at(all, i, n) == c) return !only_traditional(c);
  return false;
}

size_t place(const std::vector<uint32_t>& w, size_t at, size_t n, uint32_t kind) {
  uint32_t h = 2166136261u ^ kind;
  for (size_t i = 0; i < n; ++i) h = (h ^ w[at + i]) * 16777619u;
  h ^= h >> 15;
  return h % static_cast<uint32_t>(kBuckets);
}

Script script_of(const std::string& code) {
  for (const char* c : {"be", "bg", "ru", "uk"})
    if (code == c) return Cyrillic;
  for (const char* c : {"ar", "fa", "ug", "ur"})
    if (code == c) return Arabic;
  return code == "hi" || code == "mr" ? Indian : Latin;
}

}  // namespace

std::vector<Guess> detect(std::string_view text, const std::vector<std::string>& likely, size_t most) {
  // names, links and placeholders say nothing about the language
  std::vector<Span> spans;
  if (text.size() <= 4000) spans = find_spans(text, {});
  else text = text.substr(0, 4000);

  std::map<std::string, float> owns;
  float shares[6] = {};
  int hans = 0, hant = 0, kana = 0;
  std::vector<uint32_t> word;
  int32_t sum[kSize] = {}, count = 0;
  const auto finish = [&] {
    if (word.empty()) return;
    std::vector<uint32_t> w{' '};
    w.insert(w.end(), word.begin(), word.end());
    w.push_back(' ');
    const auto add = [&](size_t k) {
      for (int i = 0; i < kSize; ++i) sum[i] += kGroups[k][i];
      ++count;
    };
    for (size_t n = 1; n <= 4; ++n)
      for (size_t i = 0; i + n <= w.size(); ++i)
        if (n > 1 || w[i] != ' ') add(place(w, i, n, static_cast<uint32_t>(n)));
    if (word.size() > 2) add(place(word, 0, word.size(), 5));
    word.clear();
  };
  size_t k = 0;
  for (size_t i = 0, n; i < text.size(); i += n) {
    while (k < spans.size() && spans[k].end <= i) ++k;
    if (k < spans.size() && spans[k].start <= i) {
      finish();
      n = spans[k].end - i;
      continue;
    }
    const uint32_t c = utf8_at(text, i, n);
    const bool mark = (c >= 0x64B && c <= 0x652) || (c >= 0x900 && c <= 0x963);  // vowel signs
    if (!is_letter(c) && !mark) {
      finish();
      continue;
    }
    const char* own = "";
    const Script s = script(c, own);
    if (s == Own) {
      finish();
      // one Chinese character says as much as half a word
      owns[own] += c >= 0x3400 && c <= 0x9FFF ? 2.0f : 1.0f;
      shares[Own] += c >= 0x3400 && c <= 0x9FFF ? 2.0f : 1.0f;
      if (own[0] == 'j') ++kana;
      if (own[0] == 'z') hant += only_traditional(c), hans += only_simplified(c);
      continue;
    }
    shares[s] += 1;
    if (s != None) word.push_back(to_lower(c));
  }
  finish();

  std::vector<Guess> out;
  const float total = shares[Latin] + shares[Cyrillic] + shares[Arabic] + shares[Indian] + shares[Own];
  if (total == 0) return out;
  const auto liked = [&](const std::string& code) {
    for (const std::string& l : likely)
      if (reads(l, code) == 2 || l == code) return true;
    return false;
  };
  if (shares[Own] * 2 >= total) {
    // Japanese is mostly Chinese characters with some kana between them
    if (kana > 0 && owns.count("zh")) {
      const float zh = owns["zh"];
      if (static_cast<float>(kana) * 8 >= zh) owns["ja"] += zh, owns.erase("zh");
    }
    if (owns.count("zh")) {
      const bool old = hant != hans ? hant > hans : liked("zh-hant") && !liked("zh");
      if (old) owns["zh-hant"] = owns["zh"], owns.erase("zh");
    }
    for (const auto& [code, n] : owns) out.push_back({code, n / total});
  } else if (count > 0) {
    float score[kLanguages], top = -1e30f;
    for (int l = 0; l < kLanguages; ++l) {
      int64_t v = 0;
      for (int i = 0; i < kSize; ++i) v += static_cast<int64_t>(sum[i]) * kLast[i][l];
      score[l] = static_cast<float>(v) * kScale / static_cast<float>(count) + kBias[l];
      const std::string code = kCodes[l];
      const Script s = script_of(code);
      const float share = code == "sr" ? shares[Latin] + shares[Cyrillic] : shares[s];
      if (share == 0) score[l] = -1e30f;
      else if (liked(code)) score[l] += 1.5f;
      top = std::max(top, score[l]);
    }
    float all = 0;
    for (float& v : score) all += v = v < -1e29f ? 0.0f : std::exp(v - top);
    for (int l = 0; l < kLanguages; ++l)
      if (score[l] / all > 0.001f) out.push_back({kCodes[l], score[l] / all});
  }
  std::stable_sort(out.begin(), out.end(), [](const Guess& a, const Guess& b) { return a.p > b.p; });
  if (out.size() > most) out.resize(most);
  return out;
}

}  // namespace tl
