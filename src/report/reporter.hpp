#pragma once

#include "core/types.hpp"
#include <string>
#include <vector>

namespace regtech {

struct ReporterConfig {
    std::string input = ".tmp/validation_results_explained.json";
    std::string output = ".tmp/mifid_validation_report.xlsx";
};

// Generate the 4-sheet Excel report
void generate_report(const ReporterConfig& config);

} // namespace regtech
