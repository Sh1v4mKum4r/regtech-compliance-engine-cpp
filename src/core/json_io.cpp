#include "core/json_io.hpp"
#include <fstream>
#include <stdexcept>
#include <filesystem>

namespace regtech {

ordered_json serialize_output(const ValidationSummary& summary,
                              const std::vector<ValidationResult>& results) {
    ordered_json j;

    // Summary
    ordered_json s;
    s["total_transactions"] = summary.total_transactions;
    s["valid"] = summary.valid;
    s["invalid"] = summary.invalid;
    s["totv_count"] = summary.totv_count;
    s["validation_rate_pct"] = summary.validation_rate_pct;
    s["total_errors"] = summary.total_errors;
    s["avg_errors_per_invalid"] = summary.avg_errors_per_invalid;
    s["processing_time_seconds"] = summary.processing_time_seconds;

    ordered_json sev;
    sev["Critical"] = summary.severity_breakdown.critical;
    sev["Major"] = summary.severity_breakdown.major;
    sev["Minor"] = summary.severity_breakdown.minor;
    s["severity_breakdown"] = sev;

    ordered_json top_arr = ordered_json::array();
    for (const auto& te : summary.top_errors) {
        ordered_json e;
        e["rule_id"] = te.rule_id;
        e["count"] = te.count;
        top_arr.push_back(e);
    }
    s["top_errors"] = top_arr;
    j["summary"] = s;

    // Results
    ordered_json results_arr = ordered_json::array();
    for (const auto& r : results) {
        ordered_json rj;

        // Transaction - preserve field order
        ordered_json txn;
        for (const auto& fname : FIELD_NAMES) {
            auto it = r.transaction.find(fname);
            if (it != r.transaction.end()) {
                txn[fname] = it->second;
            } else {
                txn[fname] = "";
            }
        }
        rj["transaction"] = txn;
        rj["status"] = r.status;
        rj["totv"] = r.totv;
        rj["error_count"] = r.error_count;

        ordered_json errs = ordered_json::array();
        for (const auto& e : r.errors) {
            ordered_json ej;
            ej["rule_id"] = e.rule_id;
            ej["category"] = e.category;
            ej["severity"] = e.severity;
            ej["message"] = e.message;
            if (!e.ai_explanation.empty()) {
                ej["ai_explanation"] = e.ai_explanation;
            }
            errs.push_back(ej);
        }
        rj["errors"] = errs;
        results_arr.push_back(rj);
    }
    j["results"] = results_arr;

    return j;
}

LoadedData load_validation_json(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open JSON file: " + path);
    }

    LoadedData data;
    data.raw = ordered_json::parse(file);

    data.summary_json = data.raw["summary"];

    for (const auto& rj : data.raw["results"]) {
        ValidationResult r;

        // Load transaction fields
        if (rj.contains("transaction")) {
            for (auto& [key, val] : rj["transaction"].items()) {
                if (val.is_string()) {
                    r.transaction[key] = val.get<std::string>();
                } else if (val.is_number_integer()) {
                    r.transaction[key] = std::to_string(val.get<int64_t>());
                } else if (val.is_number_float()) {
                    r.transaction[key] = std::to_string(val.get<double>());
                } else {
                    r.transaction[key] = val.dump();
                }
            }
        }

        r.status = rj.value("status", "");
        r.totv = rj.value("totv", 0);
        r.error_count = rj.value("error_count", 0);

        if (rj.contains("errors")) {
            for (const auto& ej : rj["errors"]) {
                ValidationError e;
                e.rule_id = ej.value("rule_id", "");
                e.category = ej.value("category", "");
                e.severity = ej.value("severity", "Major");
                e.message = ej.value("message", "");
                e.ai_explanation = ej.value("ai_explanation", "");
                r.errors.push_back(std::move(e));
            }
        }

        data.results.push_back(std::move(r));
    }

    return data;
}

