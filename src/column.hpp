#pragma once

#include <strata/types.hpp>

#include <cstddef>
#include <stdexcept>
#include <utility>
#include <variant>
#include <sstream>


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

        // Get column name
        const Str& get_name() const {
            return this->column_name_;
        }

        // Get column size
        std::size_t size_storage() const {
            return std::visit(
                [](const auto& storage) {
                    return storage.size();
                },
                this->column_storage_
            );
        }

        // Explicit column size by adding Nothing values
        void resize_storage(std::size_t new_size) {
            std::visit(
                [new_size](auto& storage) {
                    storage.resize(new_size);
                },
                this->column_storage_
            );
        }

        // Get Storage of current column
        const Storage& get_storage() const {
            return this->column_storage_;
        }

        Str value_as_string(std::size_t position) const {
            return std::visit(
                [position](const auto& storage) -> Str {
                    const auto& value = storage.at(position);

                    if (!value.has_value()) {
                        return "Nothing";
                    }

                    std::ostringstream stream;
                    stream << std::boolalpha << value.value();

                    return stream.str();
                },
                this->column_storage_
            );
        }

        Str type_of_column_as_string() const {
            switch (this->type_of_column()) {
                case ValueType::Int:
                    return "Int";

                case ValueType::Float:
                    return "Float";

                case ValueType::Str:
                    return "Str";

                case ValueType::Bool:
                    return "Bool";
            }

            throw std::logic_error("Unsupported column value type");
        }

        std::size_t count_missing() const {
            return std::visit(
                [](const auto& storage) -> std::size_t {
                    std::size_t counter{};

                    for (const auto& value : storage) {
                        if (!value.has_value()) {
                            ++counter;
                        }
                    }

                    return counter;
                },
                this->column_storage_
            );
        }

        void replace_storage(Storage new_storage) noexcept {
            this->column_storage_ = std::move(new_storage);
        }

        void rename(Str new_name) noexcept {
            this->column_name_ = std::move(new_name);
        }

    };

}
