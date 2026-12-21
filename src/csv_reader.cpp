#include <strata/csv.hpp>
#include <strata/table.hpp>
#include <strata/types.hpp>

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <istream>
#include <limits>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace strata {
    namespace {
        struct CsvField {
            Str value;
            bool quoted = false;
        };

        enum class ParserState { Start, Unquoted, Quoted, AfterQuote };

        struct CsvWarnings {
            std::size_t renamed = 0;
            std::size_t short_rows = 0;
            std::size_t long_rows = 0;
            std::size_t malformed_records = 0;
        };

        // Parse discarded fields too: a quoted field can contain newlines.
        // TODO: Offer a strict mode for malformed quotes and uneven records.
        bool read_csv_record(std::istream& input, std::vector<CsvField>& record,
                             std::size_t limit, CsvWarnings& warnings) {
            record.clear();
            CsvField field;
            ParserState state = ParserState::Start;
            bool has_data = false;
            bool extra = false;
            bool malformed = false;

            const auto append = [&](char ch) {
                if (record.size() < limit) {
                    field.value += ch;
                }
            };

            const auto finish_field = [&]() {
                if (record.size() < limit) {
                    record.push_back(std::move(field));
                } else {
                    extra = true;
                }
                field = CsvField{};
                state = ParserState::Start;
            };

            char ch;
            while (input.get(ch)) {
                has_data = true;
                if (state != ParserState::Quoted && (ch == '\n' || ch == '\r')) {
                    if (ch == '\r' && input.peek() == '\n') {
                        input.get();
                    }
                    break;
                }

                if (ch == ',' && state != ParserState::Quoted) {
                    finish_field();
                    continue;
                }

                switch (state) {
                    case ParserState::Start:
                        if (ch == '"') {
                            field.quoted = true;
                            state = ParserState::Quoted;
                        } else {
                            append(ch);
                            state = ParserState::Unquoted;
                        }
                        break;

                    case ParserState::Unquoted:
                        if (ch == '"') {
                            malformed = true;
                        }
                        append(ch);
                        break;

                    case ParserState::Quoted:
                        if (ch == '"') {
                            state = ParserState::AfterQuote;
                        } else {
                            append(ch);
                        }
                        break;

                    case ParserState::AfterQuote:
                        if (ch == '"') {
                            append('"');
                            state = ParserState::Quoted;
                        } else {
                            // Preserve unexpected text following a closing quote.
                            malformed = true;
                            append(ch);
                            state = ParserState::Unquoted;
                        }
                        break;
                }
            }

            if (input.bad() || (input.fail() && !input.eof())) {
                throw std::runtime_error("Failed to read CSV file.");
            }
            if (!has_data) {
                return false;
            }

            // An unclosed quote may absorb subsequent physical lines until EOF.
            if (malformed || state == ParserState::Quoted) {
                ++warnings.malformed_records;
            }
            finish_field();
            if (extra) {
                ++warnings.long_rows;
            }
            return true;
        }

        void repair_headers(std::vector<CsvField>& headers, CsvWarnings& warnings) {
            std::unordered_set<Str> reserved;
            std::unordered_set<Str> seen;
            std::unordered_map<Str, std::size_t> suffixes;

            // Preserve original names even when they occur later in the header.
            for (const auto& header : headers) {
                reserved.insert(header.value);
            }

            for (std::size_t i = 0; i < headers.size(); ++i) {
                Str& name = headers[i].value;
                const bool blank = name.find_first_not_of(" \t\r\n\v\f") == Str::npos;
                if (!blank && seen.insert(name).second) {
                    continue;
                }

                const Str base = blank ? "Unnamed_" + std::to_string(i) : name;
                Str candidate = base;
                auto& suffix = suffixes[base];
                while (!reserved.insert(candidate).second) {
                    candidate = base + "_" + std::to_string(++suffix);
                }
                name = std::move(candidate);
                ++warnings.renamed;
            }
        }
    }

    Table read_csv(const Str& path) {
        if (path.empty() || path.find('\0') != Str::npos) {
            throw std::invalid_argument("Invalid CSV file path.");
        }

        std::ifstream file(path, std::ios::binary);
        if (!file.is_open()) {
            throw std::runtime_error("Cannot open CSV file: " + path);
        }

        CsvWarnings warnings;
        std::vector<CsvField> headers;
        if (!read_csv_record(file, headers, std::numeric_limits<std::size_t>::max(), warnings)) {
            throw std::runtime_error("CSV file is empty.");
        }
        repair_headers(headers, warnings);

        const std::size_t column_count = headers.size();
        std::vector<StorageStr> columns(column_count);
        std::vector<CsvField> record;

        // The header fixes the table width. Never grow the schema from data rows.
        while (read_csv_record(file, record, column_count, warnings)) {
            if (record.size() < column_count) {
                ++warnings.short_rows;
                record.resize(column_count);
            }
            for (std::size_t i = 0; i < column_count; ++i) {
                auto& field = record[i];
                // An empty quoted string is a value. An empty unquoted field is missing.
                if (!field.quoted && field.value.empty()) {
                    columns[i].push_back(Nothing);
                } else {
                    columns[i].emplace_back(std::move(field.value));
                }
            }
        }

        Table table(std::filesystem::path(path).stem().string());
        for (std::size_t i = 0; i < column_count; ++i) {
            table.add_column(headers[i].value, columns[i]);
            // add_column copies its input. Release the imported column immediately.
            StorageStr{}.swap(columns[i]);
        }

        if (warnings.renamed || warnings.short_rows || warnings.long_rows ||
            warnings.malformed_records) {
            std::cerr << "Strata CSV warning: renamed headers=" << warnings.renamed
                      << ", rows padded with Nothing=" << warnings.short_rows
                      << ", rows with discarded extra fields=" << warnings.long_rows
                      << ", records with malformed quotes=" << warnings.malformed_records
                      << '\n';
        }
        return table;
    }
}
