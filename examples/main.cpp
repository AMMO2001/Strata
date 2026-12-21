#include <strata/strata.hpp>

#include <iostream>

int main() {
    strata::Table students = strata::read_csv("./examples/students.csv");

    students.cast_column("Age", strata::ValueType::Int);
    students.cast_column("Score", strata::ValueType::Float);
    students.cast_column("Active", strata::ValueType::Bool);

    students.rename_table("Students");

    students.show();

    // Select columns
    auto subset = students.select({"Name", "Age", "Score"});

    subset.rename_table("Selected students");
    subset.rename_column("Score", "Grade");

    subset.show();

    // Select rows
    auto result = subset.select_rows({0, 2, 3});

    result.rename_table("Final results");
    result.drop_columns({"Age"});

    result.show();
    result.info();

    result.to_csv("results.csv", true);

    // Original table remains unchanged
    students.show();

    return 0;
}
