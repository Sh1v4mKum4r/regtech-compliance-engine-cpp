#include "explain/explainer.hpp"
#include "explain/templates.hpp"
#include "core/json_io.hpp"
#include <iostream>
#include <sstream>
#include <cstdio>
#include <array>
#include <algorithm>

#ifdef _WIN32
#define popen _popen
#define pclose _pclose
#endif

namespace regtech {

namespace {

const std::string SYSTEM_PROMPT =
    "You are a Senior Compliance Officer for a European Investment Bank.\n"
    "Your job is to explain rejected trades to the Front Office.\n"
    "Translate the technical error into a professional, regulatory explanation "
    "citing MiFID II/MiFIR context where appropriate.\n"
    "Keep it concise (1-2 sentences).";

// Run a command and capture stdout
std::string exec_command(const std::string& cmd, int timeout_seconds = 120) {
    std::string result;
    std::array<char, 4096> buffer;

    FILE* pipe = popen(cmd.c_str(), "r");
    if (!pipe) return "";

    while (fgets(buffer.data(), buffer.size(), pipe) != nullptr) {
        result += buffer.data();
    }

    pclose(pipe);
    return result;
}

// Strip markdown code fences from LLM response
std::string strip_markdown_fences(const std::string& content) {
    std::string s = content;

    // Remove leading/trailing whitespace
    auto start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    auto end = s.find_last_not_of(" \t\r\n");
    s = s.substr(start, end - start + 1);

    // Strip markdown code fences if present
    if (s.substr(0, 3) == "```") {
        std::istringstream iss(s);
        std::string line;
        std::string result;
        while (std::getline(iss, line)) {
            if (line.substr(0, 3) != "```") {
                result += line + "\n";
            }
        }
        s = result;
    }

    return s;
}

// Escape a string for shell command (single-quote wrapping)
std::string shell_escape(const std::string& s) {
    std::string result = "'";
    for (char c : s) {
        if (c == '\'') {
            result += "'\\''";
        } else {
            result += c;
        }
    }
    result += "'";
    return result;
}

} // anonymous namespace

std::unordered_map<std::string, std::string> get_llm_explanations(
    const std::vector<ValidationError>& unique_errors) {

    std::unordered_map<std::string, std::string> result;

    // Check if gemini CLI is available
    if (system("which gemini > /dev/null 2>&1") != 0) {
        std::cerr << "Error: 'gemini' CLI not found on PATH. "
                  << "Install it first: https://github.com/google-gemini/gemini-cli\n";
        return result;
    }

    // Build prompt
    std::string prompt = SYSTEM_PROMPT + "\n\n";
    prompt += "Explain the following trade validation errors:\n";
    for (const auto& err : unique_errors) {
        prompt += "- Rule " + err.rule_id + ": " + err.message +
                  " (Category: " + err.category + ")\n";
    }
    prompt += "\nReturn ONLY a JSON object where keys are Rule IDs and values are the explanations. No markdown fences, no extra text.";

    std::cout << "Asking Gemini CLI to explain " << unique_errors.size()
              << " unique error types...\n";

    std::string cmd = "gemini -p " + shell_escape(prompt) + " 2>/dev/null";
    std::string output = exec_command(cmd);

    if (output.empty()) {
        std::cerr << "Gemini CLI returned empty response.\n";
        return result;
    }

    // Strip markdown fences
    std::string content = strip_markdown_fences(output);

    // Find JSON object boundaries
    auto json_start = content.find('{');
    auto json_end = content.rfind('}');
    if (json_start == std::string::npos || json_end == std::string::npos) {
        std::cerr << "LLM Generation failed: Could not find JSON in response.\n";
        return result;
    }

    try {
        std::string json_str = content.substr(json_start, json_end - json_start + 1);
        auto j = nlohmann::json::parse(json_str);
        for (auto& [key, val] : j.items()) {
            if (val.is_string()) {
                result[key] = val.get<std::string>();
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "LLM Generation failed: " << e.what() << "\n";
    }

    return result;
}

void run_explainer(const ExplainerConfig& config) {
    // Load validation results
    auto data = load_validation_json(config.input);

    // Identify unique errors to explain
    std::unordered_map<std::string, ValidationError> unique_errors;
    for (const auto& r : data.results) {
        if (r.status == "Invalid") {
            for (const auto& err : r.errors) {
                if (unique_errors.find(err.rule_id) == unique_errors.end()) {
                    unique_errors[err.rule_id] = err;
                }
            }
        }
    }

    // Generate explanations
    std::unordered_map<std::string, std::string> explanation_map;

    if (config.use_ai) {
        std::vector<ValidationError> errs;
        for (const auto& [_, err] : unique_errors) {
            errs.push_back(err);
        }
        explanation_map = get_llm_explanations(errs);
    }

    // Fill missing with templates
    for (const auto& [rule_id, _] : unique_errors) {
        if (explanation_map.find(rule_id) == explanation_map.end()) {
            explanation_map[rule_id] = get_template_explanation(rule_id);
        }
    }

    // Apply explanations to results
    int explained_count = 0;
    for (auto& r : data.results) {
        if (r.status == "Invalid") {
            for (auto& err : r.errors) {
                auto it = explanation_map.find(err.rule_id);
                err.ai_explanation = (it != explanation_map.end()) ?
                    it->second : "Validation failed.";
                explained_count++;
            }
        }
    }

    // Update raw JSON with explanations
    for (size_t i = 0; i < data.results.size(); i++) {
        if (data.results[i].status == "Invalid") {
            for (size_t j = 0; j < data.results[i].errors.size(); j++) {
                data.raw["results"][i]["errors"][j]["ai_explanation"] =
                    data.results[i].errors[j].ai_explanation;
            }
        }
    }

    save_json(config.output, data.raw);

    std::cout << "Processed " << data.results.size() << " transactions.\n";
    std::cout << "Added explanations to " << explained_count << " errors.\n";
    std::cout << "Mode: " << (config.use_ai ? "Hybrid (LLM + Templates)" : "Template-based (Deterministic)") << "\n";
    std::cout << "Output: " << config.output << "\n";
}

} // namespace regtech
