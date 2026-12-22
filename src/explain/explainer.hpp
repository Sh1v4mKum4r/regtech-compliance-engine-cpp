#pragma once

#include "core/types.hpp"
#include <string>
#include <vector>
#include <unordered_map>

namespace regtech {

struct ExplainerConfig {
    std::string input = ".tmp/validation_results.json";
    std::string output = ".tmp/validation_results_explained.json";
    bool use_ai = false;
};

// Run the explanation pipeline
void run_explainer(const ExplainerConfig& config);

// Get LLM explanations via Gemini CLI subprocess
std::unordered_map<std::string, std::string> get_llm_explanations(
    const std::vector<ValidationError>& unique_errors);

} // namespace regtech
