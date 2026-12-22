#pragma once

#include "core/types.hpp"
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

namespace regtech {

// Use ordered_json to preserve insertion order (matching Python output)
using ordered_json = nlohmann::ordered_json;

// Serialize validation output to JSON (matching Python format exactly)
ordered_json serialize_output(const ValidationSummary& summary,
                              const std::vector<ValidationResult>& results);

// Load validation results from JSON (for explain and report stages)
struct LoadedData {
    ordered_json summary_json;
    std::vector<ValidationResult> results;
    ordered_json raw; // Keep raw JSON for pass-through
};

LoadedData load_validation_json(const std::string& path);

// Save JSON to file with indent
void save_json(const std::string& path, const ordered_json& j);

// Write the validate output (summary + per-transaction results) to `path`.
// Byte-identical to save_json(path, serialize_output(summary, results)).
void write_validation_json(const std::string& path, const ValidationSummary& summary,
                           const std::vector<ValidationResult>& results);

} // namespace regtech
