#pragma once

#include <string>

namespace regtech {

struct ServerConfig {
    int port = 8000;
    std::string rules_path = "rules.yaml";
};

// Start the HTTP server (blocking)
void start_server(const ServerConfig& config);

} // namespace regtech
