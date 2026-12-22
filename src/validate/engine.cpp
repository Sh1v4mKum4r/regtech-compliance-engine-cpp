#include "validate/engine.hpp"
#include "validate/checks.hpp"
#include "validate/totv.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <unordered_map>
#include <functional>

namespace regtech {

using CheckFn = std::function<std::optional<std::string>(const Transaction&, const Rule&)>;

static const std::unordered_map<std::string, CheckFn> CATEGORY_HANDLERS = {
    {"required_field", check_required},
    {"format", check_format},
    {"conditional", check_conditional},
    {"cross_field", check_cross_field},
};

ValidationResult validate_transaction(const Transaction& txn,
                                       const std::vector<Rule>& rules,
                                       std::unordered_set<std::string>& seen_ids) {
    std::vector<ValidationError> errors;

    // 1. Global Integrity Check: V46 (Uniqueness)
    std::string txn_id = trim(get_field(txn, "TransactionID"));
    if (!txn_id.empty()) {
        if (seen_ids.count(txn_id)) {
            errors.push_back({
                "V46",       // Formerly INT-001
                "integrity",
                "Critical",
                "Duplicate TransactionID detected (V46 Violation): " + txn_id,
                ""
            });
        } else {
            seen_ids.insert(txn_id);
        }
    }

    // 2. ToTV Determination
    int is_totv = check_totv_algorithm(txn);

    // 3. Rule-based Validation
    for (const auto& rule : rules) {
        auto it = CATEGORY_HANDLERS.find(rule.category);
        if (it == CATEGORY_HANDLERS.end()) continue;

        auto error_msg = it->second(txn, rule);
        if (error_msg.has_value()) {
            errors.push_back({
                rule.id,
                rule.category,
                rule.severity.empty() ? "Major" : rule.severity,
                error_msg.value(),
                ""
            });
        }
    }

    ValidationResult result;
    result.transaction = txn;
    result.status = errors.empty() ? "Valid" : "Invalid";
    result.totv = is_totv;
    result.error_count = static_cast<int>(errors.size());
    result.errors = std::move(errors);

    return result;
}

ValidationOutput run_validation(const std::vector<Transaction>& transactions,
                                 const std::vector<Rule>& rules) {
    auto start = std::chrono::high_resolution_clock::now();

    std::unordered_set<std::string> seen_ids;
    std::vector<ValidationResult> results;
    results.reserve(transactions.size());

    for (const auto& txn : transactions) {
        results.push_back(validate_transaction(txn, rules, seen_ids));
    }

    auto end = std::chrono::high_resolution_clock::now();
    double elapsed = std::chrono::duration<double>(end - start).count();

    // Compute summary
    ValidationSummary summary;
    summary.total_transactions = static_cast<int>(results.size());

    int valid_count = 0, invalid_count = 0, total_errors = 0, totv_count = 0;
    SeverityBreakdown sev{};

    for (const auto& r : results) {
        if (r.status == "Valid") valid_count++;
        else invalid_count++;
        total_errors += r.error_count;
        totv_count += r.totv;

        for (const auto& e : r.errors) {
            if (e.severity == "Critical") sev.critical++;
            else if (e.severity == "Major") sev.major++;
            else if (e.severity == "Minor") sev.minor++;
        }
    }

    summary.valid = valid_count;
    summary.invalid = invalid_count;
    summary.totv_count = totv_count;
    summary.validation_rate_pct = results.empty() ? 0.0 :
        std::round(static_cast<double>(valid_count) / results.size() * 1000.0) / 10.0;
    summary.total_errors = total_errors;
    summary.avg_errors_per_invalid = invalid_count == 0 ? 0.0 :
        std::round(static_cast<double>(total_errors) / invalid_count * 100.0) / 100.0;
    summary.processing_time_seconds = std::round(elapsed * 10000.0) / 10000.0;
    summary.severity_breakdown = sev;

    // Count error frequency by rule_id
    std::unordered_map<std::string, int> error_freq;
    for (const auto& r : results) {
        for (const auto& e : r.errors) {
            error_freq[e.rule_id]++;
        }
    }

    // Sort by count descending, take top 5
    std::vector<std::pair<std::string, int>> freq_vec(error_freq.begin(), error_freq.end());
    std::sort(freq_vec.begin(), freq_vec.end(),
              [](const auto& a, const auto& b) { return a.second > b.second; });

    int top_n = std::min(5, static_cast<int>(freq_vec.size()));
    for (int i = 0; i < top_n; i++) {
        summary.top_errors.push_back({freq_vec[i].first, freq_vec[i].second});
    }

    return {summary, std::move(results)};
}

} // namespace regtech
