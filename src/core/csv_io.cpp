#include "core/csv_io.hpp"
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace regtech {

namespace {

// Parse a single CSV line handling quoted fields
std::vector<std::string> parse_csv_line(const std::string& line) {
    std::vector<std::string> fields;
    std::string field;
    bool in_quotes = false;

    for (size_t i = 0; i < line.size(); i++) {
        char c = line[i];
        if (in_quotes) {
            if (c == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    field += '"';
                    i++; // skip escaped quote
                } else {
                    in_quotes = false;
                }
            } else {
                field += c;
            }
        } else {
            if (c == '"') {
                in_quotes = true;
            } else if (c == ',') {
                fields.push_back(std::move(field));
                field.clear();
            } else {
                field += c;
            }
        }
    }
    fields.push_back(std::move(field));
    return fields;
}

// Escape a field for CSV output
std::string escape_csv_field(const std::string& s) {
    bool needs_quotes = false;
    for (char c : s) {
        if (c == ',' || c == '"' || c == '\n' || c == '\r') {
            needs_quotes = true;
            break;
        }
    }
    if (!needs_quotes) return s;

    std::string out = "\"";
    for (char c : s) {
        if (c == '"') out += "\"\"";
        else out += c;
    }
    out += '"';
    return out;
}

} // anonymous namespace

std::vector<Transaction> load_csv(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open CSV file: " + path);
    }

    std::string line;
    // Read header
    if (!std::getline(file, line)) {
        throw std::runtime_error("Empty CSV file: " + path);
    }

    // Strip BOM if present
    if (line.size() >= 3 &&
        static_cast<unsigned char>(line[0]) == 0xEF &&
        static_cast<unsigned char>(line[1]) == 0xBB &&
        static_cast<unsigned char>(line[2]) == 0xBF) {
        line = line.substr(3);
    }

    // Strip trailing \r
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }

    std::vector<std::string> headers = parse_csv_line(line);

    std::vector<Transaction> transactions;
    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty()) continue;

        std::vector<std::string> values = parse_csv_line(line);
        Transaction txn;
        txn.reserve(headers.size());
        for (size_t i = 0; i < headers.size() && i < values.size(); i++) {
            txn[headers[i]] = std::move(values[i]);
        }
        transactions.push_back(std::move(txn));
    }

    return transactions;
}

void write_csv(const std::string& path,
               const std::vector<Transaction>& rows,
               const std::vector<std::string>& fieldnames) {
    std::ofstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open CSV file for writing: " + path);
    }

    // Write header
    for (size_t i = 0; i < fieldnames.size(); i++) {
        if (i > 0) file << ',';
        file << escape_csv_field(fieldnames[i]);
    }
    file << '\n';

    // Write rows
    for (const auto& row : rows) {
        for (size_t i = 0; i < fieldnames.size(); i++) {
            if (i > 0) file << ',';
            auto it = row.find(fieldnames[i]);
            if (it != row.end()) {
                file << escape_csv_field(it->second);
            }
        }
        file << '\n';
    }
}

} // namespace regtech
