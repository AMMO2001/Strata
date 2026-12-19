#pragma once

#include <strata/types.hpp>

#include <cstddef>
#include <stdexcept>
#include <utility>
#include <variant>


namespace strata::detail {

    // Internal representation of column storage
    using Storage = std::variant<
        StorageInt,
        StorageFloat,
        StorageStr,
        StorageBool
    >;


    class Column {
    private:
        Str column_name_;
        Storage column_storage_;

    public:
        // Create an empty column or a column with existing data
        Column(const Str& column_name, Storage column_storage)
            : column_name_(column_name),
              column_storage_(std::move(column_storage)) {
        }

        // Determine the logical type of the column
        ValueType type_of_column() const {
            if (std::holds_alternative<StorageInt>(this->column_storage_)) {
                return ValueType::Int;
            }

            if (std::holds_alternative<StorageFloat>(this->column_storage_)) {
                return ValueType::Float;
            }

            if (std::holds_alternative<StorageStr>(this->column_storage_)) {
                return ValueType::Str;
            }

            if (std::holds_alternative<StorageBool>(this->column_storage_)) {
                return ValueType::Bool;
            }

            throw std::logic_error("Invalid column storage state");
        }

        const Str& get_name() const {
            return this->column_name_;
        }

        std::size_t size_storage() const {
            return std::visit(
                [](const auto& storage) {
                    return storage.size();
                },
                this->column_storage_
            );
        }

        void resize_storage(std::size_t new_size) {
            std::visit(
                [new_size](auto& storage) {
                    storage.resize(new_size);
                },
                this->column_storage_
            );
        }

        const Storage& get_storage() const {
            return this->column_storage_;
        }
    };
}
