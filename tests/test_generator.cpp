#include <gtest/gtest.h>
#include "core/types.hpp"
#include "core/csv_io.hpp"
#include "generate/generator.hpp"
#include <filesystem>
#include <regex>

using namespace regtech;

TEST(Generator, ProducesCorrectCount) {
    GeneratorConfig cfg;
    cfg.count = 50;
    cfg.error_rate = 0.10;
    cfg.output = "/tmp/regtech_test_gen.csv";
    cfg.seed = 42;

    generate_dataset(cfg);

    auto transactions = load_csv(cfg.output);
    EXPECT_EQ(transactions.size(), 50);

    std::filesystem::remove(cfg.output);
}

TEST(Generator, ISINFormat) {
    GeneratorConfig cfg;
    cfg.count = 20;
    cfg.error_rate = 0.0; // no errors
    cfg.output = "/tmp/regtech_test_isin.csv";
    cfg.seed = 42;

    generate_dataset(cfg);
    auto transactions = load_csv(cfg.output);

    std::regex isin_pattern("[A-Z]{2}[A-Z0-9]{9}[0-9]");
    for (const auto& txn : transactions) {
        std::string isin = get_field(txn, "ISIN");
        EXPECT_TRUE(std::regex_match(isin, isin_pattern))
            << "Invalid ISIN: " << isin;
    }

    std::filesystem::remove(cfg.output);
}

TEST(Generator, ErrorInjection) {
    GeneratorConfig cfg;
    cfg.count = 100;
    cfg.error_rate = 0.20;
    cfg.output = "/tmp/regtech_test_errors.csv";
    cfg.seed = 123;

    generate_dataset(cfg);
    auto transactions = load_csv(cfg.output);

    // We can't check exact error count because duplicates are injected separately,
    // but we should have some transactions with issues
    int suspicious = 0;
    for (const auto& txn : transactions) {
        std::string txn_id = get_field(txn, "TransactionID");
        std::string isin = get_field(txn, "ISIN");
        std::string trade_date = get_field(txn, "TradeDate");

        if (txn_id.empty() || isin.size() != 12 || trade_date == "not-a-date") {
            suspicious++;
        }
    }

    EXPECT_GT(suspicious, 0) << "Expected some error-injected transactions";

    std::filesystem::remove(cfg.output);
}

TEST(Generator, SeedReproducibility) {
    auto generate_and_load = [](int seed) {
        GeneratorConfig cfg;
        cfg.count = 10;
        cfg.error_rate = 0.0;
        cfg.output = "/tmp/regtech_test_seed_" + std::to_string(seed) + ".csv";
        cfg.seed = seed;

        generate_dataset(cfg);
        auto txns = load_csv(cfg.output);
        std::filesystem::remove(cfg.output);
        return txns;
    };

    auto txns1 = generate_and_load(42);
    auto txns2 = generate_and_load(42);

    ASSERT_EQ(txns1.size(), txns2.size());
    for (size_t i = 0; i < txns1.size(); i++) {
        EXPECT_EQ(get_field(txns1[i], "TransactionID"),
                  get_field(txns2[i], "TransactionID"));
        EXPECT_EQ(get_field(txns1[i], "ISIN"),
                  get_field(txns2[i], "ISIN"));
    }
}

TEST(Generator, AllInstrumentTypes) {
    GeneratorConfig cfg;
    cfg.count = 200;
    cfg.error_rate = 0.0;
    cfg.output = "/tmp/regtech_test_types.csv";
    cfg.seed = 42;

    generate_dataset(cfg);
    auto transactions = load_csv(cfg.output);

    bool has_equity = false, has_bond = false, has_derivative = false;
    for (const auto& txn : transactions) {
        std::string itype = get_field(txn, "InstrumentType");
        if (itype == "Equity") has_equity = true;
        else if (itype == "Bond") has_bond = true;
        else if (itype == "Derivative") has_derivative = true;
    }

    EXPECT_TRUE(has_equity);
    EXPECT_TRUE(has_bond);
    EXPECT_TRUE(has_derivative);

    std::filesystem::remove(cfg.output);
}
