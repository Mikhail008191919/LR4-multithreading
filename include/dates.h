#pragma once
#include <cstddef>
#include <iosfwd>
#include <string>
#include <vector>
struct Date {
    int day, month, year;
    bool valid() const;
    std::string str() const;
};
std::vector<Date> readDates(std::istream& input);
std::vector<std::size_t> findInvalidDates(const std::vector<Date>& data);
std::vector<std::size_t> findInvalidDatesParallel(const std::vector<Date>& data, int threads);
void processDates(const std::string& path, int threads);
void generateDates(std::size_t count, const std::string& path);
