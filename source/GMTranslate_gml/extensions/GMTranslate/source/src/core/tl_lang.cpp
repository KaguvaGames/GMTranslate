#include "tl_lang.h"

namespace tl {

const std::vector<Language>& languages() {
  static const std::vector<Language> all = {
      {"af", "Afrikaans", "Afrikaans"}, {"ar", "Arabic", "العربية"}, {"az", "Azerbaijani", "Azərbaycanca"}, {"be", "Belarusian", "Беларуская"},
      {"bg", "Bulgarian", "Български"}, {"bn", "Bengali", "বাংলা"}, {"bs", "Bosnian", "Bosanski"}, {"ca", "Catalan", "Català"},
      {"cs", "Czech", "Čeština"}, {"cy", "Welsh", "Cymraeg"}, {"da", "Danish", "Dansk"}, {"de", "German", "Deutsch"},
      {"el", "Greek", "Ελληνικά"}, {"en", "English", "English"}, {"es", "Spanish", "Español"}, {"et", "Estonian", "Eesti"},
      {"eu", "Basque", "Euskara"}, {"fa", "Persian", "فارسی"}, {"fi", "Finnish", "Suomi"}, {"fr", "French", "Français"},
      {"ga", "Irish", "Gaeilge"}, {"gl", "Galician", "Galego"}, {"gu", "Gujarati", "ગુજરાતી"}, {"hbs", "Serbo-Croatian", "Srpskohrvatski"},
      {"he", "Hebrew", "עברית"}, {"hi", "Hindi", "हिन्दी"}, {"hr", "Croatian", "Hrvatski"}, {"hu", "Hungarian", "Magyar"},
      {"hy", "Armenian", "Հայերեն"}, {"id", "Indonesian", "Bahasa Indonesia"}, {"is", "Icelandic", "Íslenska"}, {"it", "Italian", "Italiano"},
      {"ja", "Japanese", "日本語"}, {"ka", "Georgian", "ქართული"}, {"km", "Khmer", "ខ្មែរ"}, {"kn", "Kannada", "ಕನ್ನಡ"},
      {"ko", "Korean", "한국어"}, {"lo", "Lao", "ລາວ"}, {"lt", "Lithuanian", "Lietuvių"}, {"lv", "Latvian", "Latviešu"},
      {"ml", "Malayalam", "മലയാളം"}, {"mr", "Marathi", "मराठी"}, {"ms", "Malay", "Bahasa Melayu"}, {"my", "Burmese", "မြန်မာ"},
      {"nl", "Dutch", "Nederlands"}, {"no", "Norwegian", "Norsk"}, {"pa", "Punjabi", "ਪੰਜਾਬੀ"}, {"pl", "Polish", "Polski"},
      {"pt", "Portuguese", "Português"}, {"ro", "Romanian", "Română"}, {"ru", "Russian", "Русский"}, {"si", "Sinhala", "සිංහල"},
      {"sk", "Slovak", "Slovenčina"}, {"sl", "Slovenian", "Slovenščina"}, {"sq", "Albanian", "Shqip"}, {"sr", "Serbian", "Српски"},
      {"sv", "Swedish", "Svenska"}, {"sw", "Swahili", "Kiswahili"}, {"ta", "Tamil", "தமிழ்"}, {"te", "Telugu", "తెలుగు"},
      {"th", "Thai", "ไทย"}, {"tl", "Tagalog", "Tagalog"}, {"tr", "Turkish", "Türkçe"}, {"ug", "Uyghur", "ئۇيغۇرچە"},
      {"uk", "Ukrainian", "Українська"}, {"ur", "Urdu", "اردو"}, {"vi", "Vietnamese", "Tiếng Việt"}, {"zh", "Chinese (simplified)", "简体中文"},
      {"zh-hant", "Chinese (traditional)", "繁體中文"}};
  return all;
}

const Language* find_language(std::string_view code) {
  for (const Language& l : languages())
    if (code == l.code) return &l;
  return nullptr;
}

std::string clean_code(std::string_view code) {
  std::string c;
  for (char x : code)
    if (x != ' ') c += x == '_' ? '-' : x >= 'A' && x <= 'Z' ? static_cast<char>(x + 32) : x;
  if (c == "zh-tw" || c == "zh-hk" || c == "zh-mo" || c.rfind("zh-hant", 0) == 0) return "zh-hant";
  if (const size_t i = c.find('-'); i != std::string::npos && c != "zh-hant") c.resize(i);
  static const char* const other[][2] = {{"nb", "no"}, {"nn", "no"}, {"iw", "he"}, {"in", "id"}, {"fil", "tl"}, {"sh", "hbs"}, {"cmn", "zh"}, {"pes", "fa"}, {"zsm", "ms"}};
  for (const auto& o : other)
    if (c == o[0]) return o[1];
  return c;
}

int reads(const std::string& model, const std::string& language) {
  if (model == language) return 2;
  if (model == "hbs") return language == "bs" || language == "hr" || language == "sr" ? 2 : 0;
  if (language == "hbs") return model == "hr" || model == "sr" || model == "bs" ? 1 : 0;
  return (model == "zh" && language == "zh-hant") || (model == "zh-hant" && language == "zh") ? 1 : 0;
}

}  // namespace tl
