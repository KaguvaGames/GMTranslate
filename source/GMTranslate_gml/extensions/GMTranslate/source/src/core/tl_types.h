// What the game's side and the working side tell each other. The working side is a thread on native platforms and a Web Worker in a
// browser, so everything here can also be written into bytes and read back.
#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <type_traits>
#include <vector>

namespace tl {

enum Status : int32_t { Ok = 0, InvalidHandle = -1, InvalidArgument = -2, FileNotFound = -3, LoadFailed = -4, OutOfMemory = -5, NotSupported = -6, Cancelled = -7, Failed = -8, NoModel = -9 };
enum Route : int32_t { RouteNone = 0, RouteDirect = 1, RouteEnglish = 2, RouteSame = 3 };

struct Facts {
  std::string from, to, name, license, source;
  double bytes = 0, load_ms = 0;
  template <class A>
  void io(A& a) { a(from, to, name, license, source, bytes, load_ms); }
};

struct Text {  // one text of a job, first as a question and then as an answer
  std::string original, text, from, to, error;
  int32_t status = Ok, route = RouteNone;
  float from_p = 1;
  double ms = 0;
  bool cached = false;
  template <class A>
  void io(A& a) { a(original, text, from, to, error, status, route, from_p, ms, cached); }
};

struct Command {
  enum Kind : int32_t { Load = 1, Free, Translate };
  int32_t kind = 0, id = 0;  // id: the model or the job
  std::string path, bytes;   // a file to read, or the data itself
  std::vector<Text> texts;
  std::vector<std::string> names;
  bool single = false;  // goes before what is left of a batch
  template <class A>
  void io(A& a) { a(kind, id, path, bytes, texts, names, single); }
};

struct Event {
  enum Kind : int32_t { Loaded = 1, Done };
  int32_t kind = 0, id = 0, status = Ok;
  std::string error;
  Facts facts;
  std::vector<Text> texts;
  double ms = 0;
  template <class A>
  void io(A& a) { a(kind, id, status, error, facts, texts, ms); }
};

class Writer {
 public:
  std::string out;
  template <class... T>
  void operator()(T&... v) { (put(v), ...); }

 private:
  void put(std::string& s) { size(s.size()), out += s; }
  template <class T>
  void put(std::vector<T>& v) {
    size(v.size());
    for (T& x : v) put(x);
  }
  template <class T>
  void put(T& v) {
    if constexpr (std::is_arithmetic_v<T>) out.append(reinterpret_cast<const char*>(&v), sizeof v);
    else v.io(*this);
  }
  void size(size_t n) {
    uint32_t u = static_cast<uint32_t>(n);
    put(u);
  }
};

class Reader {
 public:
  Reader(const char* p, size_t n) : p_(p), end_(p + n) {}
  bool good = true;
  template <class... T>
  void operator()(T&... v) { (get(v), ...); }

 private:
  const char *p_, *end_;
  void get(std::string& s) {
    const size_t n = size();
    if (good) s.assign(p_, n), p_ += n;
  }
  template <class T>
  void get(std::vector<T>& v) {
    const size_t n = size();
    v.clear();
    for (size_t i = 0; good && i < n; ++i) v.emplace_back(), get(v.back());
  }
  template <class T>
  void get(T& v) {
    if constexpr (std::is_arithmetic_v<T>) {
      if (static_cast<size_t>(end_ - p_) < sizeof v) {
        good = false;
        return;
      }
      memcpy(&v, p_, sizeof v);
      p_ += sizeof v;
    } else {
      v.io(*this);
    }
  }
  size_t size() {
    uint32_t n = 0;
    get(n);
    if (n > static_cast<size_t>(end_ - p_)) good = false;
    return good ? n : 0;
  }
};

template <class T>
std::string pack(T& v) {
  Writer w;
  w(v);
  return std::move(w.out);
}
template <class T>
bool unpack(const char* p, size_t n, T& v) {
  Reader r(p, n);
  r(v);
  return r.good;
}

}  // namespace tl
