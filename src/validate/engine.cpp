#include "validate/engine.hpp"
#include "validate/checks.hpp"
#include "validate/totv.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <unordered_map>
#include <functional>

namespace regtech {

using CheckFn = std::optional<std::string> (*)(const Transaction&, const Rule&);

static const std::unordered_map<std::string, CheckFn> CATEGORY_HANDLERS = {
    {"required_field", check_required},
    {"format", check_format},
    {"conditional", check_conditional},
    {"cross_field", check_cross_field},
};

// Resolve each rule's handler once per run instead of once per transaction.
static std::vector<CheckFn> resolve_handlers(const std::vector<Rule>& rules) {
    std::vector<CheckFn> handlers;
    handlers.reserve(rules.size());
    for (const auto& rule : rules) {
        auto it = CATEGORY_HANDLERS.find(rule.category);
        handlers.push_back(it == CATEGORY_HANDLERS.end() ? nullptr : it->second);
    }
    return handlers;
}

static std::vector<ValidationError> check_transaction(const Transaction& txn,
                                                      const std::vector<Rule>& rules,
                                                      const std::vector<CheckFn>& handlers,
                                                      std::unordered_set<std::string>& seen_ids,
                                                      int& is_totv) {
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
    is_totv = check_totv_algorithm(txn);

    // 3. Rule-based Validation
    for (size_t r = 0; r < rules.size(); ++r) {
        if (!handlers[r]) continue;
        const auto& rule = rules[r];
        auto error_msg = handlers[r](txn, rule);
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

    return errors;
}

static ValidationResult make_result(Transaction txn, std::vector<ValidationError> errors, int is_totv) {
    ValidationResult result;
    result.transaction = std::move(txn);
    result.status = errors.empty() ? "Valid" : "Invalid";
    result.totv = is_totv;
    result.error_count = static_cast<int>(errors.size());
    result.errors = std::move(errors);
    return result;
}

ValidationResult validate_transaction(const Transaction& txn,
                                       const std::vector<Rule>& rules,
                                       std::unordered_set<std::string>& seen_ids) {
    int is_totv = 0;
    auto errors = check_transaction(txn, rules, resolve_handlers(rules), seen_ids, is_totv);
    return make_result(txn, std::move(errors), is_totv);
}

static ValidationOutput run_validation_impl(std::vector<Transaction>& transactions,
                                            const std::vector<Rule>& rules, bool consume);

ValidationOutput run_validation(const std::vector<Transaction>& transactions,
                                 const std::vector<Rule>& rules) {
    return run_validation_impl(const_cast<std::vector<Transaction>&>(transactions), rules, false);
}

ValidationOutput run_validation(std::vector<Transaction>&& transactions,
                                 const std::vector<Rule>& rules) {
    return run_validation_impl(transactions, rules, true);
}

// consume=true moves each transaction into its result instead of copying it (the input is left empty).
static ValidationOutput run_validation_impl(std::vector<Transaction>& transactions,
                                            const std::vector<Rule>& rules, bool consume) {
    auto start = std::chrono::high_resolution_clock::now();

    const auto handlers = resolve_handlers(rules);
    std::unordered_set<std::string> seen_ids;
    seen_ids.reserve(transactions.size());
    std::vector<ValidationResult> results;
    results.reserve(transactions.size());

    for (auto& txn : transactions) {
        int is_totv = 0;
        auto errors = check_transaction(txn, rules, handlers, seen_ids, is_totv);
        results.push_back(consume ? make_result(std::move(txn), std::move(errors), is_totv)
                                  : make_result(txn, std::move(errors), is_totv));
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
