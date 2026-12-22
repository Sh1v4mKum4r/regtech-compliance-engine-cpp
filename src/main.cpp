#include <CLI/CLI.hpp>
#include <iostream>
#include <chrono>
#include <cstdlib>
#include <filesystem>

#include "core/types.hpp"
#include "core/csv_io.hpp"
#include "core/yaml_io.hpp"
#include "core/json_io.hpp"
#include "validate/engine.hpp"
#include "generate/generator.hpp"
#include "explain/explainer.hpp"
#include "report/reporter.hpp"
#include "api/server.hpp"

int main(int argc, char** argv) {
    CLI::App app{"RegTech Compliance Engine - MiFID II Transaction Validation"};
    app.require_subcommand(1);

    // --- generate subcommand ---
    auto* gen_cmd = app.add_subcommand("generate", "Generate synthetic MiFID II transaction data");
    regtech::GeneratorConfig gen_cfg;
    gen_cmd->add_option("--count", gen_cfg.count, "Number of transactions")->default_val(300);
    gen_cmd->add_option("--error-rate", gen_cfg.error_rate, "Fraction of invalid transactions")->default_val(0.10);
    gen_cmd->add_option("--output,-o", gen_cfg.output, "Output CSV path")->default_val(".tmp/transactions.csv");
    gen_cmd->add_option("--seed", gen_cfg.seed, "Random seed for reproducibility")->default_val(42);

    // --- validate subcommand ---
    auto* val_cmd = app.add_subcommand("validate", "Validate transactions against MiFID II rules");
    std::string val_input = ".tmp/transactions.csv";
    std::string val_rules = "rules.yaml";
    std::string val_output = ".tmp/validation_results.json";
    val_cmd->add_option("--input,-i", val_input, "Input CSV path")->default_val(".tmp/transactions.csv");
    val_cmd->add_option("--rules,-r", val_rules, "Rules YAML path")->default_val("rules.yaml");
    val_cmd->add_option("--output,-o", val_output, "Output JSON path")->default_val(".tmp/validation_results.json");

    // --- explain subcommand ---
    auto* exp_cmd = app.add_subcommand("explain", "Generate AI explanations for validation errors");
    regtech::ExplainerConfig exp_cfg;
    exp_cmd->add_option("--input,-i", exp_cfg.input, "Input JSON path")->default_val(".tmp/validation_results.json");
    exp_cmd->add_option("--output,-o", exp_cfg.output, "Output JSON path")->default_val(".tmp/validation_results_explained.json");
    exp_cmd->add_flag("--ai", exp_cfg.use_ai, "Use Gemini CLI for LLM explanations");

    // --- report subcommand ---
    auto* rpt_cmd = app.add_subcommand("report", "Generate Excel audit report");
    regtech::ReporterConfig rpt_cfg;
    rpt_cmd->add_option("--input,-i", rpt_cfg.input, "Input JSON path")->default_val(".tmp/validation_results_explained.json");
    rpt_cmd->add_option("--output,-o", rpt_cfg.output, "Output Excel path")->default_val(".tmp/mifid_validation_report.xlsx");

    // --- serve subcommand ---
    auto* srv_cmd = app.add_subcommand("serve", "Start REST API server");
    regtech::ServerConfig srv_cfg;
    srv_cmd->add_option("--port,-p", srv_cfg.port, "Port number")->default_val(8000);
    srv_cmd->add_option("--rules", srv_cfg.rules_path, "Rules YAML path")->default_val("rules.yaml");

    CLI11_PARSE(app, argc, argv);

    try {
        if (gen_cmd->parsed()) {
            regtech::generate_dataset(gen_cfg);

        } else if (val_cmd->parsed()) {
            // REGTECH_TIMING=1 prints a per-phase breakdown to stderr (used by bench/bench.sh).
            const bool timing = std::getenv("REGTECH_TIMING") != nullptr;
            auto t0 = std::chrono::steady_clock::now();
            auto lap = [&](const char* phase) {
                if (!timing) return;
                auto now = std::chrono::steady_clock::now();
                std::cerr << "  " << phase << ": "
                          << std::chrono::duration<double, std::milli>(now - t0).count() << " ms\n";
                t0 = now;
            };
            auto rules = regtech::load_rules(val_rules);
            lap("load rules");
            auto transactions = regtech::load_csv(val_input);
            lap("read CSV");
            auto output = regtech::run_validation(std::move(transactions), rules);
            lap("validate");
            std::filesystem::create_directories(
                std::filesystem::path(val_output).parent_path());
            regtech::write_validation_json(val_output, output.summary, output.results);
            lap("write JSON");

            const auto& s = output.summary;
            std::cout << "Validated " << s.total_transactions
                      << " transactions in " << s.processing_time_seconds << "s\n";
            std::cout << "  Valid:   " << s.valid << " (" << s.validation_rate_pct << "%)\n";
            std::cout << "  Invalid: " << s.invalid << "\n";
            std::cout << "  ToTV:    " << s.totv_count << "\n";
            std::cout << "  Errors:  Critical=" << s.severity_breakdown.critical
                      << ", Major=" << s.severity_breakdown.major
                      << ", Minor=" << s.severity_breakdown.minor << "\n";
            std::cout << "Output: " << val_output << "\n";

        } else if (exp_cmd->parsed()) {
            regtech::run_explainer(exp_cfg);

        } else if (rpt_cmd->parsed()) {
            regtech::generate_report(rpt_cfg);

        } else if (srv_cmd->parsed()) {
            regtech::start_server(srv_cfg);
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
