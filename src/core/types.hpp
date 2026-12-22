#pragma once

#include <string>
#include <string_view>
#include <vector>
#include <unordered_map>
#include <variant>

namespace regtech {

// CSV field names in canonical order
inline const std::vector<std::string> FIELD_NAMES = {
    "TransactionID", "ReportingDate", "TradeDate", "InstrumentType",
    "ISIN", "InstrumentName", "BuySell", "Quantity", "Price",
    "Currency", "Venue", "ClientID", "CounterpartyID",
    "MaturityDate", "UnderlyingISIN", "TVTIC"
};

// Transaction as an ordered map of field name -> value (all strings, like Python's csv.DictReader)
using Transaction = std::unordered_map<std::string, std::string>;

// Rule value can be int, double, or list of strings
using RuleValue = std::variant<std::monostate, int, double, std::vector<std::string>>;

struct Condition {
    std::string field;
    std::string equals;
};

struct Rule {
    std::string id;
    std::string category;
    std::string severity;
    std::string field;
    std::string message;
    std::string check;
    RuleValue value;
    Condition condition;
    std::string required_field;
    std::string field_a;
    std::string field_b;
    double threshold = 0.0;
};

struct ValidationError {
    std::string rule_id;
    std::string category;
    std::string severity;
    std::string message;
    std::string ai_explanation;
};

struct ValidationResult {
    Transaction transaction;
    std::string status; // "Valid" or "Invalid"
    int totv = 0;
    int error_count = 0;
    std::vector<ValidationError> errors;
};

struct TopError {
    std::string rule_id;
    int count;
};

struct SeverityBreakdown {
    int critical = 0;
    int major = 0;
    int minor = 0;
};

struct ValidationSummary {
    int total_transactions = 0;
    int valid = 0;
    int invalid = 0;
    int totv_count = 0;
    double validation_rate_pct = 0.0;
    int total_errors = 0;
    double avg_errors_per_invalid = 0.0;
    double processing_time_seconds = 0.0;
    SeverityBreakdown severity_breakdown;
    std::vector<TopError> top_errors;
};

// Helper to get a field from a transaction, returning empty string if missing
// (returns a reference, so hot validation loops don't copy every field)
inline const std::string& get_field(const Transaction& txn, const std::string& name) {
    static const std::string empty;
    auto it = txn.find(name);
    return it != txn.end() ? it->second : empty;
}

// Trim whitespace
std::string trim(const std::string& s);

// Trim whitespace without allocating (view into the original string)
std::string_view trim_view(std::string_view s);

// Parse a string to double, returns false if invalid
bool parse_number(const std::string& s, double& out);

// Check if a string is a valid YYYY-MM-DD date
bool is_valid_date(std::string_view s);

} // namespace regtech
