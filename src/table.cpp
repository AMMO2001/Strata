#include <cstddef>
#include <strata/table.hpp>

#include "column.hpp"
#include "strata/types.hpp"

#include <unordered_map>
#include <algorithm>
#include <utility>
#include <variant>
#include <stdexcept>
#include <iostream>
#include <optional>
#include <iomanip>
#include <string>
#include <sstream>


namespace strata {

    Table::Table(const Str& table_name)
        : table_name_(table_name) {
    }

    Table::~Table() = default;

    Table::Table(Table&& other) noexcept
        : table_name_(std::move(other.table_name_)),
          table_columns_(std::move(other.table_columns_)),
          table_columns_index_(std::move(other.table_columns_index_)) {

        other.table_columns_index_.clear();
        other.table_columns_.clear();
        other.table_name_.clear();
    }

    Table& Table::operator=(Table&& other) noexcept {
        if (this == &other) {
            return *this;
        }

        this->table_columns_index_.clear();

        this->table_name_ = std::move(other.table_name_);
        this->table_columns_ = std::move(other.table_columns_);
        this->table_columns_index_ =
            std::move(other.table_columns_index_);

        other.table_columns_index_.clear();
        other.table_columns_.clear();
        other.table_name_.clear();

        return *this;
    }

    void Table::add_column(const Str& column_name, const StorageInt& column_data) {
        auto column = std::make_unique<detail::Column>(column_name, column_data);
        this->add_column_impl(std::move(column));
    }

    void Table::add_column(const Str& column_name, const StorageFloat& column_data) {
        auto column = std::make_unique<detail::Column>(column_name, column_data);
        this->add_column_impl(std::move(column));
    }

    void Table::add_column(const Str& column_name, const StorageStr& column_data) {
        auto column = std::make_unique<detail::Column>(column_name, column_data);
        this->add_column_impl(std::move(column));
    }

    void Table::add_column(const Str& column_name, const StorageBool& column_data) {
        auto column = std::make_unique<detail::Column>(column_name, column_data);
        this->add_column_impl(std::move(column));
    }

