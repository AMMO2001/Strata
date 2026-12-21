#include <strata/about.hpp>
#include <iostream>

namespace strata {
    void about() {
        std::cout << R"(Strata 0.1.0 | C++17 column-oriented tables
Types: Int, Float, Str, Bool. Missing cells: strata::Nothing.
CSV imports all columns as Str. Convert numeric columns before aggregation.

    auto data = strata::read_csv("examples/students.csv");
    data.cast_column("Score", strata::ValueType::Float);
    data.info();
    data.show();
    std::cout << data.mean("Score") << '\n';

See README.md for the demo and export options.
)";
    }
}
