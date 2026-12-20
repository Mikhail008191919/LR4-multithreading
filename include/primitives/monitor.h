#pragma once
#include <condition_variable>
#include <mutex>

struct Monitor {
    void lock() {
        std::unique_lock<std::mutex> guard(mutex);
        available.wait(guard, [&] { return !busy; });
        busy = true;
    }
    void unlock() {
        {
            std::lock_guard<std::mutex> guard(mutex);
            busy = false;
        }
        available.notify_one();
    }
private:
    std::mutex mutex;
    std::condition_variable available;
    bool busy = false;
};
