#include "banker.h"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <thread>

namespace {
void validate(const BankState& state) {
    const auto n = state.maximum.size(), m = state.available.size();
    if (n < 1 || n > 100 || m < 1 || m > 100 || state.allocation.size() != n)
        throw std::invalid_argument("bank size must be 1..100 processes and resource types");
    Resources total = state.available;
    for (auto value : total) if (value < 0 || value > 1000000000) throw std::invalid_argument("invalid available resources");
    for (std::size_t i = 0; i < n; ++i) {
        if (state.maximum[i].size() != m || state.allocation[i].size() != m) throw std::invalid_argument("invalid matrix dimensions");
        for (std::size_t j = 0; j < m; ++j) {
            if (state.maximum[i][j] < 0 || state.maximum[i][j] > 1000000000 ||
                state.allocation[i][j] < 0 || state.allocation[i][j] > state.maximum[i][j])
                throw std::invalid_argument("allocation must satisfy 0 <= allocation <= maximum <= 1000000000");
            total[j] += state.allocation[i][j];
        }
    }
    for (const auto& row : state.maximum)
        for (std::size_t j = 0; j < m; ++j)
            if (row[j] > total[j]) throw std::invalid_argument("maximum claim exceeds total resources");
}
void printVector(const Resources& values) {
    for (auto value : values) std::cout << value << ' ';
}
void printSafety(const SafetyResult& result) {
    std::cout << (result.safe ? "SAFE" : "UNSAFE") << "\nSequence:";
    for (int process : result.sequence) std::cout << " P" << process;
    std::cout << '\n';
}
}
SafetyResult checkSafety(const BankState& state) {
    validate(state);
    Resources work = state.available;
    const std::size_t n = state.maximum.size(), m = work.size();
    std::vector<bool> finished(n, false);
    SafetyResult result{false, {}};
    for (;;) {
        bool progress = false;
        for (std::size_t i = 0; i < n; ++i) {
            if (finished[i]) continue;
            bool enough = true;
            for (std::size_t j = 0; j < m; ++j)
                if (state.maximum[i][j] - state.allocation[i][j] > work[j]) enough = false;
            if (!enough) continue;
            for (std::size_t j = 0; j < m; ++j) work[j] += state.allocation[i][j];
            finished[i] = true; result.sequence.push_back(static_cast<int>(i)); progress = true;
        }
        if (!progress) break;
    }
    result.safe = result.sequence.size() == n;
    return result;
}
Banker::Banker(BankState state) : state_(std::move(state)) { validate(state_); }
BankState Banker::snapshot() const { std::lock_guard<std::mutex> lock(mutex_); return state_; }
SafetyResult Banker::safety() const { std::lock_guard<std::mutex> lock(mutex_); return checkSafety(state_); }
std::string Banker::request(int process, const Resources& values) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (process < 0 || static_cast<std::size_t>(process) >= state_.maximum.size() || values.size() != state_.available.size())
        return "DENIED_INVALID_REQUEST";
    for (std::size_t j = 0; j < values.size(); ++j)
        if (values[j] < 0 || values[j] > state_.maximum[process][j] - state_.allocation[process][j])
            return "DENIED_EXCEEDS_NEED";
    for (std::size_t j = 0; j < values.size(); ++j)
        if (values[j] > state_.available[j]) return "DENIED_UNAVAILABLE";
    auto trial = state_;
    for (std::size_t j = 0; j < values.size(); ++j) {
        trial.available[j] -= values[j]; trial.allocation[process][j] += values[j];
    }
    if (!checkSafety(trial).safe) return "DENIED_UNSAFE";
    state_ = std::move(trial);
    return "GRANTED";
}
BankState readBank(std::istream& input, std::vector<ResourceRequest>& requests) {
    int n = 0, m = 0;
    if (!(input >> n >> m) || n < 1 || n > 100 || m < 1 || m > 100) throw std::invalid_argument("invalid bank dimensions");
    BankState state{Resources(m), Matrix(n, Resources(m)), Matrix(n, Resources(m))};
    for (auto& value : state.available) if (!(input >> value)) throw std::invalid_argument("missing available resource");
    for (auto& row : state.maximum) for (auto& value : row) if (!(input >> value)) throw std::invalid_argument("missing maximum");
    for (auto& row : state.allocation) for (auto& value : row) if (!(input >> value)) throw std::invalid_argument("missing allocation");
    validate(state);
    int count = 0;
    if (!(input >> count) || count < 0 || count > 64) throw std::invalid_argument("request count must be 0..64");
    requests.clear();
    for (int i = 0; i < count; ++i) {
        ResourceRequest request{0, Resources(m)};
        if (!(input >> request.process)) throw std::invalid_argument("missing request process");
        for (auto& value : request.values) if (!(input >> value)) throw std::invalid_argument("missing requested resource");
        requests.push_back(std::move(request));
    }
    std::string extra;
    if (input >> extra) throw std::invalid_argument("extra data after requests");
    return state;
}
void processBank(const std::string& path, bool parallel) {
    std::ifstream input(path);
    if (!input) throw std::runtime_error("cannot open banker file");
    std::vector<ResourceRequest> requests;
    Banker bank(readBank(input, requests));
    const auto initial = bank.snapshot();
    std::cout << "Available: "; printVector(initial.available);
    std::cout << "\nNeed:\n";
    for (std::size_t i = 0; i < initial.maximum.size(); ++i) {
        std::cout << 'P' << i << ": ";
        for (std::size_t j = 0; j < initial.available.size(); ++j) std::cout << initial.maximum[i][j] - initial.allocation[i][j] << ' ';
        std::cout << '\n';
    }
    printSafety(bank.safety());
    std::vector<std::string> responses(requests.size());
    if (parallel) {
        std::vector<std::jthread> workers;
        for (std::size_t i = 0; i < requests.size(); ++i)
            workers.emplace_back([&, i] { responses[i] = bank.request(requests[i].process, requests[i].values); });
        for (auto& worker : workers) worker.join();
    } else {
        for (std::size_t i = 0; i < requests.size(); ++i) responses[i] = bank.request(requests[i].process, requests[i].values);
    }
    std::cout << "Requests mode: " << (parallel ? "parallel" : "sequential") << '\n';
    for (std::size_t i = 0; i < requests.size(); ++i) {
        std::cout << "P" << requests[i].process << " request "; printVector(requests[i].values);
        std::cout << "-> " << responses[i] << '\n';
    }
    std::cout << "Final available: "; printVector(bank.snapshot().available); std::cout << '\n';
    printSafety(bank.safety());
}
