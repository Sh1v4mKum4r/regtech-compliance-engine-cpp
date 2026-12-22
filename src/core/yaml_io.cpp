#include "core/yaml_io.hpp"
#include <yaml-cpp/yaml.h>
#include <stdexcept>

namespace regtech {

std::vector<Rule> load_rules(const std::string& path) {
    YAML::Node config = YAML::LoadFile(path);
    if (!config["rules"]) {
        throw std::runtime_error("rules.yaml missing 'rules' key");
    }

    std::vector<Rule> rules;
    for (const auto& node : config["rules"]) {
        Rule r;
        r.id = node["id"].as<std::string>();
        r.category = node["category"].as<std::string>();
        r.severity = node["severity"] ? node["severity"].as<std::string>() : "Major";
        r.message = node["message"].as<std::string>();

        if (node["field"]) {
            r.field = node["field"].as<std::string>();
        }

        if (node["check"]) {
            r.check = node["check"].as<std::string>();
        }

        // Parse 'value' which can be int, double, or list of strings
        if (node["value"]) {
            if (node["value"].IsSequence()) {
                std::vector<std::string> vals;
                for (const auto& v : node["value"]) {
                    vals.push_back(v.as<std::string>());
                }
                r.value = vals;
            } else if (node["value"].IsScalar()) {
                std::string val_str = node["value"].as<std::string>();
                // Try int first, then double
                try {
                    size_t pos = 0;
                    int ival = std::stoi(val_str, &pos);
                    if (pos == val_str.size()) {
                        r.value = ival;
                    } else {
                        r.value = std::stod(val_str);
                    }
                } catch (...) {
                    try {
                        r.value = std::stod(val_str);
                    } catch (...) {
                        // Leave as monostate
                    }
                }
            }
        }

        // Conditional rules
        if (node["condition"]) {
            r.condition.field = node["condition"]["field"].as<std::string>();
            r.condition.equals = node["condition"]["equals"].as<std::string>();
        }
        if (node["required_field"]) {
            r.required_field = node["required_field"].as<std::string>();
        }

        // Cross-field rules
        if (node["field_a"]) {
            r.field_a = node["field_a"].as<std::string>();
        }
        if (node["field_b"]) {
            r.field_b = node["field_b"].as<std::string>();
        }
        if (node["threshold"]) {
            r.threshold = node["threshold"].as<double>();
        }

        rules.push_back(std::move(r));
    }

    return rules;
}

} // namespace regtech
