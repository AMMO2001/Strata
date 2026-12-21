#include <strata/strata.hpp>

#include <exception>
#include <iostream>
#include <vector>

int main(int argc, char** argv) {
    try {
        auto data = strata::read_csv(argc > 1 ? argv[1] : "examples/students.csv");
        data.info();
        data.cast_column("Age", strata::ValueType::Int);
        data.cast_column("Score", strata::ValueType::Float);
        data.cast_column("Active", strata::ValueType::Bool);
        data.rename_table("Students");
        data.show();
        data.info();

        const auto mean = data.mean("Score");
        std::cout << "Score: min=" << data.min("Score")
                  << " max=" << data.max("Score")
                  << " sum=" << data.sum("Score")
                  << " mean=" << mean << '\n';

        const auto scores = data.get_storage_float("Score");
        std::vector<std::size_t> positions;
        for (std::size_t i = 0; i < scores.size(); ++i) {
            if (scores[i] && *scores[i] >= mean) positions.push_back(i);
        }

        auto result = data.select({"Name", "Score"}).select_rows(positions);
        result.rename_column("Score", "Grade");
        result.rename_table("At or above the mean");
        result.show();
        const strata::Str path = argc > 2 ? argv[2] : "build/selected.csv";
        result.to_csv(path);
        std::cout << "Saved " << path << '\n';
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
