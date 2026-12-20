#pragma once

#include <strata/types.hpp>

#include <memory>
#include <vector>
#include <unordered_map>
#include <sstream>


namespace strata::detail {

    class Column;

}


namespace strata {

    class Table {
    private:
        Str table_name_;
        std::vector<std::unique_ptr<detail::Column>> table_columns_;
        std::unordered_map<Str, detail::Column*> table_columns_index_;

        void add_column_impl(std::unique_ptr<detail::Column> column);
        const detail::Column& find_column(const Str& column_name) const;

    public:
        explicit Table(const Str& table_name);

        ~Table();

        // Table owns its columns and is movable, but not copyable
        Table(const Table&) = delete;
        Table& operator=(const Table&) = delete;

        Table(Table&&) noexcept;
        Table& operator=(Table&&) noexcept;

        // add_column() pre init
        void add_column(const Str& name, const StorageInt& data);
        void add_column(const Str& name, const StorageFloat& data);
        void add_column(const Str& name, const StorageStr& data);
        void add_column(const Str& name, const StorageBool& data);

        // get_storage_type() pre init
        StorageInt get_storage_int(const Str& column_name) const;
        StorageFloat get_storage_float(const Str& column_name) const;
        StorageStr get_storage_str(const Str& column_name) const;
        StorageBool get_storage_bool(const Str& column_name) const;

        void show() const;

        void info() const;
    };
}
