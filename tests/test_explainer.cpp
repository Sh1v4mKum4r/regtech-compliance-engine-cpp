#include <gtest/gtest.h>
#include "explain/templates.hpp"

using namespace regtech;

TEST(Templates, KnownRuleIds) {
    EXPECT_EQ(get_template_explanation("REQ-001"),
        "Regulatory Technical Standard (RTS 22) requires a unique Transaction Reference Number for all reportable trades.");

    EXPECT_EQ(get_template_explanation("FMT-001"),
        "Invalid ISIN format. Must be a 12-character alphanumeric code including a check digit (ISO 6166).");

    EXPECT_EQ(get_template_explanation("CND-001"),
        "Derivatives reporting requires a Maturity Date to define the contract lifespan.");

    EXPECT_EQ(get_template_explanation("XFD-003"),
        "Transaction exceeds the Large in Scale (LIS) pre-trade transparency waiver threshold (€10M). flagged for review.");

    EXPECT_EQ(get_template_explanation("INT-001"),
        "Duplicate Transaction Reference Number detected. RTS 22 requires strict uniqueness of transaction identifiers to prevent double reporting.");
}

TEST(Templates, UnknownRuleId) {
    EXPECT_EQ(get_template_explanation("UNKNOWN-999"),
        "Transaction failed validation rule check.");
}

TEST(Templates, AllTemplatesPresent) {
    // Verify all 22 expected templates exist
    std::vector<std::string> expected_ids = {
        "REQ-001", "REQ-002", "REQ-003", "REQ-004", "REQ-005",
        "REQ-006", "REQ-007", "REQ-008", "REQ-009",
        "FMT-001", "FMT-002", "FMT-003", "FMT-004", "FMT-005",
        "FMT-006", "FMT-007", "FMT-008", "FMT-009",
        "CND-001", "CND-002", "CND-003",
        "XFD-001", "XFD-002", "XFD-003",
        "INT-001",
    };

    for (const auto& id : expected_ids) {
        auto it = EXPLANATION_TEMPLATES.find(id);
        EXPECT_NE(it, EXPLANATION_TEMPLATES.end()) << "Missing template for " << id;
        EXPECT_FALSE(it->second.empty()) << "Empty template for " << id;
    }
}
