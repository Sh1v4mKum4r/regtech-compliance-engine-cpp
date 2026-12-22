#include "generate/generator.hpp"
#include "generate/faker.hpp"
#include "generate/name_data.hpp"
#include "core/csv_io.hpp"
#include <random>
#include <algorithm>
#include <numeric>
#include <iomanip>
#include <sstream>
#include <cmath>
#include <set>
#include <filesystem>
#include <iostream>

namespace regtech {

namespace {

const std::vector<std::string> INSTRUMENT_TYPES = {"Equity", "Bond", "Derivative"};
const std::vector<double> INSTRUMENT_WEIGHTS = {0.50, 0.30, 0.20};
const std::vector<std::string> CURRENCIES = {"EUR", "USD", "GBP", "CHF", "JPY"};
const std::vector<std::string> VENUES = {"XPAR", "XLON", "XETR", "XAMS", "XMIL", "XBRU", "XLIS", "XDUB"};
const std::vector<std::string> BUY_SELL = {"Buy", "Sell"};
const std::vector<std::string> ISIN_COUNTRIES = {"US", "GB", "DE", "FR", "NL", "IE", "CH"};
const std::string ISIN_CHARS = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";

// Format a date as YYYY-MM-DD
std::string format_date(int year, int month, int day) {
    std::ostringstream ss;
    ss << std::setfill('0') << std::setw(4) << year << '-'
       << std::setw(2) << month << '-'
       << std::setw(2) << day;
    return ss.str();
}

// Simple date arithmetic: add days to a date string
// Returns new date string in YYYY-MM-DD format
struct SimpleDate {
    int year, month, day;

    static SimpleDate from_string(const std::string& s) {
        return {std::stoi(s.substr(0, 4)),
                std::stoi(s.substr(5, 2)),
                std::stoi(s.substr(8, 2))};
    }

    std::string to_string() const {
        return format_date(year, month, day);
    }

    // Convert to days since epoch (approximate, sufficient for relative operations)
    int to_days() const {
        // Simplified Julian day calculation
        int a = (14 - month) / 12;
        int y = year + 4800 - a;
        int m = month + 12 * a - 3;
        return day + (153 * m + 2) / 5 + 365 * y + y / 4 - y / 100 + y / 400 - 32045;
    }

    static SimpleDate from_days(int jd) {
        int a = jd + 32044;
        int b = (4 * a + 3) / 146097;
        int c = a - (146097 * b) / 4;
        int d = (4 * c + 3) / 1461;
        int e = c - (1461 * d) / 4;
        int m = (5 * e + 2) / 153;

        SimpleDate result;
        result.day = e - (153 * m + 2) / 5 + 1;
        result.month = m + 3 - 12 * (m / 10);
        result.year = 100 * b + d - 4800 + m / 10;
        return result;
    }

