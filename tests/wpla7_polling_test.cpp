// Load the standard-library locale declarations before the ESPHome id(x)
// stub macro; otherwise GCC expands std::locale::id constructors as macros.
#include <sstream>
#include "esphome_stubs.h"
#include "../esphome/ha-stiebel-control/ha-stiebel-control.h"
#include "../esphome/ha-stiebel-control/signal_requests_wpla7.h"
#include <cassert>
// The WPL-A 07 polls the WPM display counters from HEIZMODUL_WPL (0x514), like the WPL9 (#119).
// Counts: electricity 2 sums (base) + 6 (kWh and day); heat 4 sums (base) + 6 (kWh and day) + 2 NHZ kWh;
// runtimes heating, DHW, defrost (cooling is not enabled on the unit); one starts row (thousands).
int main() {
    int electrical = 0, heat = 0, runtime = 0, parts = 0;
    bool wplVorlaufIws = false, ruecklaufIws = false;
    for (size_t i = 0; i < SIGNAL_REQUEST_COUNT_VALUE; ++i) {
        const auto& r = signalRequests[i];
        if (strncmp(r.signalName, "EL_AUFNAHMELEISTUNG_", sizeof("EL_AUFNAHMELEISTUNG_") - 1) == 0) {
            assert(r.member == cm_heizmodul_wpl);
            ++electrical;
        }
        if (strncmp(r.signalName, "WAERMEERTRAG_", sizeof("WAERMEERTRAG_") - 1) == 0) {
            assert(r.member == cm_heizmodul_wpl);
            ++heat;
        }
        if (strncmp(r.signalName, "LAUFZEIT_VD_", sizeof("LAUFZEIT_VD_") - 1) == 0) {
            assert(r.member == cm_heizmodul_wpl);
            ++runtime;
        }
        if (strncmp(r.signalName, "VERDICHTER_STARTS_", sizeof("VERDICHTER_STARTS_") - 1) == 0) {
            assert(r.member == cm_heizmodul_wpl);
            ++parts;
        }
        assert(strcmp(r.signalName, "LZ_VERD_1_HEIZBETRIEB") != 0);
        // The Delta T pair must be complete on one member (deltaTInputs() pairs flow and
        // return of one measuring circuit): HEIZMODUL answers both on the WPL-A (#182),
        // the KESSEL return is 0x8000. The existing KESSEL flow and HEIZMODUL_WPL return
        // rows stay for their entities.
        if (strcmp(r.signalName, "WPVORLAUFIST") == 0 && r.member == cm_heizmodul) wplVorlaufIws = true;
        if (strcmp(r.signalName, "RUECKLAUFISTTEMP") == 0 && r.member == cm_heizmodul) ruecklaufIws = true;
    }
    assert(electrical == 8 && heat == 12 && runtime == 3 && parts == 1);
    assert(wplVorlaufIws && ruecklaufIws);
}
