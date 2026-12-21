// The whole working side without GameMaker: translates a text file, one line at a time, and measures.
//   bench <from> <to> <text file> <a.gmtr> [b.gmtr ...] [kernel=plain|ssse3|avx2|neon|...]
//   bench detect <text file>      the language of each line
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iterator>

#include "tl_detect.h"
#include "tl_host.h"
#include "tl_kernels.h"

static double now() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static bool read(const std::string& p, std::string& to) {
  std::ifstream f(p, std::ios::binary);
  to.assign(std::istreambuf_iterator<char>(f), {});
  return !to.empty();
}
int main(int argc, char** argv) {
  if (argc == 3 && std::string(argv[1]) == "detect") {
    std::ifstream f(argv[2]);
    for (std::string line; std::getline(f, line);) {
      for (const tl::Guess& g : tl::detect(line, {}, 3)) printf("%s %.2f  ", g.code.c_str(), static_cast<double>(g.p));
      printf("| %s\n", line.c_str());
    }
    return 0;
  }
  if (argc < 5) return 2;
  double total = 0, words = 0;
  int bad = 0;
  const auto emit = [&](tl::Event& e) {
    if (e.kind == tl::Event::Loaded) {
      if (e.status) printf("ERROR %s\n", e.error.c_str()), exit(1);
      fprintf(stderr, "%s -> %s: load %.0f ms, %.1f MB\n", e.facts.from.c_str(), e.facts.to.c_str(), e.facts.load_ms, e.facts.bytes / 1e6);
      return;
    }
    total += e.ms;
    for (const tl::Text& t : e.texts) {
      bad += t.status != 0;
      printf("%s\n", t.status ? t.error.c_str() : t.text.c_str());
    }
  };
  tl::Host host({emit, [](int32_t) { return false; }, read, now});
  for (int i = 4; i < argc; ++i) {
    const std::string a = argv[i];
    if (a.rfind("kernel=", 0) == 0) {
      if (!tl::dot_rows_force(a.c_str() + 7)) return printf("no kernel %s\n", a.c_str() + 7), 2;
      continue;
    }
    tl::Command c;
    c.kind = tl::Command::Load;
    c.path = a;
    host.add(std::move(c));
  }
  while (host.busy()) host.step();
  std::ifstream f(argv[3]);
  for (std::string line; std::getline(f, line);) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    tl::Command c;
    c.kind = tl::Command::Translate;
    c.texts.emplace_back();
    c.texts[0].original = line;
    c.texts[0].from = argv[1];
    c.texts[0].to = argv[2];
    for (char x : line) words += x == ' ';
    ++words;
    host.add(std::move(c));
    while (host.busy()) host.step();
  }
  fprintf(stderr, "%s: %.0f ms, %.0f words, %.0f words/s, %d failed\n", tl::dot_rows_name(), total, words, words / total * 1000, bad);
}
