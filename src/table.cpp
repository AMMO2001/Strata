#include <strata/table.hpp>

#include "column.hpp"


namespace strata {

    Table::Table(const Str& table_name)
        : table_name_(table_name) {
    }

    Table::~Table() = default;

    Table::Table(Table&&) noexcept = default;

    Table& Table::operator=(Table&&) noexcept = default;

}
