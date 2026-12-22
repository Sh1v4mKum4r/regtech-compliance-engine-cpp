#include <gtest/gtest.h>
#include "core/types.hpp"
#include "validate/checks.hpp"
#include "validate/totv.hpp"
#include "validate/engine.hpp"
#include <unordered_set>

using namespace regtech;

// --- Utility Tests ---

TEST(TypesTest, TrimWhitespace) {
    EXPECT_EQ(trim("  hello  "), "hello");
    EXPECT_EQ(trim(""), "");
    EXPECT_EQ(trim("   "), "");
    EXPECT_EQ(trim("abc"), "abc");
    EXPECT_EQ(trim("\t\n"), "");
}

TEST(TypesTest, ParseNumber) {
    double val;
    EXPECT_TRUE(parse_number("42", val));
    EXPECT_DOUBLE_EQ(val, 42.0);

    EXPECT_TRUE(parse_number("3.14", val));
    EXPECT_DOUBLE_EQ(val, 3.14);

    EXPECT_TRUE(parse_number("-100.5", val));
    EXPECT_DOUBLE_EQ(val, -100.5);

    EXPECT_FALSE(parse_number("", val));
    EXPECT_FALSE(parse_number("abc", val));
    EXPECT_FALSE(parse_number("12abc", val));
}

TEST(TypesTest, IsValidDate) {
    EXPECT_TRUE(is_valid_date("2026-01-15"));
    EXPECT_TRUE(is_valid_date("2024-02-29")); // leap year
    EXPECT_FALSE(is_valid_date("2023-02-29")); // not leap year
    EXPECT_FALSE(is_valid_date("not-a-date"));
    EXPECT_FALSE(is_valid_date("2026-13-01")); // month 13
    EXPECT_FALSE(is_valid_date("2026-00-01")); // month 0
    EXPECT_FALSE(is_valid_date("2026-01-32")); // day 32
    EXPECT_FALSE(is_valid_date("20260115"));   // no dashes
    EXPECT_FALSE(is_valid_date(""));
}

// --- check_required Tests ---

TEST(CheckRequired, MissingField) {
    Transaction txn = {{"TransactionID", ""}};
    Rule rule;
    rule.field = "TransactionID";
    rule.message = "TransactionID is missing";

    auto result = check_required(txn, rule);
    EXPECT_TRUE(result.has_value());
    EXPECT_EQ(result.value(), "TransactionID is missing");
}

TEST(CheckRequired, PresentField) {
    Transaction txn = {{"TransactionID", "TXN-000001"}};
    Rule rule;
    rule.field = "TransactionID";
    rule.message = "TransactionID is missing";

    EXPECT_FALSE(check_required(txn, rule).has_value());
}

TEST(CheckRequired, WhitespaceOnly) {
    Transaction txn = {{"ISIN", "   "}};
    Rule rule;
    rule.field = "ISIN";
    rule.message = "ISIN is missing";

    EXPECT_TRUE(check_required(txn, rule).has_value());
}

// --- check_format Tests ---

TEST(CheckFormat, LengthEquals_Pass) {
    Transaction txn = {{"ISIN", "US1234567890"}};
    Rule rule;
    rule.field = "ISIN";
    rule.check = "length_equals";
    rule.value = 12;
    rule.message = "ISIN must be 12 chars";

    EXPECT_FALSE(check_format(txn, rule).has_value());
}

TEST(CheckFormat, LengthEquals_Fail) {
    Transaction txn = {{"ISIN", "US12345"}};
    Rule rule;
    rule.field = "ISIN";
    rule.check = "length_equals";
    rule.value = 12;
    rule.message = "ISIN must be 12 chars";

    EXPECT_TRUE(check_format(txn, rule).has_value());
}

TEST(CheckFormat, ValidDate_Pass) {
    Transaction txn = {{"TradeDate", "2026-01-15"}};
    Rule rule;
    rule.field = "TradeDate";
    rule.check = "valid_date";
    rule.message = "Invalid date";

    EXPECT_FALSE(check_format(txn, rule).has_value());
}

