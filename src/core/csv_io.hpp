#pragma once

#include "core/types.hpp"
#include <string>
#include <vector>

namespace regtech {

// Read a CSV file into a vector of Transaction (string -> string maps)
std::vector<Transaction> load_csv(const std::string& path);

// Write transactions to a CSV file with given field order
void write_csv(const std::string& path,
               const std::vector<Transaction>& rows,
               const std::vector<std::string>& fieldnames);

} // namespace regtech
