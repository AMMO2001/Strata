#include <strata/table.hpp>

#include "column.hpp"

#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <fcntl.h>
#include <stdio.h>
#include <system_error>
#include <unistd.h>
#include <filesystem>
#include <fstream>
#include <ostream>
#include <stdexcept>
#include <cstddef>
#include <iomanip>
#include <limits>
#include <locale>
#include <type_traits>
#include <variant>


namespace strata {

    namespace {

        // Linux: keep the staging file private and on the destination filesystem.
        class TemporaryCsv {
        public:
            explicit TemporaryCsv(const std::filesystem::path& target)
                : directory_((target.parent_path() / ".strata-XXXXXX").string()),
                  file_(directory_ + "/data") {
                if (!::mkdtemp(this->directory_.data())) {
                    throw std::runtime_error("Cannot open file for writing: " + target.string());
                }
                // Both strings are allocated before creating the directory.
                std::copy(this->directory_.begin(), this->directory_.end(), this->file_.begin());
            }

            TemporaryCsv(const TemporaryCsv&) = delete;
            TemporaryCsv& operator=(const TemporaryCsv&) = delete;

            ~TemporaryCsv() {
                ::unlink(this->file_.c_str());
                ::rmdir(this->directory_.c_str());
            }

            const Str& path() const {
                return this->file_;
            }

        private:
            Str directory_;
            Str file_;
        };

        void write_csv_string(std::ostream& output, const Str& value) {
            output << '"';

            for (const char ch : value) {
                if (ch == '"') {
                    output << '"';
                }
                output << ch;
            }
            output << '"';
        }

        void write_csv_value(std::ostream& output, const detail::Storage& storage, std::size_t position) {
            std::visit(
                [&output, position](const auto& data) {
                    const auto& value = data.at(position);

                    if (!value.has_value()) {
                        return;
                    }

                    using T = std::decay_t<decltype(value.value())>;

                    if constexpr (std::is_same_v<T, Str>) {
                        write_csv_string(output, value.value());
                    }
                    else if constexpr (std::is_same_v<T, Bool>) {
                        output << (value.value() ? "true" : "false");
                    }
                    else {
                        output << value.value();
                    }
                },
                storage
            );
        }

    }


    void Table::to_csv(const Str& path, bool overwrite) const {
        if (this->table_columns_.empty()) {
            throw std::runtime_error("Cannot export a table without columns.");
        }

        if (path.find('\0') != Str::npos) {
            throw std::runtime_error("CSV path contains a null character.");
        }

        const std::filesystem::path target = std::filesystem::absolute(path);
        const auto status = std::filesystem::symlink_status(target);
        if (!overwrite && std::filesystem::exists(status)) {
            throw std::runtime_error(
                "File already exists: " + path +
                ". Choose a different name or allow overwriting."
            );
        }

        if (std::filesystem::exists(status) && !std::filesystem::is_regular_file(status)) {
            throw std::runtime_error("Cannot open file for writing: " + path);
        }

        TemporaryCsv temporary(target);
        std::ofstream file(temporary.path(), std::ios::binary);

        if (!file.is_open()) {
            throw std::runtime_error(
                "Cannot open file for writing: " + path
            );
        }

        file.imbue(std::locale::classic());

        file << std::setprecision(
            std::numeric_limits<Float>::max_digits10
        );

        // Write column names
        for (const auto& column : this->table_columns_) {
            if (column != this->table_columns_.front()) {
                file << ',';
            }
            write_csv_string(file, column->get_name());
        }
        file << '\n';

        std::size_t row_count = this->table_columns_.front()->size_storage();

        for (std::size_t current_pos = 0; current_pos < row_count; ++current_pos) {
            for (const auto& column : this->table_columns_) {
                if (column != this->table_columns_.front()) {
                    file << ',';
                }
                write_csv_value(file, column->get_storage(), current_pos);
            }
            file << '\n';
        }

        // Close file and check writing result
        file.close();

        if (file.fail()) {
            throw std::runtime_error(
                "Failed to write CSV file: " + path
            );
        }

        // Only the atomic rename decides whether a concurrent creator wins.
        const unsigned flags = overwrite ? 0 : RENAME_NOREPLACE;
        if (::renameat2(AT_FDCWD, temporary.path().c_str(),
                        AT_FDCWD, target.c_str(), flags) != 0) {
            const int error = errno;
            if (!overwrite && error == EEXIST) {
                throw std::runtime_error("File already exists: " + path);
            }
            throw std::filesystem::filesystem_error(
                "Cannot publish CSV file", target, std::error_code(error, std::generic_category())
            );
        }
    }

}
