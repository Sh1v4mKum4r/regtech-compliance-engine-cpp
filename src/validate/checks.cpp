#include "validate/checks.hpp"
#include <cmath>
#include <algorithm>

namespace regtech {

std::optional<std::string> check_required(const Transaction& txn, const Rule& rule) {
    std::string_view value = trim_view(get_field(txn, rule.field));
    if (value.empty()) {
        return rule.message;
    }
    return std::nullopt;
}

std::optional<std::string> check_format(const Transaction& txn, const Rule& rule) {
    std::string_view value = trim_view(get_field(txn, rule.field));

    // Skip format checks on empty fields (caught by required rules)
    if (value.empty()) {
        return std::nullopt;
    }

    if (rule.check == "length_equals") {
        if (std::holds_alternative<int>(rule.value)) {
            int expected = std::get<int>(rule.value);
            if (static_cast<int>(value.size()) != expected) {
                return rule.message;
            }
        }
    } else if (rule.check == "valid_date") {
        if (!is_valid_date(value)) {
            return rule.message;
        }
    } else if (rule.check == "greater_than") {
        double num;
        if (!parse_number(std::string(value), num)) {
            return rule.message;
        }
        double threshold = 0.0;
        if (std::holds_alternative<int>(rule.value)) {
            threshold = static_cast<double>(std::get<int>(rule.value));
        } else if (std::holds_alternative<double>(rule.value)) {
            threshold = std::get<double>(rule.value);
        }
        if (num <= threshold) {
            return rule.message;
        }
    } else if (rule.check == "in_set") {
        if (std::holds_alternative<std::vector<std::string>>(rule.value)) {
            const auto& allowed = std::get<std::vector<std::string>>(rule.value);
            if (std::find(allowed.begin(), allowed.end(), value) == allowed.end()) {
                return rule.message;
            }
        }
    }

    return std::nullopt;
}

std::optional<std::string> check_conditional(const Transaction& txn, const Rule& rule) {
    std::string_view cond_value = trim_view(get_field(txn, rule.condition.field));

    bool condition_met = false;

    // Handle special "POPULATED" check for V44
    if (rule.condition.equals == "POPULATED") {
        condition_met = !cond_value.empty();
    } else {
        condition_met = (cond_value == rule.condition.equals);
    }

    if (!condition_met) {
        return std::nullopt; // condition not met, rule doesn't apply
    }

    std::string_view req_value = trim_view(get_field(txn, rule.required_field));
    if (req_value.empty()) {
        return rule.message;
    }

    return std::nullopt;
}

std::optional<std::string> check_cross_field(const Transaction& txn, const Rule& rule) {
    if (rule.check == "field_lte") {
        std::string_view val_a = trim_view(get_field(txn, rule.field_a));
        std::string_view val_b = trim_view(get_field(txn, rule.field_b));

        if (val_a.empty() || val_b.empty()) {
            return std::nullopt; // can't compare if either is missing
        }
        if (!is_valid_date(val_a) || !is_valid_date(val_b)) {
            return std::nullopt; // format errors caught elsewhere
        }
        // YYYY-MM-DD strings sort chronologically
        if (val_a > val_b) {
            return rule.message;
        }
    } else if (rule.check == "notional_threshold") {
        double price, qty;
        if (!parse_number(get_field(txn, rule.field_a), price)) {
            return std::nullopt;
        }
        if (!parse_number(get_field(txn, rule.field_b), qty)) {
            return std::nullopt;
        }
        if (std::abs(price * qty) > rule.threshold) {
            return rule.message;
        }
    }

    return std::nullopt;
}

} // namespace regtech
