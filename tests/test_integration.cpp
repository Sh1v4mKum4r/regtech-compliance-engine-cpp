#include <gtest/gtest.h>
#include "core/types.hpp"
#include "core/csv_io.hpp"
#include "core/yaml_io.hpp"
#include "core/json_io.hpp"
#include "validate/engine.hpp"
#include "generate/generator.hpp"
#include <filesystem>

using namespace regtech;

class IntegrationTest : public ::testing::Test {
protected:
    void SetUp() override {
        csv_path_ = "/tmp/regtech_integration_test.csv";
        json_path_ = "/tmp/regtech_integration_test.json";

        // Find rules.yaml - check build dir first, then source dir
        if (std::filesystem::exists("rules.yaml")) {
            rules_path_ = "rules.yaml";
        } else if (std::filesystem::exists("../rules.yaml")) {
            rules_path_ = "../rules.yaml";
        } else {
            GTEST_SKIP() << "rules.yaml not found";
        }
    }

    void TearDown() override {
        std::filesystem::remove(csv_path_);
        std::filesystem::remove(json_path_);
    }

    std::string csv_path_;
    std::string json_path_;
    std::string rules_path_;
};

TEST_F(IntegrationTest, GenerateAndValidate) {
    // Generate dataset
    GeneratorConfig gen_cfg;
    gen_cfg.count = 100;
    gen_cfg.error_rate = 0.15;
    gen_cfg.output = csv_path_;
    gen_cfg.seed = 42;
    generate_dataset(gen_cfg);

    // Load and validate
    auto rules = load_rules(rules_path_);
    auto transactions = load_csv(csv_path_);
    ASSERT_EQ(transactions.size(), 100);

    auto output = run_validation(transactions, rules);

    // Verify summary
    EXPECT_EQ(output.summary.total_transactions, 100);
    EXPECT_EQ(output.summary.valid + output.summary.invalid, 100);
    EXPECT_GT(output.summary.invalid, 0);
    EXPECT_GT(output.summary.total_errors, 0);

    // Verify severity breakdown adds up
    int sev_total = output.summary.severity_breakdown.critical +
                    output.summary.severity_breakdown.major +
                    output.summary.severity_breakdown.minor;
    EXPECT_EQ(sev_total, output.summary.total_errors);

    // Verify each result has consistent fields
    for (const auto& r : output.results) {
        EXPECT_TRUE(r.status == "Valid" || r.status == "Invalid");
        EXPECT_EQ(r.error_count, static_cast<int>(r.errors.size()));

        if (r.status == "Valid") {
            EXPECT_EQ(r.errors.size(), 0);
        } else {
            EXPECT_GT(r.errors.size(), 0);
        }
    }
}

TEST_F(IntegrationTest, JsonRoundTrip) {
    // Generate and validate
    GeneratorConfig gen_cfg;
    gen_cfg.count = 20;
    gen_cfg.error_rate = 0.10;
    gen_cfg.output = csv_path_;
    gen_cfg.seed = 42;
    generate_dataset(gen_cfg);

    auto rules = load_rules(rules_path_);
    auto transactions = load_csv(csv_path_);
    auto output = run_validation(transactions, rules);

    // Serialize to JSON
    auto j = serialize_output(output.summary, output.results);
    save_json(json_path_, j);

    // Reload and verify
    auto loaded = load_validation_json(json_path_);
    EXPECT_EQ(loaded.results.size(), output.results.size());

    for (size_t i = 0; i < loaded.results.size(); i++) {
        EXPECT_EQ(loaded.results[i].status, output.results[i].status);
        EXPECT_EQ(loaded.results[i].error_count, output.results[i].error_count);
        EXPECT_EQ(loaded.results[i].totv, output.results[i].totv);
    }
}

TEST_F(IntegrationTest, CleanDataHasNoErrors) {
    // Generate clean data
    GeneratorConfig gen_cfg;
    gen_cfg.count = 50;
    gen_cfg.error_rate = 0.0; // no errors
    gen_cfg.output = csv_path_;
    gen_cfg.seed = 42;
    generate_dataset(gen_cfg);

    auto rules = load_rules(rules_path_);
    auto transactions = load_csv(csv_path_);
    auto output = run_validation(transactions, rules);

    EXPECT_EQ(output.summary.valid, 50);
    EXPECT_EQ(output.summary.invalid, 0);
    EXPECT_EQ(output.summary.total_errors, 0);
}

TEST_F(IntegrationTest, TopErrorsLimitedToFive) {
    GeneratorConfig gen_cfg;
    gen_cfg.count = 500;
    gen_cfg.error_rate = 0.30;
    gen_cfg.output = csv_path_;
    gen_cfg.seed = 42;
    generate_dataset(gen_cfg);

    auto rules = load_rules(rules_path_);
    auto transactions = load_csv(csv_path_);
    auto output = run_validation(transactions, rules);

    EXPECT_LE(output.summary.top_errors.size(), 5);

    // Verify top_errors are sorted descending
    for (size_t i = 1; i < output.summary.top_errors.size(); i++) {
        EXPECT_GE(output.summary.top_errors[i-1].count,
                   output.summary.top_errors[i].count);
    }
}
