#include "api/server.hpp"
#include "core/types.hpp"
#include "core/csv_io.hpp"
#include "core/yaml_io.hpp"
#include "core/json_io.hpp"
#include "validate/engine.hpp"
#include "explain/explainer.hpp"
#include "explain/templates.hpp"
#include "report/reporter.hpp"
#include <httplib.h>
#include <iostream>
#include <fstream>
#include <filesystem>
#include <random>
#include <sstream>
#include <iomanip>

namespace regtech {

namespace {

// Generate a UUID-like string for request IDs
std::string generate_request_id() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<uint32_t> dist;

    std::ostringstream ss;
    ss << std::hex << std::setfill('0');
    ss << std::setw(8) << dist(gen) << "-";
    ss << std::setw(4) << (dist(gen) & 0xFFFF) << "-";
    ss << std::setw(4) << ((dist(gen) & 0x0FFF) | 0x4000) << "-";
    ss << std::setw(4) << ((dist(gen) & 0x3FFF) | 0x8000) << "-";
    ss << std::setw(12) << (static_cast<uint64_t>(dist(gen)) << 16 | (dist(gen) & 0xFFFF));
    return ss.str();
}

} // anonymous namespace

void start_server(const ServerConfig& config) {
    httplib::Server svr;

    // Pre-load rules once
    std::vector<Rule> rules;
    try {
        rules = load_rules(config.rules_path);
    } catch (const std::exception& e) {
        std::cerr << "Failed to load rules: " << e.what() << "\n";
        return;
    }

    std::filesystem::create_directories(".tmp");

    // GET /health
    svr.Get("/health", [](const httplib::Request&, httplib::Response& res) {
        res.set_content(R"({"status":"active","service":"RegTech Engine"})",
                        "application/json");
    });

    // POST /validate
    svr.Post("/validate", [&rules](const httplib::Request& req, httplib::Response& res) {
        // Find the uploaded file
        if (!req.has_file("file")) {
            res.status = 400;
            res.set_content(R"({"error":"No file uploaded. Use multipart/form-data with field 'file'."})",
                            "application/json");
            return;
        }

        auto file = req.get_file_value("file");
        std::string request_id = generate_request_id();
        std::string input_path = ".tmp/" + request_id + "_input.csv";
        std::string report_path = ".tmp/" + request_id + "_report.xlsx";

        // Save uploaded CSV
        {
            std::ofstream ofs(input_path, std::ios::binary);
            ofs.write(file.content.data(), file.content.size());
        }

        try {
            // 1. Load and validate
            auto transactions = load_csv(input_path);
            auto output = run_validation(transactions, rules);

            // 2. Apply template explanations (direct, no subprocess)
            for (auto& r : output.results) {
                if (r.status == "Invalid") {
                    for (auto& e : r.errors) {
                        e.ai_explanation = get_template_explanation(e.rule_id);
                    }
                }
            }

            // 3. Serialize to JSON
            auto j = serialize_output(output.summary, output.results);
            j["report_download_url"] = "/download/" + request_id;

            // 4. Generate Excel report
            save_json(".tmp/" + request_id + "_explained.json", j);
            ReporterConfig rcfg;
            rcfg.input = ".tmp/" + request_id + "_explained.json";
            rcfg.output = report_path;
            generate_report(rcfg);

            res.set_content(j.dump(2), "application/json");
        } catch (const std::exception& e) {
            res.status = 500;
            ordered_json err;
            err["error"] = "Validation pipeline failed";
            err["details"] = e.what();
            res.set_content(err.dump(2), "application/json");
        }

        // Cleanup input
        std::filesystem::remove(input_path);
    });

    // GET /download/:request_id
    svr.Get(R"(/download/([a-f0-9\-]+))", [](const httplib::Request& req, httplib::Response& res) {
        std::string request_id = req.matches[1];
        std::string file_path = ".tmp/" + request_id + "_report.xlsx";

        if (!std::filesystem::exists(file_path)) {
            res.status = 404;
            res.set_content(R"({"error":"Report not found"})", "application/json");
            return;
        }

        std::ifstream ifs(file_path, std::ios::binary);
        std::string content((std::istreambuf_iterator<char>(ifs)),
                            std::istreambuf_iterator<char>());

        res.set_content(content,
            "application/vnd.openxmlformats-officedocument.spreadsheetml.sheet");
        res.set_header("Content-Disposition",
            "attachment; filename=\"Compliance_Audit_Report.xlsx\"");
    });

    std::cout << "RegTech Compliance Engine API\n";
    std::cout << "Listening on http://0.0.0.0:" << config.port << "\n";
    std::cout << "Endpoints:\n";
    std::cout << "  GET  /health\n";
    std::cout << "  POST /validate\n";
    std::cout << "  GET  /download/{request_id}\n";

    svr.listen("0.0.0.0", config.port);
}

} // namespace regtech
