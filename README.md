<p align="center">
  <img src="pics/STRATA_LOGO.png" alt="Strata" width="270">
</p>

# Strata

![Version](https://img.shields.io/badge/version-0.1.0-16776b)
![C++17](https://img.shields.io/badge/C%2B%2B-17-24558a)
![Linux](https://img.shields.io/badge/platform-Linux-374151)

Strata is a C++17 library for working with in-memory tables. Read a CSV file, choose a type for each column, calculate statistics and export a selection. Each column has one type, and every cell can hold a missing value.

## Quick start

Which students scored at or above the class mean? The [demo](examples/main.cpp) answers this question using [six sample records](examples/students.csv). Only three have scores. The demo averages those three, keeps scores equal to or above **4.125**, and writes the result to a new file.

Run these commands from the repository root on Linux. You need CMake 3.20+, a C++17 toolchain with floating-point `std::from_chars`, and Linux support for `renameat2` with `RENAME_NOREPLACE` on the output filesystem.

```sh
cmake -S . -B build
cmake --build build
./build/strata_demo
cat build/selected.csv
```

Expected output file:

```csv
"Name","Grade"
"Alice",4.5
"Smith, John",4.125
```

The demo protects existing files. For a second run, pass the input path and an unused output path.

```sh
./build/strata_demo examples/students.csv build/second-run.csv
```

## Use Strata in a CMake project

Place the repository under `vendor/Strata`. After defining your executable target, link it to the library.

```cmake
add_subdirectory(vendor/Strata EXCLUDE_FROM_ALL)
target_link_libraries(my_app PRIVATE strata)
```

Include the public header in your application.

```cpp
#include <strata/strata.hpp>
#include <iostream>

int main() {
    strata::Table students("Students");
    students.add_column("Name", strata::StorageStr{"Alice", "Bob", "Kim"});
    students.add_column("Score", strata::StorageFloat{4.5, strata::Nothing, 3.75});

    students.show();
    std::cout << "Mean: " << students.mean("Score") << '\n';  // 4.125
}
```

## Column types and missing values

| Logical type | C++ value | Column storage | Typed getter |
|---|---|---|---|
| `Int` | `std::int64_t` | `StorageInt` | `get_storage_int` |
| `Float` | `double` | `StorageFloat` | `get_storage_float` |
| `Str` | `std::string` | `StorageStr` | `get_storage_str` |
| `Bool` | `bool` | `StorageBool` | `get_storage_bool` |

Each storage alias represents a `std::vector<std::optional<T>>`. Use `strata::Nothing` for a missing cell. Zero, `false` and an empty string are present values.

Column names must be unique. Adding a column pads shorter columns with missing values, including existing columns if the new one is longer. A typed getter returns an independent copy and throws on a type mismatch.

## CSV and explicit conversion

CSV import preserves text such as `0012` until you choose to convert the column. The following program keeps the original table intact when selecting and renaming columns.

```cpp
#include <strata/strata.hpp>

int main() {
    auto data = strata::read_csv("examples/students.csv");
    data.cast_column("Score", strata::ValueType::Float);
    data.cast_column("Active", strata::ValueType::Bool,
                     strata::ErrorPolicy::Coerce);

    auto result = data.select({"Name", "Score"}).select_rows({0, 2});
    result.rename_column("Score", "Grade");
    result.info();
    result.to_csv("build/grades.csv");
}
```

- The first CSV record defines the names and width. Import repairs blank and duplicate names, pads short rows and **discards fields beyond the header width**. Check the warning summary on standard error.
- An empty unquoted field becomes `Nothing`. A quoted empty field (`""`) becomes an empty string. Quoted fields support commas, line breaks and doubled quotes.
- Convert `Str` to `Int`, `Float` or `Bool`. Boolean input accepts `true`, `false`, `1` and `0`. Missing cells stay missing.
- The default `ErrorPolicy::Raise` leaves the original column unchanged if conversion fails. `ErrorPolicy::Coerce` replaces invalid values with `Nothing`.
- Export writes to a temporary file before publishing it. Use `to_csv(path, true)` only when replacement is intended. CSV carries no column type metadata.

## Table operations

| Task | API and behaviour |
|---|---|
| Inspect | `show()` previews up to ten data rows. `info()` lists every column, its type and counts of present and missing values. |
| Calculate | `min(name)`, `max(name)`, `sum(name)` and `mean(name)` return `Float` for numeric columns. They skip missing values and throw if no observations remain. |
| Select | `select({"Name", "Score"})` and `select_rows({0, 2})` return independent tables in the requested order. Positions start at zero in each result. |
| Modify | `rename_table(name)`, `rename_column(old_name, new_name)` and `drop_columns({"Age"})` modify the current table. |

The [demo](examples/main.cpp) computes matching row positions in application code. The [selection example](examples/selection.cpp) also demonstrates column removal and explicitly replaces `results.csv` when run.

## Testing and limitations

After the default static build, run the [precision regression](tests/precision.cpp) from the repository root.

```sh
g++ -std=c++17 -Iinclude tests/precision.cpp build/libstrata.a -o build/precision
./build/precision
```

Expected output for `[1e30, 1, -1e30]` is `1 0.33333333333333331`. The test exits with a nonzero status on failure.

- Neumaier summation reduces rounding error. Multiple widely separated scales can still defeat compensation. In testing, `[1e100, 1e30, 1, -1e30, -1e100]` produced zero for both sum and mean instead of 1 and 0.2.
- Malformed quotes can merge CSV records. Inspect warnings and keep the original input.
- Terminal preview widths are measured in bytes. Multibyte text can appear misaligned or truncated.
- CSV export currently depends on Linux. Replacing a file can change its permissions.

## Roadmap

Potential next steps include predicate-based row selection, sorting, grouped aggregation and joins.
