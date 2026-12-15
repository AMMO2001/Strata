#pragma once

#include <strata/types.hpp>

#include <memory>
#include <vector>


namespace strata::detail {

    class Column;

}


namespace strata {

    class Table {
    private:
        Str table_name_;
        std::vector<std::unique_ptr<detail::Column>> table_columns_;

    public:

        explicit Table(const Str& table_name);

        ~Table();

        // Table owns its columns and is movable, but not copyable
        Table(const Table&) = delete;
        Table& operator=(const Table&) = delete;

        Table(Table&&) noexcept;
        Table& operator=(Table&&) noexcept;

    };

}
