#include <strata/about.hpp>

#include <iostream>

namespace strata {

    void about() {
        std::cout << R"(
        ------------------------------------------------------
                        Welcome to Strata!

        A C++ library for working with tabular data.
        ------------------------------------------------------

        All needed tools you call from "strata" library name.
        At start we should introduce our built-in data types.

        For single values:
        ----------------------
        Int = std::int64_t
        Float = double
        Str = std::string
        Bool = bool
        Nothing = std::nullopt
        ----------------------

        >>> strata::TYPE_YOU_NEED value_name = YOUR_VALUE;

        As example:

        >>> strata::Str greeting = "Hello!";

        For containers:
        ----------------------------------------------------
        StorageInt = std::vector<std::optional<Int>>
        StorageFloat = std::vector<std::optional<double>>
        StorageStr = std::vector<std::optional<std::string>>
        StorageBool = std::vector<std::optional<Bool>>
        ----------------------------------------------------

        >>> strata::CONTAINER_TYPE container_name = {YOUR_VALUES, ...};

        As example:

        >>> strata::StorageFloat famous_numbers = {1.618, 2.712, 3.14};

        Only class that you will use calls "Table".

        >>> strata::Table table_name = {"Table Name"};

        Then you able to use built-in methonds, such as:

        >>> Table.add_columns(column_1, ..., column_n);

        Or maybe well-known:

        >>> Table.info();

        Now you know everything for start using Strata!

        ...
        )" << '\n';
    }
}
