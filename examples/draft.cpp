#include <strata/strata.hpp>


bool is_null(const strata::detail::Value& value) {
    return std::holds_alternative<std::monostate>(value);
}

strata::ValueType get_type(const strata::detail::Value& value) {
    if (std::holds_alternative<strata::Int>(value)) {
        return strata::ValueType::Int;
    }
    if (std::holds_alternative<double>(value)) {
        return strata::ValueType::Float;
    }
    if (std::holds_alternative<std::string>(value)) {
        return strata::ValueType::Str;
    }
    if (std::holds_alternative<bool>(value)) {
        return strata::ValueType::Bool;
    }
    throw std::invalid_argument("Cannot determine type of NULL");
}

bool matches_type(strata::ValueType expected, const strata::detail::Value& value) {
    if (is_null(value)) {
        return true;
    }
    return expected == get_type(value);
}
