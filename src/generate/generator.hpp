#pragma once

#include "core/types.hpp"
#include <string>
#include <vector>

namespace regtech {

struct GeneratorConfig {
    int count = 300;
    double error_rate = 0.10;
    std::string output = ".tmp/transactions.csv";
    int seed = 42;
};

// Generate synthetic MiFID II transaction dataset
void generate_dataset(const GeneratorConfig& config);

} // namespace regtech
