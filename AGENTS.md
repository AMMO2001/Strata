# Strata — Agent Instructions

## 1. Project goals

Strata is a C++ library for working with tabular data.

The project has two equally important goals:

- Develop a functional, efficient, and intuitive tabular data library.
- Help the author develop a deep understanding of C++, software architecture, data structures, resource ownership, and memory management.

The author makes final architectural decisions. Educational value must not be sacrificed for implementation speed.

## 2. Core philosophy

- Explicit is better than implicit.
- Simple is better than complex.
- Errors must not pass silently.
- Each function should perform one logical operation. Overloads are allowed when they preserve the operation's semantics.
- Prefer predictable, documented behavior and strict typing.
- Never silently convert, overwrite, truncate, or delete user data.
- Maintain structural invariants automatically when this behavior is part of the documented API contract.
- Avoid premature optimization, unnecessary abstractions, and unrelated refactoring.
- Prefer RAII and explicit resource ownership.

## 3. Architecture

Preserve the following agreed design unless the author approves a change:

- C++17 and CMake.
- `strata::Table` is the primary public class.
- `strata::detail::Column` is internal. Users create columns through `Table`.
- Data is stored in homogeneous columns.
- Public primitive aliases: `Int` (`std::int64_t`), `Float` (`double`), `Str` (`std::string`), and `Bool` (`bool`).
- Missing values are represented by `std::optional<T>`. The public constant `Nothing` is `std::nullopt`.
- Public storage aliases: `StorageInt`, `StorageFloat`, `StorageStr`, and `StorageBool`, each based on `std::vector<std::optional<T>>`.
- `ValueType` describes the logical type: `Int`, `Float`, `Str`, or `Bool`.
- `strata::detail::Storage` is a `std::variant<StorageInt, StorageFloat, StorageStr, StorageBool>`.
- Do not rename `Storage` to `ColumnType` or introduce a redundant storage-type enum.
- Derive a column's logical type from the active storage alternative.
- `Table::table_columns_` exclusively owns the columns through `std::unique_ptr<detail::Column>`.
- `Table` uses `std::unordered_map<Str, detail::Column*> column_index_` for fast lookup by name. All pointers in the index are non-owning.
- Keep the complete definition of `Column` out of public headers. Define relevant `Table` special members in a source file where `Column` is complete.
- `Table` is currently movable but not copyable. Deep-copy semantics remain to be designed.
- Do not introduce public `Row`, `Series`, or universal `Value` abstractions at this stage.

Inspect the actual source before relying on implementation details. Report discrepancies rather than silently changing the architecture.

## 4. Table invariants and API contracts

After every successful public operation:

- Column names are unique.
- All columns have the same number of elements.
- Each column retains its logical type.
- Missing values are represented by disengaged optionals.
- Resource ownership remains valid.

After every public operation, including one that throws, `table_columns_` and `column_index_` must remain consistent. Each owned column must have exactly one index entry under its name pointing to that column, with no extra entries.

### Adding columns

`Table::add_column` has four overloads taking a name and one of `StorageInt`, `StorageFloat`, `StorageStr`, or `StorageBool`. There is no `ValueType` overload. Pass an empty typed container such as `StorageInt{}` to create an empty typed column. All four overloads delegate to the shared private method `add_column_impl()`.

For an existing table with N rows and an incoming column with M elements, the resulting row count is `max(N, M)`.

- The first populated column in a table with no rows establishes its row count.
- A new column created without data is filled with `Nothing` to the current row count.
- If the incoming column is longer, extend all existing columns with `Nothing`.
- If the incoming column is shorter, extend the incoming column with `Nothing`.
- If lengths match, no padding is needed.
- Preserve all existing values, their order, and their types.
- Length mismatch alone is not an error.
- A duplicate column name is an error; never overwrite the existing column.

Automatic positional padding is an explicit part of the `add_column` contract. It does not imply index-based alignment or permission for other implicit transformations.

Use the existing rectangular-table invariant to determine the current row count; do not scan for the longest existing column unnecessarily. `std::vector::resize` can append disengaged optionals when growing storage. Never shrink storage during alignment. Rollback may remove only padding added by the failed operation.

### Typed storage access

The agreed public getters are:

```cpp
StorageInt get_storage_int(const Str& name) const;
StorageFloat get_storage_float(const Str& name) const;
StorageStr get_storage_str(const Str& name) const;
StorageBool get_storage_bool(const Str& name) const;
```

Return copies of the requested concrete storage. Require an exact logical type match. Never perform implicit conversion.

### Errors and exception safety

- Accessing a nonexistent column must throw an exception, e.g. `Column 'Age' does not exist`.
- Creating a duplicate column must throw an exception, e.g. `Column 'Age' already exists`.
- Requesting storage with an incompatible logical type must throw an exception.
- Prefer standard C++ exceptions for the MVP. Exact exception classes and message formatting are subject to approval.
- Validate preconditions before mutation. Failed operations must not leave the table in an inconsistent state. Aim for the strong exception guarantee for column addition, including allocation failures; discuss implementation trade-offs before choosing a strategy.

## 5. Code organization and conventions

- Public headers: `include/strata/`.
- Internal headers and implementation: `src/`.
- Demonstration programs: `examples/`.
- Use `.hpp` for headers and `.cpp` for source files.
- Use PascalCase for classes, enums, and type aliases.
- Use snake_case for functions and variables.
- Use explicit `this->` when accessing non-static data members inside member function bodies. Preserve the trailing underscore convention for private data members.
- Keep headers self-contained and use the existing include conventions.
- Keep public headers independent of private source-directory paths.
- Follow existing formatting and naming conventions.
- Do not add dependencies without approval.

## 6. Working modes

These are project workflow conventions, not built-in CLI permission modes.

### ANALYSIS

Inspect the repository and explain its current state. Do not modify files or run builds unless requested.

### REVIEW

Review code for correctness, architecture, memory safety, exception safety, readability, and consistency. Report findings with file and line references. Do not modify files.

### IMPLEMENTATION

Implement only the explicitly approved task. Keep changes focused. Explain significant design decisions and ask before expanding the scope.

### VALIDATION

Configure, build, and run relevant tests as requested. Report actual results. Do not change source code to fix failures without separate approval.

If the requested mode or scope is ambiguous, clarify before making changes.

## 7. Educational workflow

- The author writes substantial parts of the library independently, primarily in Zed.
- Prefer explanations, hints, and review for tasks intended as learning exercises.
- Do not implement an entire subsystem when only guidance or review was requested.
- Explain significant language mechanisms and design trade-offs.
- Distinguish confirmed facts, assumptions, and recommendations.
- Do not silently resolve unsettled architectural questions.

## 8. Safety and permissions

- Work within the repository and approved build locations.
- Do not access unrelated files, credentials, or personal data.
- Do not request unrestricted system access.
- Do not use `sudo`, install dependencies, modify system configuration, or access the network without separate approval.
- Do not perform destructive file operations without explicit approval.
- Do not commit, push, reset, clean, or rewrite Git history without explicit approval.
- Preserve existing user changes. Never revert unrelated modifications.
- Do not modify agent instructions or project documentation unless requested.

These instructions supplement, but do not replace, actual sandbox and approval settings.

## 9. Implementation and validation workflow

Before editing:

1. Inspect relevant source files and `git status`.
2. Identify the approved scope and affected files.
3. Report architectural conflicts and unresolved requirements.
4. Obtain approval for changes beyond the requested scope.

After editing:

1. Inspect the Git diff.
2. Build and test when authorized.
3. Report changed files, actual validation results, limitations, and unresolved issues.
4. Stop after completing the approved task.

Typical local build commands, subject to the actual CMake configuration:

```sh
cmake -S . -B build
cmake --build build
```

## 10. Current development priority

Focus on a working MVP rather than additional infrastructure:

1. Column creation and automatic length alignment.
2. Typed storage access.
3. Table inspection and display.
4. CSV reading and writing.
5. Basic selections and data modification.
6. Build validation and tests throughout development.

Position versus Index, index preservation, index resetting, deep copying, conversion policies, and detailed CSV semantics require further design. Do not invent final contracts for these features.

## 11. Source of truth

The current repository is the source of truth for implementation status. Approved architectural decisions define intended behavior. If these conflict, report the discrepancy and ask the author how to proceed. Do not treat unimplemented features as completed.
