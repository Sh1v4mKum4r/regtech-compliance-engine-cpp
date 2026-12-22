#pragma once

#include <random>
#include <string>

namespace regtech {

// Custom name generator replacing Python's Faker
class FakeGenerator {
public:
    explicit FakeGenerator(std::mt19937& rng) : rng_(rng) {}

    // Generate a company name like "Apex Capital Corp"
    std::string company();

private:
    std::mt19937& rng_;
};

} // namespace regtech
