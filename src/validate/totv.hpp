#pragma once

#include "core/types.hpp"

namespace regtech {

// ToTV (Traded on Trading Venue) Determination Algorithm
// Returns 1 if traded on venue, 0 otherwise
//
// Logic:
//   if Venue is populated: return 1
//   if InstrumentType == "Derivative" AND UnderlyingISIN is populated: return 1
//   return 0
int check_totv_algorithm(const Transaction& txn);

} // namespace regtech
