#pragma once

#include <strata/types.hpp>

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

        static Storage make_empty_storage(ValueType value_type) {
            switch (value_type) {
                case ValueType::Int:
                    return StorageInt{};

                case ValueType::Float:
                    return StorageFloat{};

                case ValueType::Str:
                    return StorageStr{};

                case ValueType::Bool:
                    return StorageBool{};
            }

            throw std::invalid_argument("Unsupported column value type");
        }

    public:

        // Create an empty column
        Column(const Str& column_name, ValueType value_type)
            : column_name_(column_name),
              column_storage_(make_empty_storage(value_type)) {
        }

        // Create a column with existing data
        Column(const Str& column_name, Storage column_storage)
            : column_name_(column_name),
              column_storage_(std::move(column_storage)) {
        }

        // Determine the logical type of the column
        ValueType type_of_column() const {
            if (std::holds_alternative<StorageInt>(column_storage_)) {
                return ValueType::Int;
            }

            if (std::holds_alternative<StorageFloat>(column_storage_)) {
                return ValueType::Float;
            }

            if (std::holds_alternative<StorageStr>(column_storage_)) {
                return ValueType::Str;
            }

            if (std::holds_alternative<StorageBool>(column_storage_)) {
                return ValueType::Bool;
            }

            throw std::logic_error("Invalid column storage state");
        }

    };

}
