#include "core/types.hpp"
#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstdlib>

namespace regtech {

std::string trim(const std::string& s) {
    auto start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    auto end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

bool parse_number(const std::string& s, double& out) {
    if (s.empty()) return false;
    try {
        size_t pos = 0;
        out = std::stod(s, &pos);
        return pos == s.size();
    } catch (...) {
        return false;
    }
}

std::string_view trim_view(std::string_view s) {
    auto start = s.find_first_not_of(" \t\r\n");
    if (start == std::string_view::npos) return {};
    auto end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

bool is_valid_date(std::string_view s) {
    // Expected format: YYYY-MM-DD (exactly 10 chars)
    if (s.size() != 10) return false;
    if (s[4] != '-' || s[7] != '-') return false;

    for (int i = 0; i < 10; i++) {
        if (i == 4 || i == 7) continue;
        if (!std::isdigit(static_cast<unsigned char>(s[i]))) return false;
    }

    // Digits already checked above, so parse them directly (no substr/stoi allocations).
    auto d = [&](int i) { return s[i] - '0'; };
    int year = d(0) * 1000 + d(1) * 100 + d(2) * 10 + d(3);
    int month = d(5) * 10 + d(6);
    int day = d(8) * 10 + d(9);

    if (month < 1 || month > 12) return false;
    if (day < 1) return false;

    // Days per month (non-leap)
    static const int days_in_month[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int max_day = days_in_month[month];

    // Leap year check for February
    if (month == 2) {
        bool leap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
        if (leap) max_day = 29;
    }

    return day <= max_day;
}

} // namespace regtech
