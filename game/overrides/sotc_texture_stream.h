#pragma once

#include "runtime/native_renderer.h"
#include "../../PS2Recomp/ps2xRuntime/src/lib/texture_packs.h"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <mutex>
#include <optional>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <unordered_set>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef NOGDI
#define NOGDI
#endif
#ifndef NOUSER
#define NOUSER
#endif
#include <windows.h>
#undef near
#undef far
#else
#include <sys/resource.h>
#include <unistd.h>
#endif

namespace sotc_texture_stream
{
    using native_renderer::TextureImage;
    using Job = std::function<std::optional<TextureImage>(uint64_t)>;
    constexpr uint64_t MB = 1024 * 1024;

    struct Limits
    {
        uint64_t budgetBytes;
        uint32_t maxDimension;
        uint64_t uploadBytes;
    };

    inline Limits initialLimits(int memoryMb = 0, uint32_t dimension = 0)
    {
        uint64_t memory = 0;
#ifdef _WIN32
        MEMORYSTATUSEX status{};
        status.dwLength = sizeof(status);
        if (GlobalMemoryStatusEx(&status))
            memory = status.ullTotalPhys;
#elif defined(_SC_PHYS_PAGES)
        const auto pages = sysconf(_SC_PHYS_PAGES), size = sysconf(_SC_PAGESIZE);
        if (pages > 0 && size > 0)
            memory = uint64_t(pages) * size;
#endif
        const auto setting = [](const char *name, uint64_t fallback, uint64_t unit) {
            if (const char *value = std::getenv(name))
            {
                uint64_t n;
                const auto end = value + std::string_view(value).size();
                const auto parsed = std::from_chars(value, end, n);
                if (parsed.ec == std::errc{} && parsed.ptr == end && n <= UINT64_MAX / unit)
                    return n * unit;
            }
            return fallback;
        };
        return {setting("SOTC_TEXTURE_BUDGET_MB", memoryMb ? uint64_t(memoryMb) * MB : std::clamp(memory / 16, 512 * MB, 4096 * MB), MB),
                uint32_t(std::min<uint64_t>(UINT32_MAX, setting("SOTC_TEXTURE_MAX_SIZE", dimension, 1))),
                setting("SOTC_TEXTURE_UPLOAD_MB", 8 * MB, MB)};
    }

    class Stream
    {
        using Clock = std::chrono::steady_clock;
        struct Request
        {
            uint64_t generation, id;
            Clock::time_point start;
            Job job;
            uint64_t room = 0; // what a retry waited for
            bool again = false; // a smaller version was delivered
        };
        struct Ready
        {
            uint64_t generation, id;
            Clock::time_point start;
            TextureImage image;
            bool again;
        };

        // Reduced or refused for lack of room: tried again when there is twice as much.
        struct Waiting
        {
            Job job;
            uint64_t room;
            bool again;
        };

        std::mutex mutex;
        std::condition_variable wake;
        std::thread worker;
        std::deque<Request> pending;
        std::deque<Ready> ready;
        std::unordered_set<uint64_t> ids;
        std::unordered_map<uint64_t, Waiting> waiting;
        std::deque<std::function<void()>> commands;
        std::function<bool()> idle;
        uint64_t generation = 0, idleVersion = 0, runningGeneration = 0;
        bool running = false;
        texture_packs::Status stats;
        using Ms = std::chrono::duration<double, std::milli>;
        double jobMs = 0, waitMs = 0;
        Limits current = initialLimits();
        native_renderer::TextureUse use{};
        uint64_t readyBytes = 0, uploaded = 0;
        bool stopping = false, active = false;
        const bool logging = [] {
            const char *value = std::getenv("SOTC_TEXTURE_STREAM_LOG");
            return value && std::string_view(value) == "1";
        }();
        unsigned frames = 0, requested = 0, delivered = 0, missed = 0, failed = 0, dropped = 0, reduced = 0;
        bool changed = false, noMatch = false, crowded = false;
        double worst = 0, longest = 0;

        uint64_t freeBytes() const
        {
            if (!current.budgetBytes || !use.sample)
                return UINT64_MAX;
            uint64_t room = current.budgetBytes;
            for (auto bytes : {use.recent, uploaded, readyBytes})
                room -= std::min(room, bytes);
            return room;
        }

        void applyBudget() const
        {
            // Without a limit the renderer still counts, for the log.
            native_renderer::setTextureBudget(current.budgetBytes ? current.budgetBytes : UINT64_MAX);
        }

