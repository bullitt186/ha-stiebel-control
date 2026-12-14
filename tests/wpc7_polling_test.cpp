// Load the standard-library locale declarations before the ESPHome id(x)
// stub macro; otherwise GCC expands std::locale::id constructors as macros.
#include <sstream>
#include "esphome_stubs.h"
#include "../esphome/ha-stiebel-control/ha-stiebel-control.h"
#include "../esphome/ha-stiebel-control/signal_requests_wpc7.h"
#include <cassert>
// The WPC7 has no HEIZMODUL node (0x500), so the shared energy-counter signals
// are polled from KESSEL (0x180); MANAGER mirrors the same values and is not
// asked (duplicate entities, last answer would win in the COP store).
// Counts: electricity 2 sums (base) + 6 (kWh and day); heat 4 sums (base,
// including the two 2WE sums) + 6 (kWh and day). The SUM_MWH counters only
// change at 1000 kWh boundaries, so this test only guards the routing.
int main() {
    int electrical = 0, heat = 0;
    for (size_t i = 0; i < SIGNAL_REQUEST_COUNT_VALUE; ++i) {
        const auto& r = signalRequests[i];
        if (strncmp(r.signalName, "EL_AUFNAHMELEISTUNG_", sizeof("EL_AUFNAHMELEISTUNG_") - 1) == 0) {
            assert(r.member == cm_kessel);
            ++electrical;
        }
        if (strncmp(r.signalName, "WAERMEERTRAG_", sizeof("WAERMEERTRAG_") - 1) == 0) {
            assert(r.member == cm_kessel);
            ++heat;
        }
    }
    assert(electrical == 8 && heat == 10);
}
