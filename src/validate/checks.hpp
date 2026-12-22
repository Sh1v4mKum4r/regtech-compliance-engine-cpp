#pragma once

#include "core/types.hpp"
#include <optional>
#include <string>

namespace regtech {

// Check functions - return error message if rule violated, nullopt if passed
std::optional<std::string> check_required(const Transaction& txn, const Rule& rule);
std::optional<std::string> check_format(const Transaction& txn, const Rule& rule);
std::optional<std::string> check_conditional(const Transaction& txn, const Rule& rule);
std::optional<std::string> check_cross_field(const Transaction& txn, const Rule& rule);

} // namespace regtech
