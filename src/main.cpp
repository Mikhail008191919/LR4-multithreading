#include "banker.h"
#include "dates.h"
#include "sync.h"
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
int number(const char* text) {
    std::size_t end = 0;
    const auto value = std::stoll(text, &end);
    if (text[end] != '\0' || value < 0 || value > 10000000) throw std::invalid_argument("invalid nonnegative integer");
    return static_cast<int>(value);
}
void usage() {
    std::cout << "Lab 4. Variant 8\n"
        "race MODE THREADS LENGTH\n"
        "sync THREADS ITERATIONS REPEATS\n"
        "dates FILE THREADS\n"
        "generate COUNT FILE\n"
        "banker FILE [--parallel]\n"
        "MODE: mutex semaphore barrier spinlock spinwait monitor\n";
}
}
int main(int argc, char* argv[]) {
    try {
        if (argc == 1 || (argc == 2 && std::string(argv[1]) == "--help")) { usage(); return 0; }
        const std::string command = argv[1];
        if (command == "race" && argc == 5) runRace(modeNumber(argv[2]), number(argv[3]), number(argv[4]));
        else if (command == "sync" && argc == 5) compareSync(number(argv[2]), number(argv[3]), number(argv[4]));
        else if (command == "dates" && argc == 4) {
            processDates(argv[2], number(argv[3]));
        } else if (command == "generate" && argc == 4) generateDates(number(argv[2]), argv[3]);
        else if (command == "banker" && (argc == 3 || argc == 4)) {
            if (argc == 4 && std::string(argv[3]) != "--parallel") throw std::invalid_argument("unknown banker option");
            processBank(argv[2], argc == 4);
        } else { usage(); return 1; }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "ERROR: " << error.what() << '\n'; return 1;
    }
}
