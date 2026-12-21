#include "tl_front.h"

#include <algorithm>
#include <list>
#include <map>
#include <mutex>

#include "tl_lang.h"

namespace tl::front {
namespace {

struct Job {
  JobCallback done;
  std::vector<Text> texts;
  std::vector<size_t> asked;  // which of them the working side has
  std::string about;          // from, to and names: the first part of the cache's keys
  bool keep = false, cancelled = false;
};
struct Cached {
  std::string key;
  Text text;
  size_t size() const { return key.size() + text.text.size() * 2 + 200; }
};
struct Model {
  ModelState state;
  ModelCallback loaded;
};
struct All {
  std::mutex lock;
  std::map<int32_t, Model> models;
  std::map<int32_t, Job> jobs;
  int32_t next = 1;
  std::string error;
  std::vector<std::string> names;
  std::list<Cached> cache;  // the last used first
  std::map<std::string, std::list<Cached>::iterator> cache_index;
  size_t cache_bytes = 0, cache_limit = 1000000;
};
All& all() {  // never destroyed: the thread may still look at it while the game closes
  static All* a = new All;
  return *a;
}
using Guard = std::lock_guard<std::mutex>;

constexpr size_t kMostBytes = 1000000, kMostTexts = 10000, kMostNames = 1000;

void forget_oldest(All& a) {
  while (a.cache_bytes > a.cache_limit && !a.cache.empty()) {
    a.cache_bytes -= a.cache.back().size();
    a.cache_index.erase(a.cache.back().key);
    a.cache.pop_back();
  }
}
void forget_all(All& a) {
  a.cache.clear();
  a.cache_index.clear();
  a.cache_bytes = 0;
}
bool good_code(const std::string& c) {
  if (c.size() < 2 || c.size() > 12) return false;
  for (char x : c)
    if (!((x >= 'a' && x <= 'z') || x == '-')) return false;
  return true;
}
std::string number(int32_t n) { return std::to_string(n); }

// Everybody who waits gets an answer
void end_everything(int32_t status, const std::string& why, bool forget) {
  std::vector<std::pair<ModelState, ModelCallback>> models;
  std::vector<std::pair<JobResult, JobCallback>> jobs;
  {
    Guard g(all().lock);
    for (auto& [id, m] : all().models) {
      m.state.ready = false;
      m.state.status = status;
      m.state.error = why;
      if (m.loaded) models.emplace_back(m.state, std::move(m.loaded));
      m.loaded = nullptr;
    }
    for (auto& [id, j] : all().jobs) {
      JobResult r;
      r.job = id;
      r.status = status;
      r.error = why;
      r.texts = std::move(j.texts);
      for (Text& t : r.texts)
        if (!t.cached) t.status = status, t.error = why;
      if (j.done) jobs.emplace_back(std::move(r), std::move(j.done));
    }
    all().jobs.clear();
    if (forget) all().models.clear();
    forget_all(all());
  }
  for (auto& [s, f] : models) f(s);
  for (auto& [r, f] : jobs) f(r);
}

}  // namespace

int32_t fail(int32_t status, const std::string& why) {
  Guard g(all().lock);
  all().error = why;
  return status;
}
std::string last_error() {
  Guard g(all().lock);
  return all().error;
}

int32_t load(std::string path, std::string bytes, ModelCallback done) {
  if (const std::string p = backend::support_problem(); !p.empty()) return fail(NotSupported, p);
  if (path.empty() && bytes.empty()) return fail(InvalidArgument, "no file name and no data");
  Command c;
  c.kind = Command::Load;
  c.path = std::move(path);
  c.bytes = std::move(bytes);
  {
    Guard g(all().lock);
    c.id = all().next++;
    Model& m = all().models[c.id];
    m.state.model = c.id;
    m.loaded = std::move(done);
  }
  const int32_t id = c.id;
  backend::send(std::move(c));
  return id;
}

int32_t release(int32_t model) {
  ModelState s;
  ModelCallback f;
  {
    Guard g(all().lock);
    const auto i = all().models.find(model);
    if (i == all().models.end()) {
      all().error = "there is no model " + number(model);
      return InvalidHandle;
    }
    s = i->second.state;
    f = std::move(i->second.loaded);
    all().models.erase(i);
    forget_all(all());  // another model may translate the same texts from now on
  }
  Command c;
  c.kind = Command::Free;
  c.id = model;
  backend::send(std::move(c));
  if (f) {
    s.status = Cancelled;
    s.error = "the model was freed while it was loading";
    f(s);
  }
  return Ok;
}

bool state(int32_t model, ModelState& s) {
  Guard g(all().lock);
  const auto i = all().models.find(model);
  if (i != all().models.end()) {
    s = i->second.state;
    return true;
  }
  s.model = model;
  s.status = InvalidHandle;
  s.error = all().error = "there is no model " + number(model);
  return false;
}

std::vector<ModelState> models() {
  Guard g(all().lock);
  std::vector<ModelState> out;
  for (const auto& [id, m] : all().models) out.push_back(m.state);
  return out;
}

int32_t translate(std::vector<std::string> texts, const std::string& from_code, const std::string& to_code, std::vector<std::string> names, bool use_cache, bool single, JobCallback done) {
  const std::string from = clean_code(from_code), to = clean_code(to_code);
  if (texts.empty()) return fail(InvalidArgument, "there are no texts");
  if (texts.size() > kMostTexts) return fail(InvalidArgument, "more than 10,000 texts in one batch");
  size_t bytes = 0;
  for (const std::string& t : texts) bytes += t.size();
  if (bytes > kMostBytes) return fail(InvalidArgument, "more than 1,000,000 bytes of text in one job");
  if (from != "auto" && !good_code(from)) return fail(InvalidArgument, "\"" + from_code.substr(0, 40) + "\" is not a language code such as \"es\", or \"auto\"");
  if (to == "auto" || !good_code(to)) return fail(InvalidArgument, "\"" + to_code.substr(0, 40) + "\" is not a language code such as \"es\"");
  if (names.size() > kMostNames) return fail(InvalidArgument, "more than 1,000 names");

  Command c;
  JobResult ready;
  int32_t id;
  {
    Guard g(all().lock);
    All& a = all();
    if (a.models.empty()) {
      a.error = "no model is loaded";
      return NoModel;
    }
    names.insert(names.end(), a.names.begin(), a.names.end());
    names.erase(std::remove(names.begin(), names.end(), std::string()), names.end());
    std::sort(names.begin(), names.end());
    names.erase(std::unique(names.begin(), names.end()), names.end());

    id = a.next++;
    Job j;
    j.keep = use_cache && a.cache_limit > 0;
    j.about = from + '\n' + to + '\n';
    for (const std::string& n : names) j.about += n + '\n';
    for (std::string& s : texts) {
      Text t;
      const auto i = j.keep ? a.cache_index.find(j.about + '\n' + s) : a.cache_index.end();
      if (i != a.cache_index.end()) {
        a.cache.splice(a.cache.begin(), a.cache, i->second);
        t = i->second->text;
        t.cached = true;
        t.ms = 0;
        t.original = std::move(s);
      } else {
        t.original = std::move(s);
        t.from = from;
        t.to = to;
        c.texts.push_back(t);
        j.asked.push_back(j.texts.size());
      }
      j.texts.push_back(std::move(t));
    }
    if (c.texts.empty()) {
      ready.job = id;
      ready.texts = std::move(j.texts);
    } else {
      j.done = std::move(done);
      a.jobs[id] = std::move(j);
    }
  }
  if (c.texts.empty()) {
    if (done) done(ready);
    return id;
  }
  c.kind = Command::Translate;
  c.id = id;
  c.names = std::move(names);
  c.single = single;
  backend::send(std::move(c));
  return id;
}

int32_t cancel(int32_t job) {
  {
    Guard g(all().lock);
    const auto i = all().jobs.find(job);
    if (i == all().jobs.end()) {
      all().error = "job " + number(job) + " doesn't run (any more)";
      return InvalidHandle;
    }
    if (i->second.cancelled) return Ok;
    i->second.cancelled = true;
  }
  backend::cancel(job);
  return Ok;
}

int32_t cancel_all() {
  std::vector<int32_t> ids;
  {
    Guard g(all().lock);
    for (auto& [id, j] : all().jobs)
      if (!j.cancelled) j.cancelled = true, ids.push_back(id);
  }
  for (int32_t id : ids) backend::cancel(id);
  return static_cast<int32_t>(ids.size());
}

bool active(int32_t job) {
  Guard g(all().lock);
  return all().jobs.count(job) != 0;
}

int32_t can(const std::string& from_code, const std::string& to_code) {
  const std::string from = clean_code(from_code), to = clean_code(to_code);
  if (from == to || reads(to, from) == 2) return RouteSame;
  Guard g(all().lock);
  const auto has = [&](const std::string& a, const std::string& b) {
    for (const auto& [id, m] : all().models)
      if (m.state.ready && m.state.facts.to == b && reads(m.state.facts.from, a)) return true;
    return false;
  };
  if (has(from, to)) return RouteDirect;
  return from != "en" && to != "en" && has(from, "en") && has("en", to) ? RouteEnglish : RouteNone;
}

int32_t set_names(std::vector<std::string> names) {
  if (names.size() > kMostNames) return fail(InvalidArgument, "more than 1,000 names");
  Guard g(all().lock);
  all().names = std::move(names);
  return Ok;
}

int32_t set_cache(double bytes) {
  if (!(bytes >= 0) || bytes > 1e9) return fail(InvalidArgument, "the cache's size must be 0 to 1,000,000,000 bytes");
  Guard g(all().lock);
  all().cache_limit = static_cast<size_t>(bytes);
  forget_oldest(all());
  return Ok;
}

void clear_cache() {
  Guard g(all().lock);
  forget_all(all());
}

Counts counts() {
  Guard g(all().lock);
  Counts c;
  c.models = static_cast<int32_t>(all().models.size());
  c.jobs = static_cast<int32_t>(all().jobs.size());
  c.cached = static_cast<int32_t>(all().cache.size());
  c.cache_bytes = static_cast<double>(all().cache_bytes);
  for (const auto& [id, m] : all().models) c.model_bytes += m.state.facts.bytes;
  return c;
}

void shutdown() {
  backend::close();
  end_everything(Cancelled, "translate_shutdown was called", true);
}

void on_event(Event& e) {
  if (e.kind == Event::Loaded) {
    ModelState s;
    ModelCallback f;
    {
      Guard g(all().lock);
      const auto i = all().models.find(e.id);
      if (i == all().models.end()) return;  // freed in the meantime
      i->second.state.status = e.status;
      i->second.state.ready = e.status == Ok;
      i->second.state.error = e.error;
      i->second.state.facts = std::move(e.facts);
      if (e.status != Ok) all().error = e.error;
      s = i->second.state;
      f = std::move(i->second.loaded);
      i->second.loaded = nullptr;
      forget_all(all());
    }
    if (f) f(s);
    return;
  }
  JobResult r;
  JobCallback f;
  {
    Guard g(all().lock);
    All& a = all();
    const auto i = a.jobs.find(e.id);
    if (i == a.jobs.end()) return;
    Job& j = i->second;
    for (size_t k = 0; k < j.asked.size() && k < e.texts.size(); ++k) {
      Text& t = e.texts[k];
      if (j.keep && t.status == Ok && t.route != RouteSame) {
        const std::string key = j.about + '\n' + t.original;
        if (!a.cache_index.count(key)) {
          Cached c{key, t};
          c.text.original.clear();
          a.cache_bytes += c.size();
          a.cache.push_front(std::move(c));
          a.cache_index[key] = a.cache.begin();
        }
      }
      j.texts[j.asked[k]] = std::move(t);
    }
    forget_oldest(a);
    r.job = e.id;
    r.status = e.status;
    r.error = e.error;
    r.ms = e.ms;
    r.texts = std::move(j.texts);
    if (e.status != Ok) a.error = e.error;
    f = std::move(j.done);
    a.jobs.erase(i);
  }
  if (f) f(r);
}

void on_broken(int32_t status, const std::string& why) {
  fail(status, why);
  end_everything(status, why, true);
}

}  // namespace tl::front
