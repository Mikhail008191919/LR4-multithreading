#pragma once
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <semaphore>
#include <string>

class SyncGate {
public:
    explicit SyncGate(int mode);
    void lock();
    void unlock();
private:
    int mode_;
    std::mutex mutex_;
    std::binary_semaphore semaphore_{1};
    std::atomic_flag flag_ = ATOMIC_FLAG_INIT;
    std::atomic<bool> occupied_{false};
    std::condition_variable condition_;
    bool busy_ = false;
};
int modeNumber(const std::string& name);
const char* modeName(int mode);
std::uint64_t syncWorkload(int mode, int threads, int iterations);
void runRace(int mode, int threads, int length);
void compareSync(int threads, int iterations, int repeats);
extern "C" long long lab4_sync_workload(int mode, int threads, int iterations);
