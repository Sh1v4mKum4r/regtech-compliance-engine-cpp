#include "generate/faker.hpp"
#include "generate/name_data.hpp"

namespace regtech {

std::string FakeGenerator::company() {
    std::uniform_int_distribution<size_t> prefix_dist(0, COMPANY_PREFIXES.size() - 1);
    std::uniform_int_distribution<size_t> suffix_dist(0, COMPANY_SUFFIXES.size() - 1);

    std::string name;
    name += COMPANY_PREFIXES[prefix_dist(rng_)];
    name += ' ';
    name += COMPANY_SUFFIXES[suffix_dist(rng_)];
    return name;
}

} // namespace regtech
