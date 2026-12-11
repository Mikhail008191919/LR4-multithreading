#pragma once
#include <cstdint>
#include <iosfwd>
#include <mutex>
#include <string>
#include <vector>
using Resources = std::vector<std::int64_t>;
using Matrix = std::vector<Resources>;
struct BankState {
    Resources available;
    Matrix maximum;
    Matrix allocation;
};
struct SafetyResult {
    bool safe;
    std::vector<int> sequence;
};
struct ResourceRequest {
    int process;
    Resources values;
};
class Banker {
public:
    explicit Banker(BankState state);
    BankState snapshot() const;
    SafetyResult safety() const;
    std::string request(int process, const Resources& values);
private:
    BankState state_;
    mutable std::mutex mutex_;
};
SafetyResult checkSafety(const BankState& state);
BankState readBank(std::istream& input, std::vector<ResourceRequest>& requests);
void processBank(const std::string& path, bool parallel);