        // One texture for each reading, so the next one sees the room it took.
        void retryWaiting()
        {
            bool sent = false;
            const uint64_t room = freeBytes();
            for (auto it = waiting.begin(); it != waiting.end();)
            {
                const bool known = native_renderer::hasTexture(it->first);
                if (known && (sent || room < it->second.room || !ids.insert(it->first).second))
                {
                    ++it;
                    continue;
                }
                if (known)
                {
                    pending.push_back({generation, it->first, Clock::now(), std::move(it->second.job), it->second.room, it->second.again});
                    wake.notify_all();
                    sent = true;
                }
                it = waiting.erase(it);
            }
        }

        void run()
        {
#ifdef _WIN32
            SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
#elif defined(__linux__)
            setpriority(PRIO_PROCESS, 0, 5); // this thread only
#endif
            for (;;)
            {
                std::unique_lock lock(mutex);
                wake.wait(lock, [&] {
                    return stopping || !commands.empty() || (pending.empty() ? bool(idle) : readyBytes <= 64 * MB);
                });
                if (stopping)
                    return;
                runningGeneration = generation;
                if (!commands.empty())
                {
                    auto command = std::move(commands.front());
                    commands.pop_front();
                    lock.unlock();
                    try { command(); } catch (...) {}
                    continue;
                }
                if (pending.empty())
                {
                    auto step = std::move(idle);
                    const auto version = idleVersion;
                    lock.unlock();
                    bool more = false;
                    try { more = step(); } catch (...) {}
                    lock.lock();
                    if (version == idleVersion)
                        idle = more ? std::move(step) : std::function<bool()>{};
                    continue;
                }
                running = true;
                auto next = std::move(pending.front());
                pending.pop_front();
                const uint64_t room = freeBytes();
                noMatch = crowded = false;
                lock.unlock();
                const auto start = Clock::now();
                std::optional<TextureImage> image;
                try
                {
                    image = next.job(room);
                }
                catch (...)
                {
                    // A broken pack must leave the original in place.
                }
                lock.lock();
                running = false;
                wake.notify_all();
                if (next.generation != generation)
                    continue;
                jobMs += Ms(Clock::now() - start).count();
                changed = true;
                if (crowded)
                {
                    // Each try doubles it, so a full budget cannot reload a file for ever.
                    const uint64_t tried = std::max({MB / 2, room, next.room});
                    waiting[next.id] = {std::move(next.job), tried > UINT64_MAX / 2 ? UINT64_MAX : tried * 2, next.again};
                }
                next.job = {};
                if (image)
                {
                    ready.push_back({next.generation, next.id, next.start, std::move(*image), next.again});
                    readyBytes += ready.back().image.bytes.size();
                }
                else
                {
                    ids.erase(next.id);
                    if (noMatch)
                        ++missed;
                    else if (!crowded) // those are in `waiting`
                        ++failed;
                }
            }
        }

        void drain(std::unique_lock<std::mutex> &lock, void (*onUpload)(uint64_t), bool background)
        {
            uint64_t sent = 0;
            const auto batch = generation;
            while (!stopping && generation == batch)
            {
                // Drain while waiting: the worker pauses above the ready limit.
                if (ready.empty())
                {
                    if (background || (pending.empty() && !running))
                        break;
                    wake.wait(lock);
                    continue;
                }
                const uint64_t bytes = ready.front().image.bytes.size();
                if (background && sent && (sent >= current.uploadBytes || bytes > current.uploadBytes - sent))
                    break;
                auto item = std::move(ready.front());
                ready.pop_front();
                lock.unlock();
                const bool known = native_renderer::hasTexture(item.id);
                const auto start = Clock::now();
                const bool ok = known && native_renderer::uploadTextureImage(item.id, std::move(item.image));
                const auto end = Clock::now();
                if (ok && onUpload)
                    onUpload(item.id);
                lock.lock();
                if (item.generation != generation)
                    return;
                ids.erase(item.id);
                readyBytes -= bytes;
                wake.notify_all();
                changed = true;
                if (!known)
                    ++dropped;
                else if (!ok)
                    ++failed;
                else
                {
                    uploaded += bytes;
                    sent += bytes;
                    if (!item.again)
                    {
                        ++delivered;
                        waitMs += Ms(end - item.start).count();
                    }
                    if (const auto it = waiting.find(item.id); it != waiting.end())
                        it->second.again = true;
                    worst = std::max(worst, Ms(end - start).count());
                    longest = std::max(longest, Ms(end - item.start).count());
                }
            }
        }

    public:
        ~Stream() { stop(); }

