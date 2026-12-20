#pragma once
#include <atomic>
#include <chrono>
#include <thread>

struct SpinWait {
    void lock() {
        unsigned int attempts = 0;
        while (occupied.exchange(true, std::memory_order_acquire)) {
            if (++attempts < 32) std::this_thread::yield();
            else std::this_thread::sleep_for(std::chrono::microseconds(1));
        }
    }
    void unlock() {
        occupied.store(false, std::memory_order_release);
    }
private:
    std::atomic<bool> occupied{false};
};
