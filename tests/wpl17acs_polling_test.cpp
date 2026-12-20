// Load the standard-library locale declarations before the ESPHome id(x)
// stub macro; otherwise GCC expands std::locale::id constructors as macros.
#include <sstream>
#include "esphome_stubs.h"
#include "../esphome/ha-stiebel-control/ha-stiebel-control.h"
#include "../esphome/ha-stiebel-control/signal_requests_wpl17acs.h"
#include <cassert>

// The WPL17 ACS polls the inverter/compressor data from HEIZMODUL_WPL (0x514),
// like the WPL-A 07 (#122). Regression: on the flashed firmware none of the
// FREQ_10MIN rows on 0x514 were ever sent by the scheduler, although raw reads
// of the same registers answered. Verify that every row of the model table
// resolves to a real ElsterIndex (not silently dropped) and that the
// round-robin actually sends a read for every resolvable row within one full
// cycle (no stall partway through the table).
int main() {
    // 1) Every table row must resolve to a known, non-blacklisted index.
    size_t unresolved = 0;
    for (size_t i = 0; i < SIGNAL_REQUEST_COUNT_VALUE; ++i) {
        const auto& r = signalRequests[i];
        const ElsterIndex* ei = GetElsterIndex(r.signalName);
        if (!ei || ei->Index == 0xFFFF || ei->isBlacklisted) {
            printf("UNRESOLVED row %zu: %s\n", i, r.signalName);
            ++unresolved;
        }
    }
    assert(unresolved == 0);

    // 2) The FREQ_10MIN block on HEIZMODUL_WPL must be present and resolvable.
    // The inverter FREQ_10MIN block: starts (thousands + remainder) and the three runtimes.
    int freq10 = 0;
    for (size_t i = 0; i < SIGNAL_REQUEST_COUNT_VALUE; ++i) {
        const auto& r = signalRequests[i];
        if (r.member != cm_heizmodul_wpl || r.frequency != FREQ_10MIN) continue;
        const ElsterIndex* ei = GetElsterIndex(r.signalName);
        assert(ei && ei->Index != 0xFFFF && !ei->isBlacklisted);
        ++freq10;
    }
    assert(freq10 == 8);

    // The compressor runtimes must land on the display-confirmed registers.
    const ElsterIndex* vdHeizen = GetElsterIndex("LAUFZEIT_VD_HEIZEN");
    const ElsterIndex* vdWw = GetElsterIndex("LAUFZEIT_VD_WW");
    const ElsterIndex* vdAbtauen = GetElsterIndex("LAUFZEIT_VD_ABTAUEN");
    assert(vdHeizen && vdHeizen->Index == 0x4efb);
    assert(vdWw && vdWw->Index == 0x4efd);
    assert(vdAbtauen && vdAbtauen->Index == 0x4f06);

    // 3) The scheduler must send a read for every resolvable row within one
    // full cycle: step the clock second by second and collect the frames.
    resolveSignalRequests();
    fake_millis() = STARTUP_DELAY_MS;
    processSignalRequests();  // starts the manager, initializes schedules
    size_t sentPerRow[SIGNAL_REQUEST_COUNT_VALUE] = {0};
    for (unsigned long t = 1; t <= 60 * 30; ++t) {  // up to 30 min of clock time
        fake_millis() = STARTUP_DELAY_MS + t * 1000UL;
        processSignalRequests();
        const auto& sent = fake_can().sent;
        if (sent.empty()) continue;
        // The newest frame is the one just sent. data[0]/data[1] are the receiver
        // address (generate_read_id), then either the short layout {idx_lo, ...} or
        // the long layout {0xFA, idx_hi, idx_lo, ...} for indices above 0x00FF.
        const auto& f = sent.back();
        // Inverse of generate_read_id(): first byte = (address & 0xF0) + 1, second = can_id & 0x7F.
        uint16_t member = ((static_cast<uint16_t>(f[0]) - 1) * 8) + f[1];
        // Short layout {id1, id2, idx_lo} only for index < 0x0100 with lo outside 0xF7..0xFA;
        // everything else is the long layout {id1, id2, 0xFA, idx_hi, idx_lo}.
        uint16_t index = (f[2] == 0xFA && f.size() > 4) ? ((uint16_t)f[3] << 8 | f[4]) : f[2];
        for (size_t i = 0; i < SIGNAL_REQUEST_COUNT_VALUE; ++i) {
            const auto& r = signalRequests[i];
            if (r.member != cm_other && CanMembers[r.member].CanId != member) continue;
            const ElsterIndex* ei = GetElsterIndex(r.signalName);
            if (!ei || ei->Index != index) continue;
            ++sentPerRow[i];
        }
    }
    size_t neverSent = 0;
    for (size_t i = 0; i < SIGNAL_REQUEST_COUNT_VALUE; ++i) {
        const auto& r = signalRequests[i];
        const ElsterIndex* ei = GetElsterIndex(r.signalName);
        if (!ei || ei->Index == 0xFFFF || ei->isBlacklisted) continue;
        if (sentPerRow[i] == 0) {
            printf("NEVER SENT row %zu: %s (member %d, index 0x%04x)\n", i, r.signalName,
                   (int)r.member, ei->Index);
            ++neverSent;
        }
    }
    assert(neverSent == 0);
    printf("OK: %zu rows, all resolved and polled within one cycle\n", SIGNAL_REQUEST_COUNT_VALUE);
    return 0;
}
