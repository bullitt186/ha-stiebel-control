/*
 * Signal Request Table — WPL10 AC Heat Pump
 *
 * IMPORTANT — bus and bitrate:
 *   On the WPL 10 AC + WPM3 the full data set (DHW/boiler temperature, setpoints)
 *   is only available on the WPM3's CAN B / display connection at 50 kBit/s. On
 *   CAN A (20 kBit/s) the Boiler does not answer read requests. Set can_bit_rate
 *   to 50kbps and tap the CAN B / display connector.
 *
 * NOTE — sender:
 *   The Boiler (0x180) originally only answered DHW/setpoint reads sent as
 *   FES_COMFORT (0x100), but impersonating the WPM3 display destabilised the bus
 *   (bus-off after prolonged operation). The 0x100 sender override was removed and
 *   all reads use the normal ComfortSoft sender (0x680), which the Boiler answers
 *   on the CAN B / display connection.
 *
 * Member layout (verified via capture on CAN B / display):
 *   - KESSEL (0x180):  outside temp, DHW actual/setpoint, room setpoints
 *   - MANAGER (0x480): clock, operating mode, EVU lock
 *   - HEIZMODUL (0x500): compressor/defrost state, energy counters
 *   - RAUMFERNFUEHLER_2 (0x401): room actual temperature (0x4ec7), humidity (0x4ec8)
 *
 * See signal_requests_base.h for the base macro definition.
 */

#ifndef SIGNAL_REQUESTS_WPL10AC_H
#define SIGNAL_REQUESTS_WPL10AC_H

#include "config.h"
#include "signal_requests_base.h"

// clang-format off: hand-aligned table, one changed row would reformat all of it (AGENTS.md)
extern const SignalRequest signalRequests[] = {
    SIGNAL_REQUESTS_BASE   // date/time, EVU lock, operating mode, energy counters
    {"WW_ECO",                     FREQ_1MIN,  cm_manager},  // DHW eco mode (was a YAML poller, #98)

    // ========================================================================
    // BOILER / KESSEL (0x180)
    // ========================================================================
    {"AUSSENTEMP",                 FREQ_30S,   cm_kessel},
    {"RUECKLAUFISTTEMP",           FREQ_30S,   cm_kessel},
    {"HILFSKESSELSOLL",            FREQ_30S,   cm_kessel},
    {"KESSELSOLLTEMP",             FREQ_30S,   cm_kessel},
    {"SPEICHERISTTEMP",            FREQ_30S,   cm_kessel},   // DHW actual temperature
    {"SPEICHERSOLLTEMP",           FREQ_10MIN, cm_kessel},
    {"EINSTELL_SPEICHERSOLLTEMP",  FREQ_10MIN, cm_kessel},
    {"EINSTELL_SPEICHERSOLLTEMP2", FREQ_10MIN, cm_kessel},

    // ========================================================================
    // HEATING MODULE (0x500) — compressor/defrost state, verified
    // ========================================================================
    // Fault code of the heat pump module (IWS), decoded via ErrorList (0 = "Keine Stoerung").
    // Raw reads 2026-12-08: 0x500 answers the real code (0x0000, no fault); MANAGER, KESSEL
    // and KESSEL_CANB answer the placeholder 0x00fa on this index, so it is requested here only.
    {"FEHLERMELDUNG",              FREQ_1MIN,  cm_heizmodul},
    {"VERDAMPFERTEMP",             FREQ_30S,   cm_heizmodul},
    {"WPVORLAUFIST",               FREQ_30S,   cm_heizmodul},   // flow temperature, Delta T input
    // Return temperature from the same member: deltaTInputs() only pairs sensors of one
    // measuring circuit (HEIZMODUL = IWS B1/B2). Scan 2026-12-08: 0x0016 answers 25.4 °C.
    // KESSEL RUECKLAUFISTTEMP below stays for its entity/fallback; mixing the circuits
    // (IWS flow + boiler return) is what produced the misleading readings.
    {"RUECKLAUFISTTEMP",           FREQ_30S,   cm_heizmodul},
    {"ABTAUUNGAKTIV",              FREQ_1MIN,  cm_heizmodul},
    {"STARTS_ABTAUUNG",            FREQ_30MIN, cm_heizmodul},
    // 0 while a defrost runs (calculated abtauung_laeuft), the same source the WPL13E uses.
    // Entity history 2026-12-09..11 on the WPL 10 AC: 14 duration->0 windows of 61..189 s and
    // STARTS_ABTAUUNG incremented exactly once per window (14/14); raw reads match the values.
    // ABTAUUNGAKTIV itself is no bool: 0x0061 carries 0x0200 while the compressor runs
    // (raw read 2026-12-08, same finding as on the WPL13E), so the entity stays on its last
    // decodable state; the running defrost is the calculated abtauung_laeuft sensor.
    {"ZEITDAUER_LETZTE_ABTAUUNG",  FREQ_1MIN,  cm_heizmodul},

    // ========================================================================
    // ROOM SETPOINTS — single member (MANAGER) to avoid duplicate/-255 entities
    // ========================================================================
    {"RAUMSOLLTEMP_I",             FREQ_30S,   cm_manager},
    {"RAUMSOLLTEMP_NACHT",         FREQ_30S,   cm_manager},

    // ========================================================================
    // ENERGY COUNTERS (HEIZMODUL 0x500) — verified
    // ========================================================================
    SIGNAL_REQUESTS_ENERGY_IWS   // daily and total energy counters (signal_requests_base.h)
};
// clang-format on

extern const size_t SIGNAL_REQUEST_COUNT_VALUE = sizeof(signalRequests) / sizeof(SignalRequest);

#endif // SIGNAL_REQUESTS_WPL10AC_H