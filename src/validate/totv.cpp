#include "validate/totv.hpp"

namespace regtech {

int check_totv_algorithm(const Transaction& txn) {
    bool a = !trim(get_field(txn, "Venue")).empty();
    bool b = get_field(txn, "InstrumentType") == "Derivative";
    bool c = !trim(get_field(txn, "UnderlyingISIN")).empty();

    if (a) return 1;
    if (b && c) return 1;
    return 0;
}

} // namespace regtech
