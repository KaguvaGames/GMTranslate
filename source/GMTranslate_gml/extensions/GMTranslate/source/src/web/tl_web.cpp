// GMTranslate in a browser. One WebAssembly module, started twice by tools/web/bridge.js: in the page it checks the calls and keeps the
// cache, like everywhere else, and in a Web Worker it does the work. The two send each other bytes.
#include "core/tl_front.h"
#include "core/tl_host.h"

#include <cstdlib>

#define IMPORT(name) extern "C" __attribute__((import_module("env"), import_name(#name)))
#define EXPORT extern "C" __attribute__((used, visibility("default")))

// ---- the page's side ------------------------------------------------------------------------------------------------------

IMPORT(gtl_page_send) void gtl_page_send(std::int32_t job, const char* command, std::int32_t size, const char* path, const char* file, std::int32_t file_size);
IMPORT(gtl_page_cancel) void gtl_page_cancel(std::int32_t job);
IMPORT(gtl_page_close) void gtl_page_close();
IMPORT(gtl_page_can) std::int32_t gtl_page_can(); // workers

namespace tl::backend
{
    void send(Command&& c)
    {
        std::string file; // apart from the rest, so that it isn't copied once more
        file.swap(c.bytes);
        const std::string b = pack(c);
        gtl_page_send(c.kind == Command::Translate ? c.id : 0, b.data(), static_cast<std::int32_t>(b.size()), c.path.c_str(), file.data(), static_cast<std::int32_t>(file.size()));
    }
    void cancel(std::int32_t job) { gtl_page_cancel(job); }
    void close() { gtl_page_close(); }
    std::string support_problem() { return gtl_page_can() ? "" : "this browser is too old: GMTranslate needs Web Workers and WebAssembly with SIMD (browsers since 2023)"; }
}

EXPORT void gtl_page_event(const char* bytes, std::int32_t size)
{
    tl::Event e;
    if (tl::unpack(bytes, static_cast<std::size_t>(size), e)) tl::front::on_event(e);
}
EXPORT void gtl_page_broken(std::int32_t status, const char* why) { tl::front::on_broken(status, why); }

// ---- the worker's side ----------------------------------------------------------------------------------------------------

IMPORT(gtl_worker_emit) void gtl_worker_emit(const char* bytes, std::int32_t size);
IMPORT(gtl_worker_stop) std::int32_t gtl_worker_stop(std::int32_t job);
IMPORT(gtl_worker_now) double gtl_worker_now();

namespace
{
    std::string g_file;

    tl::Host& host()
    {
        static tl::Host* h = new tl::Host({[](tl::Event& e) {
                                               const std::string b = tl::pack(e);
                                               gtl_worker_emit(b.data(), static_cast<std::int32_t>(b.size()));
                                           },
            [](std::int32_t job) { return gtl_worker_stop(job) != 0; }, [](const std::string&, std::string&) { return false; }, [] { return gtl_worker_now(); }});
        return *h;
    }
}

EXPORT char* gtl_worker_file(std::int32_t size) // where the bytes of a model go, before gtl_worker_add
{
    g_file.resize(static_cast<std::size_t>(size));
    return &g_file[0];
}
EXPORT void gtl_worker_add(const char* command, std::int32_t size, std::int32_t with_file)
{
    tl::Command c;
    if (!tl::unpack(command, static_cast<std::size_t>(size), c)) return;
    if (with_file)
    {
        c.path.clear();
        c.bytes.swap(g_file);
    }
    std::string().swap(g_file);
    host().add(std::move(c));
}
EXPORT std::int32_t gtl_worker_step() // 1: there is more to do
{
    host().step();
    return host().busy();
}
