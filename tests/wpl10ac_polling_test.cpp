// Load the standard-library locale declarations before the ESPHome id(x)
// stub macro; otherwise GCC expands std::locale::id constructors as macros.
#include <sstream>
#include "esphome_stubs.h"
#include "../esphome/ha-stiebel-control/ha-stiebel-control.h"
#include "../esphome/ha-stiebel-control/signal_requests_wpl10ac.h"
#include <cassert>
// The WPL 10 AC must poll the defrost inputs the calculated abtauung_laeuft sensor
// derives from (ZEITDAUER_LETZTE_ABTAUUNG -> 0, the WPL13E source, #177) and the fault
// code from the heating module, which answers the real code while the other members
// return the placeholder 0x00fa. ABTAUUNGAKTIV stays requested (existing entity; its
// removal is a separate maintainer decision).
int main() {
    bool defrostDuration = false, defrostStarts = false, faultCode = false, abtauungAktiv = false;
    for (size_t i = 0; i < SIGNAL_REQUEST_COUNT_VALUE; ++i) {
        const auto& r = signalRequests[i];
        if (strcmp(r.signalName, "ZEITDAUER_LETZTE_ABTAUUNG") == 0) {
            assert(r.member == cm_heizmodul);
            assert(r.frequency == FREQ_1MIN);   // a defrost lasts ~3.6 min
            defrostDuration = true;
        }
        if (strcmp(r.signalName, "STARTS_ABTAUUNG") == 0) {
            assert(r.member == cm_heizmodul);
            assert(r.frequency == FREQ_30MIN);
            defrostStarts = true;
        }
        if (strcmp(r.signalName, "FEHLERMELDUNG") == 0) {
            assert(r.member == cm_heizmodul);   // not the placeholder-answering members
            assert(r.frequency == FREQ_1MIN);
            faultCode = true;
        }
        if (strcmp(r.signalName, "ABTAUUNGAKTIV") == 0) {
            assert(r.member == cm_heizmodul);
            abtauungAktiv = true;
        }
    }
    assert(defrostDuration && defrostStarts && faultCode && abtauungAktiv);
}
