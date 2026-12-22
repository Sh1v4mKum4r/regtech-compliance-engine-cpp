#pragma once

#include "core/types.hpp"
#include <string>
#include <vector>

namespace regtech {

// Load rules from a YAML file (rules.yaml format)
std::vector<Rule> load_rules(const std::string& path);

} // namespace regtech