    void Table::add_column_impl(std::unique_ptr<detail::Column> new_column) {
        const Str& column_name = new_column->get_name();

        if (this->table_columns_index_.count(column_name) != 0) {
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
        auto table_index_it = this->table_columns_index_.emplace(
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
            this->table_columns_index_.erase(table_index_it);

            for (auto& existing_column : this->table_columns_) {
                if (existing_column->size_storage() > current_column_size) {
                    existing_column->resize_storage(current_column_size);
                }
            }

            throw;
        }
    }

    const detail::Column& Table::find_column(const Str& column_name) const {
        const auto it = this->table_columns_index_.find(column_name);
        if (it == this->table_columns_index_.end()) {
            throw std::out_of_range(
                "Column does not exist: " + column_name
            );
        }
        return *it->second;
    }

    StorageInt Table::get_storage_int(const Str& column_name) const {
        const detail::Column& column = this->find_column(column_name);

        const StorageInt* storage = std::get_if<StorageInt>(&column.get_storage());

        if (storage == nullptr) {
            throw std::invalid_argument(
                "Column type mismatch: " + column_name + ". Expected Int."
            );
        }

        return *storage;
    }

    StorageFloat Table::get_storage_float(const Str& column_name) const {
        const detail::Column& column = this->find_column(column_name);

        const StorageFloat* storage = std::get_if<StorageFloat>(&column.get_storage());

        if (storage == nullptr) {
            throw std::invalid_argument(
                "Column type mismatch: " + column_name + ". Expected Float."
            );
        }

        return *storage;
    }

    StorageStr Table::get_storage_str(const Str& column_name) const {
        const detail::Column& column = this->find_column(column_name);

        const StorageStr* storage = std::get_if<StorageStr>(&column.get_storage());

        if (storage == nullptr) {
            throw std::invalid_argument(
                "Column type mismatch: " + column_name + ". Expected Str."
            );
        }

        return *storage;
    }

    StorageBool Table::get_storage_bool(const Str& column_name) const {
        const detail::Column& column = this->find_column(column_name);

        const StorageBool* storage = std::get_if<StorageBool>(&column.get_storage());

        if (storage == nullptr) {
            throw std::invalid_argument(
                "Column type mismatch: " + column_name + ". Expected Bool."
            );
        }

        return *storage;
    }

    void Table::show() const {
        if (this->table_columns_.empty()) {
            std::cout << "\nTable \"" << this->table_name_
                      << "\" is empty. Nothing to show.\n\n";
            return;
        }

        constexpr std::size_t column_width = 18;
        const Str gap = "  ";

        const std::size_t row_count =
            this->table_columns_.front()->size_storage();

        const std::size_t column_count =
            this->table_columns_.size();

        const std::size_t position_width = std::max(
            std::size_t{8},
            std::to_string(row_count == 0 ? 0 : row_count - 1).size()
        );

        // Center text
        const auto center_text = [](const Str& text, std::size_t width) -> Str {
            if (text.size() >= width) {
                return text;
            }

            const std::size_t padding = width - text.size();
            const std::size_t left = padding / 2;

            return Str(left, ' ') + text + Str(padding - left, ' ');
        };

        // Format a single cell
        const auto format_cell = [&center_text, column_width](const Str& text) {
            Str escaped;

            for (const char character : text) {
                switch (character) {
                    case '\n':
                        escaped += "\\n";
                        break;

                    case '\t':
                        escaped += "\\t";
                        break;

                    case '\r':
                        escaped += "\\r";
                        break;

                    default:
                        escaped += character;
                }
            }

            return center_text(
                escaped.substr(0, column_width),
                column_width
            );
        };

        // Select visible positions
        const auto preview_positions = [](
            std::size_t count,
            std::size_t limit,
            std::size_t side
        ) {
            std::vector<std::optional<std::size_t>> positions;

            if (count <= limit) {
                for (std::size_t i = 0; i < count; ++i) {
                    positions.emplace_back(i);
                }
            } else {
                for (std::size_t i = 0; i < side; ++i) {
                    positions.emplace_back(i);
                }

                positions.emplace_back(std::nullopt);

                for (std::size_t i = count - side; i < count; ++i) {
                    positions.emplace_back(i);
                }
            }

            return positions;
        };

        const auto columns = preview_positions(column_count, 5, 2);
        const auto rows = preview_positions(row_count, 10, 5);

        const std::size_t table_width =
            position_width + columns.size() * (column_width + gap.size());

        // Create horizontal separators
        const auto make_line = [](std::size_t width) {
            Str line;

            for (std::size_t i = 0; i < width; ++i) {
                line += "─";
            }

            return line;
        };

        Str separator = make_line(position_width);

        for (std::size_t i = 0; i < columns.size(); ++i) {
            separator += gap + make_line(column_width);
        }

        // Table name
        std::cout << '\n'
                  << center_text(this->table_name_, table_width)
                  << "\n\n";

        // Column headers
        std::cout << separator << '\n';
        std::cout << center_text("Position", position_width);

        for (const auto& column : columns) {
            const Str name = column.has_value()
                ? this->table_columns_[*column]->get_name()
                : "...";

            std::cout << gap << format_cell(name);
        }

        std::cout << '\n' << separator << '\n';

        // Table without rows
        if (row_count == 0) {
            std::cout << "\nAll columns are empty. Showing column names only.\n\n";
            return;
        }

        // Table contents
        for (const auto& row : rows) {
            const Str position = row.has_value()
                ? std::to_string(*row)
                : "...";

            std::cout << center_text(position, position_width);

            for (const auto& column : columns) {
                Str value = row.has_value() && column.has_value()
                    ? this->table_columns_[*column]->value_as_string(*row)
                    : "...";

                if (row.has_value() && column.has_value()
                    && value.size() > column_width) {

                    const ValueType type =
                        this->table_columns_[*column]->type_of_column();

                    if (type == ValueType::Int || type == ValueType::Float) {
                        value.replace(column_width - 3, Str::npos, "...");
                    }
                }

                std::cout << gap << format_cell(value);
            }

            std::cout << '\n';
        }

        std::cout << '\n';
    }

    void Table::info() const {
        std::ostringstream output;
        const std::size_t column_count = this->table_columns_.size();

        const std::size_t row_count =
            this->table_columns_.empty()
            ? 0
            : this->table_columns_.front()->size_storage();

        output << '\n'
               << "Table:   " << this->table_name_ << "\n\n"
               << "Rows:    " << row_count << '\n'
               << "Columns: " << column_count << "\n\n";

        if (column_count != 0) {
            // Determine the maximum column name width
            std::size_t name_width{8};

            for (const auto& column : this->table_columns_) {
                name_width = std::max(
                    name_width,
                    column->get_name().size() + 2
                );
            }

            constexpr int standard_width = 12;

            // Print headers
            output << std::left
                  << std::setw(standard_width) << "Position"
                  << std::setw(name_width) << "Column"
                  << std::setw(standard_width) << "Type"
                  << std::setw(standard_width) << "Non-null"
                  << std::setw(standard_width) << "Missing"
                  << '\n';

            // Print column information
            std::size_t position{0};

            for (const auto& column : this->table_columns_) {
                const std::size_t missing = column->count_missing();
                const std::size_t non_null = row_count - missing;

                output << std::setw(standard_width) << position
                      << std::setw(name_width) << column->get_name()
                      << std::setw(standard_width) << column->type_of_column_as_string()
                      << std::setw(standard_width) << non_null
                      << std::setw(standard_width) << missing
                      << '\n';

                ++position;
            }
        }
        output << '\n';

        const Str text = output.str();

        std::cout.write(
            text.data(),
            static_cast<std::streamsize>(text.size())
        );
    }
}
