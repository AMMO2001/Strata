#include "strata/types.hpp"
#include <strata/strata.hpp>
using namespace strata;
using namespace std;

#include <cassert>
#include <utility>


#include <strata/strata.hpp>
#include <iostream>
#include <iomanip>
#include <cassert>

int main() {
    strata::Table table("Test");

    strata::StorageInt data(11, strata::Nothing);

    data[0] = 42;
    data[10] = 0;

    table.add_column("Numbers", data);

    // Configure the output stream
    std::cout << std::hex
              << std::setfill('*')
              << std::setw(7);

    const auto flags = std::cout.flags();
    const auto fill = std::cout.fill();
    const auto width = std::cout.width();

    table.info();

    // Verify that formatting has not changed
    assert(std::cout.flags() == flags);
    assert(std::cout.fill() == fill);
    assert(std::cout.width() == width);

    return 0;
}
