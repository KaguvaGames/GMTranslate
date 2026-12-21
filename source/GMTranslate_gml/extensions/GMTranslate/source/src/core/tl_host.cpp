#include "tl_host.h"

#include <cstddef>
#include <algorithm>

#include "tl_detect.h"
#include "tl_lang.h"
#include "tl_pack.h"
#include "tl_text.h"

namespace tl {

Host::Host(HostCalls calls) : calls_(std::move(calls)) {}
Host::~Host() = default;

void Host::add(Command&& c) {
  work_.emplace_back();
  work_.back().c = std::move(c);
}

void Host::step() {
  if (work_.empty()) return;
  size_t at = 0;
  // A chat line doesn't wait for a long batch. Loading and freeing stay in their order
  if (work_[0].c.kind == Command::Translate && !work_[0].c.single)
    for (size_t i = 1; i < work_.size() && work_[i].c.kind == Command::Translate; ++i)
      if (work_[i].c.single) {
        at = i;
        break;
      }
  Job& j = work_[at];
  Command& c = j.c;
  if (c.kind == Command::Load) {
    load(c);
  } else if (c.kind == Command::Free) {
    for (size_t i = 0; i < models_.size(); ++i)
      if (models_[i]->id == c.id) {
        models_.erase(models_.begin() + static_cast<std::ptrdiff_t>(i));
        break;
      }
  } else {
    const double start = calls_.clock();
    if (j.next < c.texts.size() && !calls_.stop(c.id)) translate(c, c.texts[j.next++]);
    j.ms += calls_.clock() - start;
    const bool stopped = calls_.stop(c.id);
    if (!stopped && j.next < c.texts.size()) return;
    Event e;
    e.kind = Event::Done;
    e.id = c.id;
    e.ms = j.ms;
    if (stopped) {
      e.status = Cancelled;
      e.error = "the job was cancelled";
      for (Text& t : c.texts)
        if (t.status == Cancelled || &t - c.texts.data() >= static_cast<std::ptrdiff_t>(j.next)) t.status = Cancelled, t.error = e.error, t.text.clear();
    } else {
      for (const Text& t : c.texts)
        if (t.status != Ok && e.status == Ok) e.status = t.status, e.error = t.error;
    }
    e.texts = std::move(c.texts);
    work_.erase(work_.begin() + static_cast<std::ptrdiff_t>(at));
    calls_.emit(e);
    return;
  }
  work_.erase(work_.begin() + static_cast<std::ptrdiff_t>(at));
}

void Host::load(Command& c) {
  const double start = calls_.clock();
  Event e;
  e.kind = Event::Loaded;
  e.id = c.id;
  const auto fail = [&](Status s, const std::string& why) {
    e.status = s;
    e.error = why;
    calls_.emit(e);
  };
  if (!c.path.empty() && !calls_.read(c.path, c.bytes)) return fail(FileNotFound, "there is no file \"" + c.path + "\"");
  auto m = std::make_unique<Loaded>();
  ModelFiles files;
  PackFacts facts;
  std::string error;
  if (!read_pack(reinterpret_cast<const uint8_t*>(c.bytes.data()), c.bytes.size(), files, facts, error)) return fail(LoadFailed, error);
  std::string().swap(c.bytes);
  if (!m->model.load(std::move(files), error)) return fail(LoadFailed, error);
  m->id = c.id;
  m->from = e.facts.from = clean_code(facts.from);
  m->to = e.facts.to = clean_code(facts.to);
  e.facts.name = facts.name;
  e.facts.license = facts.license;
  e.facts.source = facts.source;
  e.facts.bytes = static_cast<double>(m->model.memory());
  models_.push_back(std::move(m));
  e.facts.load_ms = calls_.clock() - start;
  calls_.emit(e);
}

Host::Loaded* Host::find(const std::string& from, const std::string& to) {
  Loaded* best = nullptr;
  int fit = 0;
  for (const auto& m : models_)
    if (const int r = m->to == to ? reads(m->from, from) : 0; r && r >= fit) best = m.get(), fit = r;
  return best;
}

bool Host::run(Loaded& m, const std::string& text, const std::vector<std::string>& names, int32_t job, std::string& out) {
  TextOptions o;
  o.names = names;
  o.join_without_space = m.to == "ja" || m.to == "zh" || m.to == "zh-hant";
  o.dotted_i = m.to == "tr" || m.to == "az";
  o.dotted_i_source = m.from == "tr" || m.from == "az";
  const std::function<bool()> stop = [&] { return calls_.stop(job); };
  Sentences s;
  s.translate = [&](const std::string& in, std::string& to) {
    if (stop()) return false;
    m.model.source().encode(m.model.source().normalize(in), tokens_);
    if (!m.model.translate(tokens_, pieces_, from_, stop)) return false;
    to = m.model.target().decode(pieces_.data(), pieces_.size());
    return true;
  };
  s.length = [&](const std::string& in) {
    m.model.source().encode(m.model.source().normalize(in), tokens_);
    return tokens_.size();
  };
  return translate_all(text, o, s, out);
}

void Host::translate(Command& c, Text& t) {
  const double start = calls_.clock();
  const std::string text = clean_utf8(t.original);
  if (t.from == "auto") {
    std::vector<std::string> likely{t.to};
    for (const auto& m : models_)
      if (m->to == t.to || (m->to == "en" && find("en", t.to))) likely.push_back(m->from);
    const std::vector<Guess> g = detect(text, likely, 1);
    t.from = g.empty() ? "" : g[0].code;
    t.from_p = g.empty() ? 0 : g[0].p;
  }
  if (t.from.empty() || t.from == t.to || (reads(t.to, t.from) == 2)) {  // nothing to do: no words, or the right language already
    t.text = t.original;
    t.route = RouteSame;
  } else {
    Loaded *a = find(t.from, t.to), *b = nullptr;
    if (!a && t.from != "en" && t.to != "en") {
      a = find(t.from, "en");
      b = find("en", t.to);
      if (!b) a = nullptr;
    }
    bool done = true;
    if (!a) {
      t.status = NoModel;
      t.error = "no model is loaded that translates from \"" + t.from + "\" to \"" + t.to + "\"";
    } else if (b) {
      std::string english;
      t.route = RouteEnglish;
      done = run(*a, text, c.names, c.id, english) && run(*b, english, c.names, c.id, t.text);
    } else {
      t.route = RouteDirect;
      done = run(*a, text, c.names, c.id, t.text);
    }
    if (!done) t.status = Cancelled;
  }
  t.ms = calls_.clock() - start;
}

}  // namespace tl
