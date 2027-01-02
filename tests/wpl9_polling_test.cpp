// Load the standard-library locale declarations before the ESPHome id(x)
// stub macro; otherwise GCC expands std::locale::id constructors as macros.
#include <sstream>
#include "esphome_stubs.h"
#include "../esphome/ha-stiebel-control/ha-stiebel-control.h"
#include "../esphome/ha-stiebel-control/signal_requests_wpl9.h"
#include <cassert>
// Members that answered in the bus scans of a WPL 09 ACS classic (docs/WPL9.md); every row is
// polled exactly once, on that member.
static void checkScannedMembers() {
    static const SignalRequest expected[] = {
        {"FEHLERMELDUNG",                    0, cm_heizmodul},
        {"HEISSGAS_TEMP",                    0, cm_heizmodul},
        {"ANZEIGE_HOCHDRUCK",                0, cm_heizmodul},
        {"ANZEIGE_NIEDERDRUCK",              0, cm_heizmodul},
        {"VERDAMPFERISTTEMP_KOMPENSIERT",    0, cm_heizmodul},
        {"SOLLWERT_UEBERHITZUNG",            0, cm_heizmodul},
        {"ISTWERT_UEBERHITZUNG_VERDAMPFER",  0, cm_heizmodul},
        {"STARTS_ABTAUUNG",                  0, cm_heizmodul},
        {"ZEITDAUER_LETZTE_ABTAUUNG",        0, cm_heizmodul},
        {"LAUFZEIT_DHC1",                    0, cm_heizmodul},
        {"LAUFZEIT_DHC2",                    0, cm_heizmodul},
        {"LZ_DHC12",                         0, cm_heizmodul},
        {"VOLUMENSTROM_WPC7",                0, cm_kessel   },
        {"EINSTELL_SPEICHERSOLLTEMP",        0, cm_manager  },
        {"EINSTELL_SPEICHERSOLLTEMP2",       0, cm_manager  },
        {"HEIZKURVE",                        0, cm_manager  },
        {"GEBAEUDEART",                      0, cm_manager  },
        {"SW_AUSSENTEMP",                    0, cm_manager  },
        {"BIVALENTPARALLELTEMPERATUR_HZG",   0, cm_manager  },
        {"BIVALENTPARALLELTEMPERATUR_WW",    0, cm_manager  },
        {"BIVALENZALTERNATIVTEMPERATUR_HZG", 0, cm_manager  },
        {"BIVALENZALTERNATIVTEMPERATUR_WW",  0, cm_manager  },
        {"MAX_HEIZUNG_TEMP",                 0, cm_manager  },
        {"MAX_TEMP_KESSEL",                  0, cm_manager  },
        {"AUSSEN_FROSTTEMP",                 0, cm_manager  },
        {"LAUFZEIT_2WE",                     0, cm_manager  },
    };
    for (const auto& e : expected) {
        int rows = 0;
        for (size_t i = 0; i < SIGNAL_REQUEST_COUNT_VALUE; ++i) {
            if (strcmp(signalRequests[i].signalName, e.signalName) != 0) continue;
            assert(signalRequests[i].member == e.member);
            ++rows;
        }
        assert(rows == 1);
    }
}

int main() {
    checkScannedMembers();
    int electrical = 0, heat = 0, runtime = 0, parts = 0;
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
        if (strncmp(r.signalName, "LAUFZEIT_VD_", sizeof("LAUFZEIT_VD_") - 1) == 0 || strcmp(r.signalName, "LZ_VERD_1_KUEHLBETRIEB") == 0) {
            assert(r.member == cm_heizmodul_wpl);
            ++runtime;
        }
        if (strncmp(r.signalName, "VERDICHTER_STARTS_", sizeof("VERDICHTER_STARTS_") - 1) == 0) {
            assert(r.member == cm_heizmodul_wpl);
            ++parts;
        }
        assert(strcmp(r.signalName, "LZ_VERD_1_HEIZBETRIEB") != 0);
    }
    assert(electrical == 8 && heat == 12 && runtime == 4 && parts == 1);
}
