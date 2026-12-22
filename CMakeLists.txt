cmake_minimum_required(VERSION 3.20)
project(regtech VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Fetch all dependencies
include(cmake/FetchDependencies.cmake)

# Main executable
add_executable(regtech
    src/main.cpp
    src/core/types.cpp
    src/core/csv_io.cpp
    src/core/json_io.cpp
    src/core/yaml_io.cpp
    src/validate/engine.cpp
    src/validate/checks.cpp
    src/validate/totv.cpp
    src/generate/generator.cpp
    src/generate/faker.cpp
    src/explain/explainer.cpp
    src/explain/templates.cpp
    src/report/reporter.cpp
    src/api/server.cpp
)

target_include_directories(regtech PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

target_link_libraries(regtech PRIVATE
    CLI11::CLI11
    nlohmann_json::nlohmann_json
    yaml-cpp::yaml-cpp
    xlsxwriter
    httplib::httplib
)

# Copy rules.yaml to build directory
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/rules.yaml ${CMAKE_CURRENT_BINARY_DIR}/rules.yaml COPYONLY)

# Tests
option(REGTECH_BUILD_TESTS "Build unit tests" ON)
if(REGTECH_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
