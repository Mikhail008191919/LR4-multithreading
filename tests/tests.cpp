#include "banker.h"
#include "dates.h"
#include "sync.h"
#include <atomic>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <thread>

namespace {
int passed = 0;
void check(bool condition, const char* name) {
    if (!condition) throw std::runtime_error(name);
    ++passed;
}
template<class Action> void rejects(Action action, const char* name) {
    bool failed = false;
    try { action(); } catch (const std::exception&) { failed = true; }
    check(failed, name);
}
BankState standardBank() {
    return {{3,3,2}, {{7,5,3},{3,2,2},{9,0,2},{2,2,2},{4,3,3}},
            {{0,1,0},{2,0,0},{3,0,2},{2,1,1},{0,0,2}}};
}
bool same(const BankState& a, const BankState& b) {
    return a.available == b.available && a.maximum == b.maximum && a.allocation == b.allocation;
}
template<class Primitive> void testLock(Primitive& primitive) {
    int total = 0;
    {
        std::vector<std::jthread> workers;
        for (int id = 0; id < 4; ++id) {
            workers.emplace_back([&] {
                for (int i = 0; i < 1000; ++i) {
                    std::lock_guard guard(primitive);
                    ++total;
                }
            });
        }
    }
    check(total == 4000, "direct primitive mutual exclusion");
}
void testPrimitives() {
    Mutex mutex; testLock(mutex);
    Semaphore semaphore; testLock(semaphore);
    SpinLock spinlock; testLock(spinlock);
    SpinWait spinwait; testLock(spinwait);
    Monitor monitor; testLock(monitor);

    Semaphore two(2);
    two.acquire();
    two.acquire();
    two.release();
    two.release();
    check(true, "semaphore accepts two permits");
    rejects([] { Semaphore invalid(-1); }, "reject negative permits");
    rejects([] { Barrier invalid(0); }, "reject zero participants");

    int phases = 0;
    Barrier barrier(4, [&] { ++phases; });
    {
        std::vector<std::jthread> workers;
        for (int id = 0; id < 4; ++id) {
            workers.emplace_back([&] {
                for (int i = 0; i < 100; ++i) barrier.arrive_and_wait();
            });
        }
    }
    check(phases == 100, "barrier reusable phases");
}
void testSync() {
    for (int mode = 0; mode < 6; ++mode) {
        check(modeNumber(modeName(mode)) == mode, "mode name round trip");
        for (int threads : {1, 2, 4}) {
            std::uint64_t expected = 0;
            for (int id = 0; id < threads; ++id)
                for (int step = 0; step < 257; ++step) expected += 33 + (id * 17 + step) % 94;
            check(syncWorkload(mode, threads, 257) == expected, "synchronization exact checksum");
        }
    }
    rejects([] { syncWorkload(0, 0, 1); }, "reject zero threads");
    rejects([] { syncWorkload(0, 65, 1); }, "reject too many threads");
    rejects([] { syncWorkload(0, 1, 0); }, "reject zero iterations");
    rejects([] { modeNumber("unknown"); }, "reject unknown mode");
    testPrimitives();
    check(lab4_sync_workload(7, 2, 3) == -1, "C ABI catches errors");
}
void testDates() {
    check(Date{29,2,2024}.valid(), "leap day 2024");
    check(!Date{29,2,2023}.valid(), "invalid nonleap day");
    check(!Date{29,2,1900}.valid(), "century exception");
    check(Date{29,2,2000}.valid(), "400-year exception");
    check(!Date{31,4,2024}.valid(), "April has 30 days");
    check(!Date{32,12,2024}.valid(), "32 December");
    check(!Date{0,1,2024}.valid(), "zero day");
    check(!Date{1,13,2024}.valid(), "month 13");
    check(!Date{1,1,0}.valid(), "zero year");
    check(!Date{1,1,10000}.valid(), "year above limit");
    std::istringstream input("7\n29 2 2024\n29 2 2023\n31 4 2024\n1 1 2025\n32 12 2025\n29 2 1900\n29 2 2000\n");
    const auto data = readDates(input);
    check(data.size() == 7, "all records including invalid ones loaded");
    const std::vector<std::size_t> expected{1,2,4,5};
    check(findInvalidDates(data) == expected, "invalid positions in original order");
    for (int threads : {1,2,3,4,7,8,64})
        check(findInvalidDatesParallel(data, threads) == expected, "parallel preserves exact positions");
    check(findInvalidDates({}).empty(), "empty sequential input");
    check(findInvalidDatesParallel({}, 4).empty(), "empty parallel input");
    check(findInvalidDates({{1,1,2024},{2,2,2024}}).empty(), "all dates valid");
    check(findInvalidDates({{0,1,2024},{0,1,2024}}).size() == 2, "duplicates preserved");
    rejects([&] { findInvalidDatesParallel(data, 0); }, "reject zero threads");
    rejects([&] { findInvalidDatesParallel(data, 65); }, "reject too many threads");
    rejects([] { std::istringstream in("-1"); readDates(in); }, "reject negative count");
    rejects([] { std::istringstream in("1 1 1"); readDates(in); }, "reject incomplete record");
    rejects([] { std::istringstream in("0 extra"); readDates(in); }, "reject extra data");
    std::vector<Date> large;
    std::mt19937 random(11);
    for (int i = 0; i < 10001; ++i)
        large.push_back({static_cast<int>(random()%36), static_cast<int>(random()%14), 2024});
    for (int threads : {2,3,7,16})
        check(findInvalidDatesParallel(large, threads) == findInvalidDates(large), "large data equivalence");
}
void testBanker() {
    Banker bank(standardBank());
    check(bank.safety().safe, "standard state is safe");
    check(bank.safety().sequence == std::vector<int>({1,3,4,0,2}), "standard safety sequence");
    check(!checkSafety({{0},{{2},{2}},{{1},{1}}}).safe, "unsafe state detected");
    check(checkSafety({{0},{{1},{1}},{{1},{1}}}).safe, "zero needs release allocated resources");
    check(bank.request(1, {1,0,2}) == "GRANTED", "safe request granted");
    check(bank.snapshot().available == Resources({2,3,0}) && bank.safety().safe, "granted request updates resources safely");
    auto before = bank.snapshot();
    check(bank.request(0, {0,2,0}) == "DENIED_UNSAFE", "unsafe request refused");
    check(same(before, bank.snapshot()), "unsafe request rolled back");
    check(bank.request(4, {3,3,0}) == "DENIED_UNAVAILABLE", "unavailable request refused");
    check(bank.request(1, {2,0,0}) == "DENIED_EXCEEDS_NEED", "excess need refused");
    check(bank.request(-1, {0,0,0}) == "DENIED_INVALID_REQUEST", "invalid process refused");
    check(bank.request(0, {1}) == "DENIED_INVALID_REQUEST", "invalid request shape refused");
    check(bank.request(0, {-1,0,0}) == "DENIED_EXCEEDS_NEED", "negative request refused");
    check(same(before, bank.snapshot()), "all refused requests preserve state");
    check(bank.request(0, {0,0,0}) == "GRANTED", "zero request safe");
    rejects([] { Banker invalid({{-1},{{1}},{{0}}}); }, "reject negative available");
    rejects([] { Banker invalid({{1},{{0}},{{1}}}); }, "reject allocation above maximum");
    rejects([] { Banker invalid({{1},{{2}},{{0}}}); }, "reject claim above total resources");
    rejects([] { Banker invalid({{1},{{1,1}},{{0}}}); }, "reject matrix size mismatch");
    rejects([] { std::vector<ResourceRequest> req; std::istringstream in("1 1 1 1"); readBank(in, req); }, "reject incomplete banker input");
    Banker parallel({{8}, Matrix(8, Resources{1}), Matrix(8, Resources{0})});
    std::vector<std::string> answers(8);
    {
        std::vector<std::jthread> workers;
        for (int i = 0; i < 8; ++i) workers.emplace_back([&, i] { answers[i] = parallel.request(i, {1}); });
    }
    bool granted = true;
    for (const auto& answer : answers) granted = granted && answer == "GRANTED";
    check(granted, "concurrent independent requests granted");
    check(parallel.snapshot().available == Resources({0}) && parallel.safety().safe, "concurrent state safe and conserved");
}
}
int main() {
    try { testSync(); testDates(); testBanker(); std::cout << "Checks passed: " << passed << '\n'; return 0; }
    catch (const std::exception& error) { std::cerr << "TEST FAILED: " << error.what() << '\n'; return 1; }
}
