#pragma once

#include "core/types.hpp"
#include <string>
#include <vector>
#include <unordered_set>

namespace regtech {

// Validate a single transaction against all rules + global integrity checks
ValidationResult validate_transaction(const Transaction& txn,
                                       const std::vector<Rule>& rules,
                                       std::unordered_set<std::string>& seen_ids);

// Run the full validation pipeline: validate all transactions, compute summary
struct ValidationOutput {
    ValidationSummary summary;
    std::vector<ValidationResult> results;
};

ValidationOutput run_validation(const std::vector<Transaction>& transactions,
                                 const std::vector<Rule>& rules);

// Same, but moves each transaction into its result instead of copying (the input is consumed).
ValidationOutput run_validation(std::vector<Transaction>&& transactions,
                                 const std::vector<Rule>& rules);

} // namespace regtech
