#pragma once
#include <condition_variable>
#include <functional>
#include <mutex>
#include <stdexcept>
#include <utility>
#include <cstdint>

struct Barrier {
    explicit Barrier(int threads, std::function<void()> onPhase = {})
        : participants(threads), completion(std::move(onPhase)) {
        if (threads < 1) throw std::invalid_argument("barrier needs participants");
    }
    void arrive_and_wait() {
        std::unique_lock<std::mutex> guard(mutex);
        const auto phase = generation;
        if (++arrived == participants) {
            if (completion) completion();
            arrived = 0;
            ++generation;
            changed.notify_all();
        } else {
            changed.wait(guard, [&] { return generation != phase; });
        }
    }
private:
    const int participants;
    int arrived = 0;
    std::uint64_t generation = 0;
    std::function<void()> completion;
    std::mutex mutex;
    std::condition_variable changed;
};
