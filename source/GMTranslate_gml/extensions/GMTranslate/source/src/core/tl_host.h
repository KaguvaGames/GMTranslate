// The working side: holds the models and translates, one text at a time. Knows nothing of threads.
#pragma once
#include <deque>
#include <functional>
#include <memory>

#include "tl_model.h"
#include "tl_types.h"

namespace tl {

struct HostCalls {
  std::function<void(Event&)> emit;
  std::function<bool(int32_t job)> stop;                          // is the job cancelled?
  std::function<bool(const std::string& path, std::string&)> read;  // a whole file
  std::function<double()> clock;                                  // milliseconds
};

class Host {
 public:
  explicit Host(HostCalls calls);
  ~Host();
  void add(Command&& c);
  bool busy() const { return !work_.empty(); }
  void step();  // loads or frees one model, or translates one text

 private:
  struct Loaded {
    int32_t id = 0;
    std::string from, to;
    Model model;
  };
  struct Job {
    Command c;
    size_t next = 0;
    double ms = 0;
  };
  void load(Command& c);
  void translate(Command& c, Text& t);
  Loaded* find(const std::string& from, const std::string& to);
  bool run(Loaded& m, const std::string& text, const std::vector<std::string>& names, int32_t job, std::string& out);

  HostCalls calls_;
  std::deque<Job> work_;
  std::vector<std::unique_ptr<Loaded>> models_;  // the newest last
  std::vector<Token> tokens_;
  std::vector<uint32_t> pieces_, from_;
};

}  // namespace tl
