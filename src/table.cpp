#include <exception>
#include <stdexcept>
#include <strata/table.hpp>

#include "column.hpp"
#include "strata/types.hpp"

#include <unordered_map>
#include <algorithm>
#include <utility>


namespace strata {

    Table::Table(const Str& table_name)
        : table_name_(table_name) {
    }

    Table::~Table() = default;

    Table::Table(Table&&) noexcept = default;

    Table& Table::operator=(Table&&) noexcept = default;

    void Table::add_column(const Str& column_name, const StorageStr& column_data) {
        auto column = std::make_unique<detail::Column>(column_name, column_data);
        this->add_column_impl(std::move(column));
    }

    void Table::add_column(const Str& column_name, const StorageInt& column_data) {
        auto column = std::make_unique<detail::Column>(column_name, column_data);
        this->add_column_impl(std::move(column));
    }

    void Table::add_column(const Str& column_name, const StorageFloat& column_data) {
        auto column = std::make_unique<detail::Column>(column_name, column_data);
        this->add_column_impl(std::move(column));
    }

    void Table::add_column(const Str& column_name, const StorageBool& column_data) {
        auto column = std::make_unique<detail::Column>(column_name, column_data);
        this->add_column_impl(std::move(column));
    }

    void Table::add_column_impl(std::unique_ptr<detail::Column> new_column) {
        const Str& column_name = new_column->get_name();

        if (this->column_index_.count(column_name) != 0) {
            throw std::invalid_argument(
                "Column already exists: " + column_name
            );
        }

        const std::size_t current_column_size =
            this->table_columns_.empty()
            ? 0
            : this->table_columns_.front()->size_storage();

        const std::size_t target_column_size = std::max(
            current_column_size,
            new_column->size_storage()
        );

        // Align the new column
        if (new_column->size_storage() < target_column_size) {
            new_column->resize_storage(target_column_size);
        }

        // Register the new column
        auto table_index_it = this->column_index_.emplace(
            column_name,
            new_column.get()
        ).first;

        try {
            // Align existing columns
            if (target_column_size > current_column_size) {
                for (auto& existing_column : this->table_columns_) {
                    existing_column->resize_storage(target_column_size);
                }
            }

            // Transfer ownership
            this->table_columns_.push_back(std::move(new_column));
        }
        catch (...) {
            // Rollback
            this->column_index_.erase(table_index_it);

            for (auto& existing_column : this->table_columns_) {
                if (existing_column->size_storage() > current_column_size) {
                    existing_column->resize_storage(current_column_size);
                }
            }

            throw;
        }
    }

}