    SimpleDate add_days(int n) const {
        return from_days(to_days() + n);
    }
};

std::string generate_isin(std::mt19937& rng) {
    std::uniform_int_distribution<size_t> country_dist(0, ISIN_COUNTRIES.size() - 1);
    std::uniform_int_distribution<size_t> char_dist(0, ISIN_CHARS.size() - 1);
    std::uniform_int_distribution<int> digit_dist(0, 9);

    std::string isin = ISIN_COUNTRIES[country_dist(rng)];
    for (int i = 0; i < 9; i++) {
        isin += ISIN_CHARS[char_dist(rng)];
    }
    isin += std::to_string(digit_dist(rng));
    return isin;
}

template<typename T>
const T& random_choice(const std::vector<T>& v, std::mt19937& rng) {
    std::uniform_int_distribution<size_t> dist(0, v.size() - 1);
    return v[dist(rng)];
}

std::string weighted_choice(const std::vector<std::string>& items,
                            const std::vector<double>& weights,
                            std::mt19937& rng) {
    std::discrete_distribution<size_t> dist(weights.begin(), weights.end());
    return items[dist(rng)];
}

Transaction generate_valid_transaction(int txn_id, const SimpleDate& ref_date,
                                        std::mt19937& rng, FakeGenerator& faker) {
    std::string instrument_type = weighted_choice(INSTRUMENT_TYPES, INSTRUMENT_WEIGHTS, rng);

    std::uniform_int_distribution<int> trade_offset(0, 30);
    std::uniform_int_distribution<int> report_offset(0, 3);
    std::uniform_int_distribution<int> qty_dist(1, 5000);
    std::uniform_real_distribution<double> price_dist(0.50, 1500.00);
    std::uniform_int_distribution<int> client_dist(1000, 9999);
    std::uniform_int_distribution<int> ctp_dist(1000, 9999);

    SimpleDate trade_date = ref_date.add_days(-trade_offset(rng));
    SimpleDate reporting_date = trade_date.add_days(report_offset(rng));

    // Format txn_id as TXN-000001
    std::ostringstream id_ss;
    id_ss << "TXN-" << std::setfill('0') << std::setw(6) << txn_id;

    double raw_price = price_dist(rng);
    // Round to 2 decimal places
    raw_price = std::round(raw_price * 100.0) / 100.0;

    std::ostringstream price_ss;
    price_ss << std::fixed << std::setprecision(2) << raw_price;

    std::string company_name = faker.company() + " " +
        std::string(ENTITY_TYPES[std::uniform_int_distribution<size_t>(0, ENTITY_TYPES.size() - 1)(rng)]);

    Transaction row;
    row["TransactionID"] = id_ss.str();
    row["ReportingDate"] = reporting_date.to_string();
    row["TradeDate"] = trade_date.to_string();
    row["InstrumentType"] = instrument_type;
    row["ISIN"] = generate_isin(rng);
    row["InstrumentName"] = company_name;
    row["BuySell"] = random_choice(BUY_SELL, rng);
    row["Quantity"] = std::to_string(qty_dist(rng));
    row["Price"] = price_ss.str();
    row["Currency"] = random_choice(CURRENCIES, rng);
    std::string venue = random_choice(VENUES, rng);
    row["Venue"] = venue;
    // Generate TVTIC if traded on venue (V44 compliance)
    if (!venue.empty()) {
        std::uniform_int_distribution<int> tvtic_dist(100000, 999999);
        row["TVTIC"] = venue + "-" + std::to_string(tvtic_dist(rng));
    } else {
        row["TVTIC"] = "";
    }
    row["ClientID"] = "CLI-" + std::to_string(client_dist(rng));
    row["CounterpartyID"] = "CTP-" + std::to_string(ctp_dist(rng));
    row["MaturityDate"] = "";
    row["UnderlyingISIN"] = "";

    if (instrument_type == "Bond" || instrument_type == "Derivative") {
        std::uniform_int_distribution<int> mat_dist(90, 3650);
        SimpleDate maturity = trade_date.add_days(mat_dist(rng));
        row["MaturityDate"] = maturity.to_string();
    }

    if (instrument_type == "Derivative") {
        row["UnderlyingISIN"] = generate_isin(rng);
    }

    return row;
}

Transaction inject_error(Transaction row, std::mt19937& rng) {
    std::vector<std::string> error_types = {
        "missing_required",
        "bad_isin",
        "bad_date",
        "negative_quantity",
        "negative_price",
        "bad_currency",
        "bad_buysell",
        "bad_instrument_type",
        "missing_conditional",
        "date_order",
        "notional_breach",
    };

    const std::string& error_type = random_choice(error_types, rng);

    if (error_type == "missing_required") {
        std::vector<std::string> fields = {"TransactionID", "TradeDate", "ISIN",
                                            "Quantity", "Price", "Currency", "ClientID"};
        row[random_choice(fields, rng)] = "";

    } else if (error_type == "bad_isin") {
        std::uniform_int_distribution<int> len_dist(5, 10);
        std::string isin = row["ISIN"];
        if (static_cast<int>(isin.size()) > len_dist(rng)) {
            row["ISIN"] = isin.substr(0, len_dist(rng));
        }

    } else if (error_type == "bad_date") {
        row["TradeDate"] = "not-a-date";

    } else if (error_type == "negative_quantity") {
        double qty;
        if (parse_number(row["Quantity"], qty)) {
            row["Quantity"] = std::to_string(-static_cast<int>(std::abs(qty)));
        }

    } else if (error_type == "negative_price") {
        double price;
        if (parse_number(row["Price"], price)) {
            std::ostringstream ss;
            ss << std::fixed << std::setprecision(2) << -std::abs(price);
            row["Price"] = ss.str();
        }

    } else if (error_type == "bad_currency") {
        std::vector<std::string> bad_currencies = {"EU", "USDX", "X", "12"};
        row["Currency"] = random_choice(bad_currencies, rng);

    } else if (error_type == "bad_buysell") {
        std::vector<std::string> bad_vals = {"Hold", "Short", ""};
        row["BuySell"] = random_choice(bad_vals, rng);

    } else if (error_type == "bad_instrument_type") {
        std::vector<std::string> bad_types = {"Option", "Future", "Swap", ""};
        row["InstrumentType"] = random_choice(bad_types, rng);

    } else if (error_type == "missing_conditional") {
        if (row["InstrumentType"] == "Derivative") {
            std::vector<std::string> fields = {"MaturityDate", "UnderlyingISIN"};
            row[random_choice(fields, rng)] = "";
        } else if (row["InstrumentType"] == "Bond") {
            row["MaturityDate"] = "";
        } else {
            row["InstrumentType"] = "Derivative";
            row["MaturityDate"] = "";
            row["UnderlyingISIN"] = "";
        }

    } else if (error_type == "date_order") {
        if (!row["ReportingDate"].empty()) {
            auto rd = SimpleDate::from_string(row["ReportingDate"]);
            std::uniform_int_distribution<int> offset(5, 30);
            auto bad_td = rd.add_days(offset(rng));
            row["TradeDate"] = bad_td.to_string();
        }

    } else if (error_type == "notional_breach") {
        row["Price"] = "25000.00";
        row["Quantity"] = "500";
    }

    return row;
}

} // anonymous namespace

void generate_dataset(const GeneratorConfig& config) {
    std::mt19937 rng(config.seed);
    FakeGenerator faker(rng);

    SimpleDate ref_date{2026, 2, 15};
    int error_count = static_cast<int>(config.count * config.error_rate);
    int valid_count = config.count - error_count;

    // Decide which indices get errors
    std::vector<int> all_indices(config.count);
    std::iota(all_indices.begin(), all_indices.end(), 0);
    std::shuffle(all_indices.begin(), all_indices.end(), rng);

    std::set<int> error_indices(all_indices.begin(), all_indices.begin() + error_count);

    // Reserve some errors for duplicates (20% of errors)
    int duplicate_count = std::max(1, static_cast<int>(error_count * 0.2));
    std::set<int> duplicate_indices;
    {
        auto it = error_indices.begin();
        for (int i = 0; i < duplicate_count && it != error_indices.end(); i++, ++it) {
            duplicate_indices.insert(*it);
        }
    }
    std::set<int> regular_error_indices;
    for (int idx : error_indices) {
        if (duplicate_indices.find(idx) == duplicate_indices.end()) {
            regular_error_indices.insert(idx);
        }
    }

    // Generate all transactions
    std::vector<Transaction> rows;
    rows.reserve(config.count);
    for (int i = 0; i < config.count; i++) {
        rows.push_back(generate_valid_transaction(i + 1, ref_date, rng, faker));
    }

    // Inject regular errors
    for (int idx : regular_error_indices) {
        rows[idx] = inject_error(std::move(rows[idx]), rng);
    }

    // Inject duplicates: copy a clean transaction's ID
    std::vector<int> clean_indices;
    for (int i = 0; i < config.count; i++) {
        if (error_indices.find(i) == error_indices.end()) {
            clean_indices.push_back(i);
        }
    }
    if (!clean_indices.empty()) {
        for (int idx : duplicate_indices) {
            std::uniform_int_distribution<size_t> src_dist(0, clean_indices.size() - 1);
            int source_idx = clean_indices[src_dist(rng)];
            rows[idx]["TransactionID"] = rows[source_idx]["TransactionID"];
        }
    }

    // Shuffle so errors aren't clustered
    std::shuffle(rows.begin(), rows.end(), rng);

    // Create output directory
    std::filesystem::path out_path(config.output);
    if (out_path.has_parent_path()) {
        std::filesystem::create_directories(out_path.parent_path());
    }

    write_csv(config.output, rows, FIELD_NAMES);

    std::cout << "Generated " << config.count << " transactions\n";
    std::cout << "  Valid: " << valid_count << "\n";
    std::cout << "  Invalid: " << error_count << " (Duplicates: " << duplicate_count << ")\n";
    std::cout << "Output: " << config.output << "\n";
}

} // namespace regtech
