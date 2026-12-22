#pragma once

#include <string>
#include <unordered_map>

namespace regtech {

// 22-entry regulatory explanation template map
inline const std::unordered_map<std::string, std::string> EXPLANATION_TEMPLATES = {
    // Category A: Required Fields
    {"REQ-001", "Regulatory Technical Standard (RTS 22) requires a unique Transaction Reference Number for all reportable trades."},
    {"REQ-002", "Trade Date is a mandatory field under Article 26 of MiFIR to establish the timing of the transaction."},
    {"REQ-003", "Instrument classification is missing. Valid classification (Equity/Bond/Derivative) is required for transparency reporting."},
    {"REQ-004", "ISIN (ISO 6166) is the mandatory identifier for financial instruments admitted to trading."},
    {"REQ-005", "Buy/Sell indicator is required to determine the direction of the trade and net position."},
    {"REQ-006", "Quantity is essential for calculating the turnover and volume of the transaction."},
    {"REQ-007", "Price information is missing. Execution price must be reported to monitor best execution and market abuse."},
    {"REQ-008", "Currency code (ISO 4217) is required to interpret price and value data correctly."},
    {"REQ-009", "Client identification (LEI or National ID) is mandatory to identify the beneficiary of the transaction."},

    // Category B: Format/Values
    {"FMT-001", "Invalid ISIN format. Must be a 12-character alphanumeric code including a check digit (ISO 6166)."},
    {"FMT-002", "Trade Date format invalid. Must adhere to ISO 8601 (YYYY-MM-DD) standards."},
    {"FMT-003", "Quantity must be a positive numerical value representing the volume of the trade."},
    {"FMT-004", "Price must be a positive value. Negative prices are only permitted for specific derivative classes not applicable here."},
    {"FMT-005", "Currency must be a valid 3-character ISO 4217 code."},
    {"FMT-006", "Buy/Sell indicator must be strictly 'Buy' or 'Sell' as per RTS 22 field standards."},
    {"FMT-007", "Instrument Type must match one of the defined regulatory categories (Equity, Bond, Derivative)."},
    {"FMT-008", "Reporting Date format invalid. Must adhere to ISO 8601 standards."},
    {"FMT-009", "Maturity Date format invalid. Must adhere to ISO 8601 standards."},

    // Category C: Conditional
    {"CND-001", "Derivatives reporting requires a Maturity Date to define the contract lifespan."},
    {"CND-002", "Derivatives based on an underlying instrument must report the Underlying ISIN."},
    {"CND-003", "Fixed income instruments (Bonds) require a Maturity Date."},

    // Category D: Cross-field
    {"XFD-001", "Trade Date cannot be later than the Reporting Date. Future-dated trades cannot be reported before they occur."},
    {"XFD-002", "Trade Date cannot exceed the instrument's Maturity Date."},
    {"XFD-003", "Transaction exceeds the Large in Scale (LIS) pre-trade transparency waiver threshold (€10M). flagged for review."},

    // Category E: Integrity
    {"INT-001", "Duplicate Transaction Reference Number detected. RTS 22 requires strict uniqueness of transaction identifiers to prevent double reporting."},
};

// Default fallback explanation
inline const std::string DEFAULT_EXPLANATION = "Transaction failed validation rule check.";

// Get template explanation for a rule ID
inline std::string get_template_explanation(const std::string& rule_id) {
    auto it = EXPLANATION_TEMPLATES.find(rule_id);
    if (it != EXPLANATION_TEMPLATES.end()) return it->second;
    return DEFAULT_EXPLANATION;
}

} // namespace regtech