TEST(CheckFormat, ValidDate_Fail) {
    Transaction txn = {{"TradeDate", "not-a-date"}};
    Rule rule;
    rule.field = "TradeDate";
    rule.check = "valid_date";
    rule.message = "Invalid date";

    EXPECT_TRUE(check_format(txn, rule).has_value());
}

TEST(CheckFormat, GreaterThan_Pass) {
    Transaction txn = {{"Quantity", "100"}};
    Rule rule;
    rule.field = "Quantity";
    rule.check = "greater_than";
    rule.value = 0;
    rule.message = "Must be > 0";

    EXPECT_FALSE(check_format(txn, rule).has_value());
}

TEST(CheckFormat, GreaterThan_Fail) {
    Transaction txn = {{"Quantity", "-5"}};
    Rule rule;
    rule.field = "Quantity";
    rule.check = "greater_than";
    rule.value = 0;
    rule.message = "Must be > 0";

    EXPECT_TRUE(check_format(txn, rule).has_value());
}

TEST(CheckFormat, InSet_Pass) {
    Transaction txn = {{"BuySell", "Buy"}};
    Rule rule;
    rule.field = "BuySell";
    rule.check = "in_set";
    rule.value = std::vector<std::string>{"Buy", "Sell"};
    rule.message = "Must be Buy or Sell";

    EXPECT_FALSE(check_format(txn, rule).has_value());
}

TEST(CheckFormat, InSet_Fail) {
    Transaction txn = {{"BuySell", "Hold"}};
    Rule rule;
    rule.field = "BuySell";
    rule.check = "in_set";
    rule.value = std::vector<std::string>{"Buy", "Sell"};
    rule.message = "Must be Buy or Sell";

    EXPECT_TRUE(check_format(txn, rule).has_value());
}

TEST(CheckFormat, EmptyField_Skipped) {
    Transaction txn = {{"ISIN", ""}};
    Rule rule;
    rule.field = "ISIN";
    rule.check = "length_equals";
    rule.value = 12;
    rule.message = "ISIN must be 12 chars";

    EXPECT_FALSE(check_format(txn, rule).has_value());
}

// --- check_conditional Tests ---

TEST(CheckConditional, DerivativeNeedsMaturity_Fail) {
    Transaction txn = {{"InstrumentType", "Derivative"}, {"MaturityDate", ""}};
    Rule rule;
    rule.condition = {"InstrumentType", "Derivative"};
    rule.required_field = "MaturityDate";
    rule.message = "Derivative requires MaturityDate";

    EXPECT_TRUE(check_conditional(txn, rule).has_value());
}

TEST(CheckConditional, DerivativeHasMaturity_Pass) {
    Transaction txn = {{"InstrumentType", "Derivative"}, {"MaturityDate", "2027-01-01"}};
    Rule rule;
    rule.condition = {"InstrumentType", "Derivative"};
    rule.required_field = "MaturityDate";
    rule.message = "Derivative requires MaturityDate";

    EXPECT_FALSE(check_conditional(txn, rule).has_value());
}

TEST(CheckConditional, ConditionNotMet_Skip) {
    Transaction txn = {{"InstrumentType", "Equity"}, {"MaturityDate", ""}};
    Rule rule;
    rule.condition = {"InstrumentType", "Derivative"};
    rule.required_field = "MaturityDate";
    rule.message = "Derivative requires MaturityDate";

    EXPECT_FALSE(check_conditional(txn, rule).has_value());
}

TEST(CheckConditional, PopulatedCondition) {
    Transaction txn = {{"Venue", "XPAR"}, {"TVTIC", ""}};
    Rule rule;
    rule.condition = {"Venue", "POPULATED"};
    rule.required_field = "TVTIC";
    rule.message = "Venue requires TVTIC";

    EXPECT_TRUE(check_conditional(txn, rule).has_value());
}

// --- check_cross_field Tests ---

