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
#include <charconv>
#include <cmath>
#include <system_error>
#include <type_traits>
#include <unordered_set>


namespace strata {
    namespace {

        template <typename Operation>
        Float aggregate_numeric(
            const detail::Storage& storage,
            Operation operation
        ) {
            return std::visit(
                [&operation](const auto& data) -> Float {
                    using T = std::decay_t<decltype(data)>;

                    if constexpr (
                        std::is_same_v<T, StorageInt> ||
                        std::is_same_v<T, StorageFloat>
                    ) {
                        return operation(data);
                    }
                    else {
                        throw std::invalid_argument(
                            "Mathematical operations require a numeric column."
                        );
                    }
                },
                storage
            );
        }

    }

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

    detail::Column& Table::find_column(const Str& column_name) {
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

    // Type conversion
    void Table::cast_column(
        const Str& column_name,
        ValueType target_type,
        ErrorPolicy errors
    ) {
        detail::Column& column = this->find_column(column_name);

        if (column.type_of_column() == target_type) {
            return;
        }

        if (column.type_of_column() != ValueType::Str) {
            throw std::invalid_argument(
                "Only string columns can currently be converted."
            );
        }

        const auto& source = std::get<StorageStr>(column.get_storage());

        const auto convert = [&](auto result) {
            using StorageT = decltype(result);
            using T = typename StorageT::value_type::value_type;

            result.reserve(source.size());

            for (std::size_t i = 0; i < source.size(); ++i) {
                const auto& cell = source[i];

                if (!cell.has_value()) {
                    result.push_back(Nothing);
                    continue;
                }

                const Str& text = cell.value();

                T value{};
                bool valid = false;

                if constexpr (std::is_same_v<T, Bool>) {
                    if (text == "true" || text == "1") {
                        value = true;
                        valid = true;
                    }
                    else if (text == "false" || text == "0") {
                        value = false;
                        valid = true;
                    }
                }
                else {
                    const char* begin = text.data();
                    const char* end = begin + text.size();

                    const auto parsed =
                        std::from_chars(begin, end, value);

                    valid = parsed.ec == std::errc{}
                         && parsed.ptr == end;

                    if constexpr (std::is_same_v<T, Float>) {
                        valid = valid && std::isfinite(value);
                    }
                }

                if (valid) {
                    result.push_back(value);
                }
                else if (errors == ErrorPolicy::Coerce) {
                    result.push_back(Nothing);
                }
                else {
                    throw std::invalid_argument(
                        "Cannot convert value in column '" +
                        column_name +
                        "' at position " + std::to_string(i)
                    );
                }
            }

            column.replace_storage(std::move(result));
        };

        switch (target_type) {
            case ValueType::Int:
                convert(StorageInt{});
                break;

            case ValueType::Float:
                convert(StorageFloat{});
                break;

            case ValueType::Bool:
                convert(StorageBool{});
                break;

            default:
                throw std::invalid_argument(
                    "Unsupported target type."
                );
        }
    }

    namespace {
        // Neumaier summation keeps the low-order part lost on each addition.
        template <typename StorageT>
        Float accumulate_values(const StorageT& data, bool average) {
            long double total = 0;
            long double correction = 0;
            std::size_t count = 0;

            for (const auto& cell : data) {
                if (!cell) continue;

                const long double x = *cell;
                const long double next = total + x;
                if (std::isfinite(next)) {
                    correction += std::abs(total) >= std::abs(x)
                        ? (total - next) + x
                        : (x - next) + total;
                }
                total = next;
                ++count;
            }

            if (count == 0) {
                throw std::domain_error(average
                    ? "Cannot calculate mean without numeric values."
                    : "Cannot calculate sum without numeric values.");
            }

            const long double result = total + correction;
            return static_cast<Float>(average ? result / count : result);
        }
    }

    Float Table::mean(const Str& column_name) const {
        const auto& column = this->find_column(column_name);
        return aggregate_numeric(column.get_storage(), [](const auto& data) {
            return accumulate_values(data, true);
        });
    }

    Float Table::sum(const Str& column_name) const {
        const auto& column = this->find_column(column_name);
        return aggregate_numeric(column.get_storage(), [](const auto& data) {
            return accumulate_values(data, false);
        });
    }

    Float Table::min(const Str& column_name) const {
        const auto& column = this->find_column(column_name);

        return aggregate_numeric(
            column.get_storage(),
            [](const auto& data) -> Float {
                using T = typename std::decay_t<
                    decltype(data)
                >::value_type::value_type;

                std::optional<T> minimum;

                for (const auto& value : data) {
                    if (!value.has_value()) {
                        continue;
                    }

                    if (!minimum.has_value() || *value < *minimum) {
                        minimum = *value;
                    }
                }

                if (!minimum.has_value()) {
                    throw std::domain_error(
                        "Cannot calculate minimum without numeric values."
                    );
                }

                return static_cast<Float>(*minimum);
            }
        );
    }

    Float Table::max(const Str& column_name) const {
        const auto& column = this->find_column(column_name);

        return aggregate_numeric(
            column.get_storage(),
            [](const auto& data) -> Float {
                using T = typename std::decay_t<
                    decltype(data)
                >::value_type::value_type;

                std::optional<T> maximum;

                for (const auto& value : data) {
                    if (!value.has_value()) {
                        continue;
                    }

                    if (!maximum.has_value() || *value > *maximum) {
                        maximum = *value;
                    }
                }

                if (!maximum.has_value()) {
                    throw std::domain_error(
                        "Cannot calculate maximum without numeric values."
                    );
                }

                return static_cast<Float>(*maximum);
            }
        );
    }

    void Table::rename_table(const Str& new_name) {
        this->table_name_ = new_name;
    }

    void Table::rename_column(
        const Str& old_name,
        const Str& new_name
    ) {
        auto& column = this->find_column(old_name);

        if (old_name == new_name) {
            return;
        }

        if (new_name.find_first_not_of(" \t\r\n") == Str::npos) {
            throw std::invalid_argument(
                "Column name cannot be empty."
            );
        }

        if (this->table_columns_index_.count(new_name) != 0) {
            throw std::invalid_argument(
                "Column already exists: " + new_name
            );
        }

        Str prepared_name = new_name;

        this->table_columns_index_.emplace(new_name, &column);
        this->table_columns_index_.erase(old_name);

        column.rename(std::move(prepared_name));
    }

    void Table::drop_columns(
        const std::vector<Str>& column_names
    ) {
        std::unordered_set<Str> names;

        // Validate all names before modifying the table
        for (const auto& name : column_names) {
            this->find_column(name);
            names.insert(name);
        }

        // Remove entries from the column index
        for (const auto& name : names) {
            this->table_columns_index_.erase(name);
        }

        // Remove columns and release their resources
        this->table_columns_.erase(
            std::remove_if(
                this->table_columns_.begin(),
                this->table_columns_.end(),
                [&names](const auto& column) {
                    return names.count(column->get_name()) != 0;
                }
            ),
            this->table_columns_.end()
        );
    }

    Table Table::select(
        const std::vector<Str>& column_names
    ) const {
        Table result(this->table_name_);

        for (const auto& name : column_names) {
            const auto& column = this->find_column(name);

            auto new_column = std::make_unique<detail::Column>(
                column.get_name(),
                column.get_storage()
            );

            result.add_column_impl(std::move(new_column));
        }

        return result;
    }

    Table Table::select_rows(
        const std::vector<std::size_t>& positions
    ) const {
        Table result(this->table_name_);

        const std::size_t row_count =
            this->table_columns_.empty()
            ? 0
            : this->table_columns_.front()->size_storage();

        for (const auto position : positions) {
            if (position >= row_count) {
                throw std::out_of_range(
                    "Row position out of range: " +
                    std::to_string(position)
                );
            }
        }

        for (const auto& column : this->table_columns_) {
            std::visit(
                [&](const auto& storage) {
                    using StorageT =
                        std::decay_t<decltype(storage)>;

                    StorageT selected;
                    selected.reserve(positions.size());

                    for (const auto position : positions) {
                        selected.push_back(storage[position]);
                    }

                    result.add_column(column->get_name(), selected);
                },
                column->get_storage()
            );
        }

        return result;
    }



}