        void reset()
        {
            std::lock_guard lock(mutex);
            ++generation;
            ++idleVersion;
            idle = {};
            commands.clear();
            pending.clear();
            waiting.clear();
            ready.clear();
            ids.clear();
            readyBytes = uploaded = 0;
            use = {0, 0, use.sample}; // still counted: the memory limit holds until the next reading
            stats = {};
            frames = requested = delivered = missed = failed = dropped = reduced = 0;
            worst = longest = jobMs = waitMs = 0;
            active = changed = false;
            wake.notify_all();
        }

        void stop()
        {
            {
                std::lock_guard lock(mutex);
                stopping = true;
            }
            reset();
            if (worker.joinable())
                worker.join();
        }

        // Run cache changes before the next load, and at most one preload between requests.
        void configure(std::function<void()> command, std::function<bool()> step)
        {
            std::lock_guard lock(mutex);
            stopping = false;
            ++idleVersion;
            idle = std::move(step);
            commands.push_back(std::move(command));
            if (!worker.joinable())
                worker = std::thread([this] { run(); });
            wake.notify_all();
        }

        template<class Update>
        void progress(Update update)
        {
            std::lock_guard lock(mutex);
            if (runningGeneration == generation)
            {
                update(stats);
                changed = true;
            }
        }

        texture_packs::Status status()
        {
            std::lock_guard lock(mutex);
            auto result = stats;
            result.active = active;
            result.seen = requested;
            result.replaced = delivered;
            result.unmatched = missed;
            result.failed = failed;
            result.waiting = waiting.size();
            result.memoryBytes = use.resident;
            result.memoryLimit = current.budgetBytes;
            result.maxSize = current.maxDimension;
            result.longestWaitMs = float(longest);
            return result;
        }

        Limits limits()
        {
            std::lock_guard lock(mutex);
            return current;
        }

        void setLimits(Limits limits)
        {
            std::lock_guard lock(mutex);
            current = limits;
            if (active)
                applyBudget();
        }

        // Called by the job: no file for the texture, levels left out, and whether that was for lack of room.
        void recordResult(bool unmatched, uint32_t levels, bool lacksRoom = false)
        {
            std::lock_guard lock(mutex);
            if (runningGeneration != generation)
                return;
            noMatch = unmatched;
            crowded = lacksRoom;
            reduced += levels;
            if (levels && lacksRoom)
                ++stats.reduced;
        }

        void request(uint64_t id, Job job)
        {
            std::lock_guard lock(mutex);
            if (stopping || !ids.insert(id).second)
                return;
            waiting.erase(id);
            if (!worker.joinable())
                worker = std::thread([this] { run(); });
            pending.push_back({generation, id, Clock::now(), std::move(job)});
            ++requested;
            changed = true;
            wake.notify_all();
        }

        // A request made during a frame must finish before its first draw.
        void waitForUploads(void (*onUpload)(uint64_t))
        {
            std::unique_lock lock(mutex);
            drain(lock, onUpload, false);
        }

        // Only called with a pack. Tests link their own renderer functions.
        void deliver(void (*onUpload)(uint64_t) = nullptr, bool background = true)
        {
            std::unique_lock lock(mutex);
            if (!active)
            {
                active = true;
                applyBudget();
            }
            const auto sample = native_renderer::textureUse();
            if (sample.sample != use.sample)
            {
                changed |= sample.recent != use.recent || sample.resident != use.resident;
                uploaded = 0;
                use = sample;
                retryWaiting();
            }
            drain(lock, onUpload, background);
            if (logging && ++frames % 300 == 0 && changed)
            {
                std::fprintf(stderr, "[sotc:stream] requested=%u delivered=%u no_match=%u failed=%u dropped=%u reduced=%u "
                             "queue=%zu waiting=%zu ready=%llu resident/recent/budget=%.1f/%.1f/%.1f MB worst=%.2f ms wait=%.2f ms "
                             "cache_hits=%llu cache_misses=%llu jobs=%.2f ms mean_wait=%.2f ms\n",
                             requested, delivered, missed, failed, dropped, reduced, pending.size(), waiting.size(),
                             static_cast<unsigned long long>(readyBytes), double(use.resident) / MB, double(use.recent) / MB,
                             double(current.budgetBytes) / MB, worst, longest,
                             static_cast<unsigned long long>(stats.cacheHits), static_cast<unsigned long long>(stats.cacheMisses),
                             jobMs, delivered ? waitMs / delivered : 0.0);
                changed = false;
            }
        }
    };

    inline Stream &stream()
    {
        static Stream instance;
        return instance;
    }
}
