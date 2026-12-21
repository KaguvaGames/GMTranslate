// GMTranslate: the working side on a thread of its own
#include "core/tl_front.h"
#include "core/tl_host.h"
#include "native/tl_files.h"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <new>
#include <set>
#include <thread>
#if !defined(_WIN32)
#include <pthread.h>
#ifdef __APPLE__
#include <pthread/qos.h>
#endif
#endif

namespace tl::backend
{
    namespace
    {
        double now() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

        struct Worker
        {
            std::mutex lock;
            std::condition_variable news;
            std::vector<Command> work;
            std::set<std::int32_t> cancelled;
            std::atomic<std::int32_t> cancels{0};
            std::atomic<bool> closing{false};
            std::thread thread;

            bool stop(std::int32_t job)
            {
                if (closing) return true;
                if (cancels == 0) return false; // the usual case, asked thousands of times
                std::lock_guard<std::mutex> g(lock);
                return cancelled.count(job) != 0;
            }
            void emit(Event& e)
            {
                if (e.kind == Event::Done && cancels != 0)
                {
                    std::lock_guard<std::mutex> g(lock);
                    cancelled.erase(e.id);
                    cancels = static_cast<std::int32_t>(cancelled.size());
                }
                if (!closing) front::on_event(e);
            }
            void run()
            {
#ifdef __APPLE__
                // on the fast cores: the slow ones would take several times longer
                pthread_set_qos_class_self_np(QOS_CLASS_USER_INITIATED, 0);
#endif
                const HostCalls calls{[this](Event& e) { emit(e); }, [this](std::int32_t job) { return stop(job); }, files::read, now};
                std::unique_ptr<Host> host = std::make_unique<Host>(calls);
                for (;;)
                {
                    std::vector<Command> fresh;
                    {
                        std::unique_lock<std::mutex> g(lock);
                        news.wait(g, [&] { return closing || !work.empty() || host->busy(); });
                        if (closing) return;
                        fresh.swap(work);
                    }
                    try
                    {
                        for (Command& c : fresh) host->add(std::move(c));
                        host->step();
                    }
                    catch (const std::bad_alloc&)
                    {
                        host = std::make_unique<Host>(calls); // frees all models
                        front::on_broken(OutOfMemory, "there is not enough memory; all models were freed");
                    }
                }
            }
        };

        // `start` guards the pointer, not the work. Never destroyed: the game may end in the middle of something
        struct Place
        {
            std::mutex start;
            Worker* worker = nullptr;
        };
        Place& place()
        {
            static Place* p = new Place;
            return *p;
        }
    }

    void send(Command&& c)
    {
        std::lock_guard<std::mutex> g(place().start);
        Worker*& w = place().worker;
        if (!w)
        {
            if (c.kind == Command::Free) return; // nothing is loaded any more
            w = new Worker;
            w->thread = std::thread([](Worker* me) { me->run(); }, w);
        }
        {
            std::lock_guard<std::mutex> h(w->lock);
            w->work.push_back(std::move(c));
        }
        w->news.notify_one();
    }

    void cancel(std::int32_t job)
    {
        std::lock_guard<std::mutex> g(place().start);
        Worker* w = place().worker;
        if (!w) return;
        std::lock_guard<std::mutex> h(w->lock);
        w->cancelled.insert(job);
        w->cancels = static_cast<std::int32_t>(w->cancelled.size());
    }

    void close()
    {
        std::lock_guard<std::mutex> g(place().start);
        Worker* w = place().worker;
        if (!w) return;
        {
            std::lock_guard<std::mutex> h(w->lock);
            w->closing = true;
        }
        w->news.notify_one();
        w->thread.join(); // it looks at `closing` for every word that it writes
        delete w;
        place().worker = nullptr;
    }

    std::string support_problem() { return ""; }
}
