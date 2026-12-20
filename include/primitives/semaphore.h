#pragma once
#include <condition_variable>
#include <mutex>
#include <stdexcept>

struct Semaphore {
    explicit Semaphore(int initial = 1) : permits(initial) {
        if (initial < 0) throw std::invalid_argument("negative semaphore count");
    }
    void acquire() {
        std::unique_lock<std::mutex> guard(mutex);
        changed.wait(guard, [&] { return permits > 0; });
        --permits;
    }
    void release() {
        {
            std::lock_guard<std::mutex> guard(mutex);
            ++permits;
        }
        changed.notify_one();
    }
    void lock() { acquire(); }
    void unlock() { release(); }
private:
    int permits;
    std::mutex mutex;
    std::condition_variable changed;
};
