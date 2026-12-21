// The game's side: knows every model and job, checks what the game asks for, keeps the cache, and passes answers on.
// The same on every platform; `backend` is a thread (src/native/tl_thread.cpp) or a Web Worker (src/web/tl_web.cpp)
#pragma once
#include <functional>

#include "tl_types.h"

namespace tl {

namespace backend {
void send(Command&& c);  // starts the working side with the first command
void cancel(int32_t job);
void close();  // stops everything and frees the models; the next send starts again. Answers that still come are ignored
std::string support_problem();
}  // namespace backend

struct ModelState {
  int32_t model = 0, status = Ok;
  bool ready = false;
  std::string error;
  Facts facts;
};
struct JobResult {
  int32_t job = 0, status = Ok;
  std::string error;
  std::vector<Text> texts;
  double ms = 0;
};
struct Counts {
  int32_t models = 0, jobs = 0, cached = 0;
  double cache_bytes = 0, model_bytes = 0;
};
using ModelCallback = std::function<void(const ModelState&)>;
using JobCallback = std::function<void(const JobResult&)>;

namespace front {
int32_t fail(int32_t status, const std::string& why);  // remembers the reason and gives the status back
std::string last_error();

int32_t load(std::string path, std::string bytes, ModelCallback done);
int32_t release(int32_t model);
bool state(int32_t model, ModelState& s);
std::vector<ModelState> models();

int32_t translate(std::vector<std::string> texts, const std::string& from, const std::string& to, std::vector<std::string> names, bool use_cache, bool single, JobCallback done);
int32_t cancel(int32_t job);
int32_t cancel_all();
bool active(int32_t job);
int32_t can(const std::string& from, const std::string& to);  // a Route

int32_t set_names(std::vector<std::string> names);
int32_t set_cache(double bytes);
void clear_cache();
Counts counts();
void shutdown();

void on_event(Event& e);                                  // from the backend, on any thread
void on_broken(int32_t status, const std::string& why);  // the backend died (a Web Worker can)
}  // namespace front

}  // namespace tl
