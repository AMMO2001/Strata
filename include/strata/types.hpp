#pragma once

#include <cstdint>
#include <string>
#include <optional>
#include <vector>


namespace strata {

    // Primitive types
    using Int = std::int64_t;
    using Float = double;
    using Str = std::string;
    using Bool = bool;

    // Missing value
    inline constexpr std::nullopt_t Nothing = std::nullopt;

    // Storage types
    using StorageInt = std::vector<std::optional<Int>>;
    using StorageFloat = std::vector<std::optional<Float>>;
    using StorageStr = std::vector<std::optional<Str>>;
    using StorageBool = std::vector<std::optional<Bool>>;

    // Logical value type
    enum class ValueType {
        Int,
        Float,
        Str,
        Bool
    };

    enum class ErrorPolicy {
        Raise,
        Coerce
    };
}