TEST(CheckCrossField, DateOrder_Pass) {
    Transaction txn = {{"TradeDate", "2026-01-10"}, {"ReportingDate", "2026-01-15"}};
    Rule rule;
    rule.check = "field_lte";
    rule.field_a = "TradeDate";
    rule.field_b = "ReportingDate";
    rule.message = "TradeDate must not be after ReportingDate";

    EXPECT_FALSE(check_cross_field(txn, rule).has_value());
}

TEST(CheckCrossField, DateOrder_Fail) {
    Transaction txn = {{"TradeDate", "2026-01-20"}, {"ReportingDate", "2026-01-15"}};
    Rule rule;
    rule.check = "field_lte";
    rule.field_a = "TradeDate";
    rule.field_b = "ReportingDate";
    rule.message = "TradeDate must not be after ReportingDate";

    EXPECT_TRUE(check_cross_field(txn, rule).has_value());
}

TEST(CheckCrossField, NotionalThreshold_Pass) {
    Transaction txn = {{"Price", "100.00"}, {"Quantity", "50"}};
    Rule rule;
    rule.check = "notional_threshold";
    rule.field_a = "Price";
    rule.field_b = "Quantity";
    rule.threshold = 10000000;
    rule.message = "Exceeds threshold";

    EXPECT_FALSE(check_cross_field(txn, rule).has_value());
}

TEST(CheckCrossField, NotionalThreshold_Fail) {
    Transaction txn = {{"Price", "25000.00"}, {"Quantity", "500"}};
    Rule rule;
    rule.check = "notional_threshold";
    rule.field_a = "Price";
    rule.field_b = "Quantity";
    rule.threshold = 10000000;
    rule.message = "Exceeds threshold";

    EXPECT_TRUE(check_cross_field(txn, rule).has_value());
}

TEST(CheckCrossField, MissingField_Skip) {
    Transaction txn = {{"TradeDate", "2026-01-10"}, {"ReportingDate", ""}};
    Rule rule;
    rule.check = "field_lte";
    rule.field_a = "TradeDate";
    rule.field_b = "ReportingDate";
    rule.message = "TradeDate must not be after ReportingDate";

    EXPECT_FALSE(check_cross_field(txn, rule).has_value());
}

// --- ToTV Tests ---

TEST(ToTV, VenuePopulated) {
    Transaction txn = {{"Venue", "XPAR"}, {"InstrumentType", "Equity"}, {"UnderlyingISIN", ""}};
    EXPECT_EQ(check_totv_algorithm(txn), 1);
}

TEST(ToTV, DerivativeWithUnderlying) {
    Transaction txn = {{"Venue", ""}, {"InstrumentType", "Derivative"}, {"UnderlyingISIN", "US1234567890"}};
    EXPECT_EQ(check_totv_algorithm(txn), 1);
}

TEST(ToTV, NoVenueNoDerivative) {
    Transaction txn = {{"Venue", ""}, {"InstrumentType", "Equity"}, {"UnderlyingISIN", ""}};
    EXPECT_EQ(check_totv_algorithm(txn), 0);
}

TEST(ToTV, DerivativeWithoutUnderlying) {
    Transaction txn = {{"Venue", ""}, {"InstrumentType", "Derivative"}, {"UnderlyingISIN", ""}};
    EXPECT_EQ(check_totv_algorithm(txn), 0);
}

// --- Duplicate Detection Tests ---

TEST(Engine, DuplicateDetection) {
    std::vector<Rule> rules; // empty rules, just testing duplicate logic
    std::unordered_set<std::string> seen;

    Transaction txn1 = {{"TransactionID", "TXN-000001"}};
    Transaction txn2 = {{"TransactionID", "TXN-000001"}};

    auto r1 = validate_transaction(txn1, rules, seen);
    EXPECT_EQ(r1.status, "Valid");

    auto r2 = validate_transaction(txn2, rules, seen);
    EXPECT_EQ(r2.status, "Invalid");
    EXPECT_EQ(r2.errors.size(), 1);
    EXPECT_EQ(r2.errors[0].rule_id, "V46");
    EXPECT_EQ(r2.errors[0].severity, "Critical");
}
