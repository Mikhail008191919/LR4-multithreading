#include "dates.h"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <thread>

bool Date::valid() const {
    if (year < 1 || year > 9999 || month < 1 || month > 12 || day < 1) return false;
    const bool leap = year % 400 == 0 || (year % 4 == 0 && year % 100 != 0);
    const int days[] = {31, 28 + leap, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return day <= days[month - 1];
}
std::string Date::str() const {
    std::ostringstream out;
    out << std::setfill('0') << std::setw(2) << day << '.'
        << std::setw(2) << month << '.' << std::setw(4) << year;
    return out.str();
}
std::vector<Date> readDates(std::istream& input) {
    long long count = -1;
    if (!(input >> count) || count < 0 || count > 5000000)
        throw std::invalid_argument("date count must be 0..5000000");
    std::vector<Date> dates(static_cast<std::size_t>(count));
    for (auto& date : dates)
        if (!(input >> date.day >> date.month >> date.year))
            throw std::invalid_argument("incomplete date record; use DAY MONTH YEAR");
    std::string extra;
    if (input >> extra) throw std::invalid_argument("extra data after dates");
    return dates;
}
std::vector<std::size_t> findInvalidDates(const std::vector<Date>& data) {
    std::vector<std::size_t> result;
    for (std::size_t i = 0; i < data.size(); ++i)
        if (!data[i].valid()) result.push_back(i);
    return result;
}
std::vector<std::size_t> findInvalidDatesParallel(const std::vector<Date>& data, int threads) {
    if (threads < 1 || threads > 64) throw std::invalid_argument("threads must be 1..64");
    if (data.empty()) return {};
    threads = std::min<std::size_t>(threads, data.size());
    std::vector<std::vector<std::size_t>> parts(threads);
    std::vector<std::jthread> workers;
    workers.reserve(threads);
    for (int id = 0; id < threads; ++id) {
        workers.emplace_back([&, id] {
            const auto begin = data.size() * id / threads;
            const auto end = data.size() * (id + 1) / threads;
            for (std::size_t i = begin; i < end; ++i)
                if (!data[i].valid()) parts[id].push_back(i);
        });
    }
    for (auto& worker : workers) worker.join();
    std::vector<std::size_t> result;
    for (const auto& part : parts) result.insert(result.end(), part.begin(), part.end());
    return result;
}
void processDates(const std::string& path, int threads) {
    if (threads < 1 || threads > 64) throw std::invalid_argument("threads must be 1..64");
    std::ifstream input(path);
    if (!input) throw std::runtime_error("cannot open dates file");
    const auto data = readDates(input);
    const auto began = std::chrono::steady_clock::now();
    const auto serial = findInvalidDates(data);
    const double serialMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - began).count();
    const auto parallelBegan = std::chrono::steady_clock::now();
    const auto parallel = findInvalidDatesParallel(data, threads);
    const double parallelMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - parallelBegan).count();
    if (serial != parallel) throw std::runtime_error("sequential and parallel results differ");
    std::cout << std::fixed << std::setprecision(6)
        << "Records: " << data.size() << "\nThreads requested: " << threads
        << "\nThreads used: " << std::min<std::size_t>(threads, data.size())
        << "\nSequential: " << serialMs << " ms\nParallel: " << parallelMs
        << " ms\nResults equal: YES\nInvalid dates: " << serial.size() << '\n';
    for (auto index : serial) std::cout << index + 1 << ": " << data[index].str() << '\n';
}
void generateDates(std::size_t count, const std::string& path) {
    if (count > 5000000) throw std::invalid_argument("at most 5000000 dates allowed");
    std::ofstream output(path);
    if (!output) throw std::runtime_error("cannot create dates file");
    std::mt19937 random(42);
    std::uniform_int_distribution<int> year(2000, 2030), month(1, 12), day(1, 35);
    output << count << '\n';
    for (std::size_t i = 0; i < count; ++i)
        output << day(random) << ' ' << month(random) << ' ' << year(random) << '\n';
    if (!output) throw std::runtime_error("cannot write dates file");
    std::cout << "Generated: " << count << " dates in " << path << '\n';
}