void save_json(const std::string& path, const ordered_json& j) {
    // Create parent directories if needed
    std::filesystem::path p(path);
    if (p.has_parent_path()) {
        std::filesystem::create_directories(p.parent_path());
    }

    std::ofstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open JSON file for writing: " + path);
    }
    file << j.dump(2) << '\n';
}

namespace {

// Append `v` as a JSON string literal, escaped exactly like nlohmann::json::dump()
// (ensure_ascii=false): ", \ and control characters escaped, everything else verbatim.
// Strings containing non-ASCII bytes go through nlohmann itself so its UTF-8 handling
// is reproduced exactly.
void append_json_string(std::string& out, const std::string& v) {
    for (unsigned char ch : v) {
        if (ch >= 0x80) {
            out += ordered_json(v).dump();
            return;
        }
    }
    out += '"';
    for (unsigned char ch : v) {
        switch (ch) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (ch < 0x20) {
                    static const char* hex = "0123456789abcdef";
                    out += "\\u00";
                    out += hex[ch >> 4];
                    out += hex[ch & 0xF];
                } else {
                    out += static_cast<char>(ch);
                }
        }
    }
    out += '"';
}

void append_field(std::string& out, const char* indent, const char* key, const std::string& value, bool comma) {
    out += indent;
    out += '"';
    out += key;
    out += "\": ";
    append_json_string(out, value);
    if (comma) out += ',';
    out += '\n';
}

} // namespace

void write_validation_json(const std::string& path, const ValidationSummary& summary,
                           const std::vector<ValidationResult>& results) {
    // The summary is small: reuse nlohmann so number formatting is identical, re-indented one level.
    ordered_json s = serialize_output(summary, {})["summary"];
    std::string summary_text = s.dump(2);
    std::string out;
    out.reserve(256 + results.size() * 720);
    out += "{\n  \"summary\": ";
    for (char ch : summary_text) {
        out += ch;
        if (ch == '\n') out += "  ";
    }

    // The results are streamed straight into the buffer instead of building a DOM and dumping it.
    if (results.empty()) {
        out += ",\n  \"results\": []\n}";
    } else {
        out += ",\n  \"results\": [\n";
        static const std::string empty;
        for (size_t i = 0; i < results.size(); ++i) {
            const auto& r = results[i];
            out += "    {\n      \"transaction\": {\n";
            for (size_t f = 0; f < FIELD_NAMES.size(); ++f) {
                auto it = r.transaction.find(FIELD_NAMES[f]);
                append_field(out, "        ", FIELD_NAMES[f].c_str(),
                             it != r.transaction.end() ? it->second : empty, f + 1 < FIELD_NAMES.size());
            }
            out += "      },\n";
            append_field(out, "      ", "status", r.status, true);
            out += "      \"totv\": " + std::to_string(r.totv) + ",\n";
            out += "      \"error_count\": " + std::to_string(r.error_count) + ",\n";
            if (r.errors.empty()) {
                out += "      \"errors\": []\n";
            } else {
                out += "      \"errors\": [\n";
                for (size_t k = 0; k < r.errors.size(); ++k) {
                    const auto& e = r.errors[k];
                    const bool ai = !e.ai_explanation.empty();
                    out += "        {\n";
                    append_field(out, "          ", "rule_id", e.rule_id, true);
                    append_field(out, "          ", "category", e.category, true);
                    append_field(out, "          ", "severity", e.severity, true);
                    append_field(out, "          ", "message", e.message, ai);
                    if (ai) append_field(out, "          ", "ai_explanation", e.ai_explanation, false);
                    out += (k + 1 < r.errors.size()) ? "        },\n" : "        }\n";
                }
                out += "      ]\n";
            }
            out += (i + 1 < results.size()) ? "    },\n" : "    }\n";
        }
        out += "  ]\n}";
    }
    out += '\n';

    std::filesystem::path p(path);
    if (p.has_parent_path()) {
        std::filesystem::create_directories(p.parent_path());
    }
    std::ofstream file(path, std::ios::binary);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open JSON file for writing: " + path);
    }
    file.write(out.data(), static_cast<std::streamsize>(out.size()));
}

} // namespace regtech
