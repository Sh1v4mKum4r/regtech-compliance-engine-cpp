include(GoogleTest)

# Test sources
add_executable(regtech_tests
    test_validator.cpp
    test_generator.cpp
    test_explainer.cpp
    test_integration.cpp
    # Need all source files except main.cpp
    ${CMAKE_SOURCE_DIR}/src/core/types.cpp
    ${CMAKE_SOURCE_DIR}/src/core/csv_io.cpp
    ${CMAKE_SOURCE_DIR}/src/core/json_io.cpp
    ${CMAKE_SOURCE_DIR}/src/core/yaml_io.cpp
    ${CMAKE_SOURCE_DIR}/src/validate/engine.cpp
    ${CMAKE_SOURCE_DIR}/src/validate/checks.cpp
    ${CMAKE_SOURCE_DIR}/src/validate/totv.cpp
    ${CMAKE_SOURCE_DIR}/src/generate/generator.cpp
    ${CMAKE_SOURCE_DIR}/src/generate/faker.cpp
    ${CMAKE_SOURCE_DIR}/src/explain/explainer.cpp
    ${CMAKE_SOURCE_DIR}/src/explain/templates.cpp
    ${CMAKE_SOURCE_DIR}/src/report/reporter.cpp
    ${CMAKE_SOURCE_DIR}/src/api/server.cpp
)

target_include_directories(regtech_tests PRIVATE ${CMAKE_SOURCE_DIR}/src)

target_link_libraries(regtech_tests PRIVATE
    GTest::gtest_main
    CLI11::CLI11
    nlohmann_json::nlohmann_json
    yaml-cpp::yaml-cpp
    xlsxwriter
    httplib::httplib
)

gtest_discover_tests(regtech_tests)
