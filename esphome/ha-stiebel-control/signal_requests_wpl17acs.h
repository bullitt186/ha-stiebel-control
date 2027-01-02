/*
 * Signal Request Table — WPL17 ACS Heat Pump (inverter, WPM4 firmware 449-08)
 *
 * The WPL17 ACS is the inverter sibling of the WPL17 ICS classic. It uses the
 * same two-bus layout and CAN-B member addresses as the WPL17 ICS (verified on
 * real hardware, CAN-B X1.2 50 kbps):
 *   KESSEL_CANB   0x201 — Speicher-Ist/Soll-Temp, Raum-Soll-Temp, Heizkurve
 *   MANAGER       0x480 — Programm-Schalter, Sommerbetrieb, WP-Status
 *   HEIZMODUL     0x500 — Verdichter, Vorlauf/Ruecklauf
 *   HEIZMODUL_WPL 0x514 — inverter/compressor data + energy counters
 *
 * To use the WPL17 ACS with this project, connect to CAN-B and set
 * `can_bit_rate: 50kbps` in heatingpump.yaml substitutions.
 *
 * DIFFERENCES FROM THE WPL17 ICS (signal_requests_wpl17.h):
 *  - The inverter data lives on HEIZMODUL_WPL (0x514), not on the KESSEL:
 *    hot gas temp, high/low pressure, defrost starts/duration, aux-heater and
 *    compressor runtimes, compressor starts. These rows come from the WPL-A 07
 *    table (signal_requests_wpla7.h), the closest inverter analog.
 *  - Pressure scaling: on this hardware ANZEIGE_HOCHDRUCK (0x07a6) raw 2217 =
 *    21.59 bar and ANZEIGE_NIEDERDRUCK (0x07a7) raw 1015 = ~10.15 bar, i.e. the
 *    et_cent_val (/100) path in ElsterTable.h is correct for the ACS. The WPL17
 *    ICS profile uses et_dec_val (/10) and must NOT be used for this hardware.
 *  - Compressor starts: VERDICHTER_STARTS_K_4EF0 (0x4ef0, thousands) +
 *    VERDICHTER_STARTS_4EF1 (0x4ef1, remainder) on 0x514, confirmed against the
 *    WPM display (8225 -> 8302 over one week). The pairing is handled by
 *    wpm_display_counters.h, keyed on member 0x514.
 *
 * VERIFIED ON REAL HARDWARE (WPL17 ACS, CAN-B, 50 kbps):
 *  - All WPL17 ICS rows below (same members, same registers).
 *  - HEISSGAS_TEMP (0x0265) raw 580 = 58.0 °C (display 56.4 °C, close).
 *  - ANZEIGE_HOCHDRUCK (0x07a6) raw 2217 = 21.59 bar (display 21.59 bar).
 *  - ANZEIGE_NIEDERDRUCK (0x07a7) raw 1015 = ~10.15 bar.
 *  - VERDICHTER_STARTS_K_4EF0 (0x4ef0) + VERDICHTER_STARTS_4EF1 (0x4ef1):
 *    display 8225 -> 8302 over one week, CAN 8/302 -> 8/302.
 *  - STARTS_ABTAUUNG (0x0806) raw 3003 = 3003 defrost starts (display 2984 -> 3003).
 *
 * PLAUSIBLE (raw value seen, meaning inferred from the WPL-A analog):
 *  - LAUFZEIT_VD_HEIZEN (0x4efb) raw 7084 h, LAUFZEIT_VD_WW (0x4efd) raw 2078 h,
 *    LAUFZEIT_VD_ABTAUEN (0x4f06) raw 76 h.
 *  - LAUFZEIT_DHC1 (0x0259) raw 53, LAUFZEIT_DHC2 (0x025a) raw 49,
 *    LZ_DHC12 (0x0805) raw 441.
 *
 * NOT YET POLLING (unconfirmed on this hardware — add and test, -255 -> remove):
 *  - WP_WASSERVOLUMENSTROM (0x02e2) raw 0 seen, meaning unconfirmed.
 *  - ZEITDAUER_LETZTE_ABTAUUNG (0x0807) raw 4 on 0x514, unit unclear; the
 *    WPL-A analog reads it from 0x514 with et_hours semantics.
 *  - Inverter internals (SPANNUNG_INVERTER, STROM_INVERTER, EXV_OEFFNUNGSGRAD,
 *    superheat values, bypass valve, ...) — not yet read on this hardware.
 *
 * UNSUPPORTED (returned 0x8000 on this hardware, do NOT poll):
 *  - 0x514/0x063E, 0x500/0x05a5, 0x500/0x05a7, 0x500/0x05a8, 0x500/0x05a9,
 *    0x500/0x01c4, 0x480/0x01c4, 0x500/0x01cb, 0x480/0x01cb.
 */

#ifndef SIGNAL_REQUESTS_WPL17ACS_H
#define SIGNAL_REQUESTS_WPL17ACS_H

#include "config.h"
#include "signal_requests_base.h"

extern const SignalRequest signalRequests[] = {
    SIGNAL_REQUESTS_BASE  // Datum/Uhrzeit, EVU-Sperre, Betriebsart, Energiezähler
    {"WW_ECO",                           FREQ_1MIN,  cm_manager      }, // DHW eco mode (was a YAML poller, #98)

    // ========================================================================
    // WPL17 ACS (CAN-B): KESSEL_CANB (0x201) — Speicher/Raum/Heizkurve/Aussentemp
    // Same layout as the WPL17 ICS; verified on both.
    // ========================================================================
    {"AUSSENTEMP",                       FREQ_30S,   cm_kessel       }, // Aussentemperatur liegt auf dem Kessel (0x180), nicht auf KESSEL_CANB
    {"SPEICHERISTTEMP",                  FREQ_30S,   cm_kessel_canb  },
    {"SPEICHERSOLLTEMP",                 FREQ_1MIN,  cm_kessel_canb  },
    {"EINSTELL_SPEICHERSOLLTEMP",        FREQ_1MIN,  cm_kessel_canb  },
    {"RAUMSOLLTEMP_I",                   FREQ_1MIN,  cm_kessel_canb  }, // Komforttemperatur
    {"RAUMSOLLTEMP_NACHT",               FREQ_1MIN,  cm_kessel_canb  }, // Eco-Temperatur
    {"HEIZKURVE",                        FREQ_10MIN, cm_kessel_canb  }, // Steigung (et_cent_val, 0.40)

    // --- OPTIONAL: Werte, die das Geraet evtl. liefert (testen, -255 -> auskommentieren) ---
    {"VORLAUFSOLLTEMP",                  FREQ_10MIN, cm_kessel       }, // berechnete Vorlauf-Solltemperatur
    {"HZK_PUMPE",                        FREQ_30S,   cm_kessel       }, // Heizkreis-Pumpe an/aus (0/1)
    {"PUMPENSTATUS",                     FREQ_30S,   cm_kessel       }, // Bitfeld: welche Pumpe läuft
    {"HEIZKREIS_STATUS",                 FREQ_30S,   cm_kessel       }, // Bitfeld Heizkreis-Status
    {"WW_ECO",                           FREQ_1MIN,  cm_kessel       }, // WW-Eco (reduzierte WW-Temp)
    {"ERTRAG_AKT",                       FREQ_30S,   cm_kessel       }, // aktuelle Wärmeleistung (W)
    {"ERTRAG_TAG_W",                     FREQ_10MIN, cm_kessel       }, // Wärmeertrag heute (Wh-Anteil)
    {"ERTRAG_TAG_KW",                    FREQ_10MIN, cm_kessel       }, // Wärmeertrag heute (kWh-Anteil)

    // ========================================================================
    // WPL17 ACS (CAN-B): MANAGER (0x480) — Betriebsmodus + Speicher/Raum/Heizkurve
    // Same layout as the WPL17 ICS; verified on both.
    // ========================================================================
    {"PROGRAMMSCHALTER",                 FREQ_1MIN,  cm_manager      }, // Automatik/Tagbetrieb/etc.
    {"SOMMERBETRIEB",                    FREQ_1MIN,  cm_manager      }, // Heizung aus, nur WW (on/off)
    {"WP_STATUS",                        FREQ_30S,   cm_manager      }, // Bitfeld Betriebsstatus (Verdichter/Heiz/WW/Kühl) ✓
    {"ANTILEGIONELLEN",                  FREQ_1MIN,  cm_manager      }, // Legionellenschutz aktiv ✓ (0)

    // ========================================================================
    // WPL17 ACS (CAN-B): HEIZMODUL (0x500) — Energien + Vorlauf/Ruecklauf/Verdichter
    // Same layout as the WPL17 ICS; verified on both.
    // ========================================================================
    {"WPVORLAUFIST",                     FREQ_30S,   cm_heizmodul    },
    {"RUECKLAUFISTTEMP",                 FREQ_30S,   cm_heizmodul    },
    {"VERDICHTER",                       FREQ_30S,   cm_heizmodul    },

    // Energie-Register (MWh = et_double_val, kWh = separate Register).
    // Die kombinierten "Gesamt kWh" berechneten Sensoren (MWh*1000+kWh) werden
    // in energy.h aus diesen Werten abgeleitet.
    {"EL_AUFNAHMELEISTUNG_HEIZ_SUM_MWH", FREQ_1MIN,  cm_heizmodul_wpl},
    {"EL_AUFNAHMELEISTUNG_HEIZ_SUM_KWH", FREQ_1MIN,  cm_heizmodul_wpl},
    {"EL_AUFNAHMELEISTUNG_WW_SUM_MWH",   FREQ_1MIN,  cm_heizmodul_wpl},
    {"EL_AUFNAHMELEISTUNG_WW_SUM_KWH",   FREQ_1MIN,  cm_heizmodul_wpl},
    {"WAERMEERTRAG_HEIZ_SUM_MWH",        FREQ_1MIN,  cm_heizmodul_wpl},
    {"WAERMEERTRAG_HEIZ_SUM_KWH",        FREQ_1MIN,  cm_heizmodul_wpl},
    {"WAERMEERTRAG_WW_SUM_MWH",          FREQ_1MIN,  cm_heizmodul_wpl},
    {"WAERMEERTRAG_WW_SUM_KWH",          FREQ_1MIN,  cm_heizmodul_wpl},

    // --- AKTUELLE ELEKTRISCHE LEISTUNG (W): aus feinen Tageszählern (Wh) abgeleitet ---
    // Diese Wh-Zähler werden alle 30s gelesen; aus der Differenz pro Zeit berechnet
    // energy.h den berechneten Sensor "Aktuelle elektrische Leistung" (W).
    {"EL_AUFNAHMELEISTUNG_HEIZ_TAG_WH",  FREQ_30S,   cm_heizmodul_wpl},
    {"EL_AUFNAHMELEISTUNG_HEIZ_TAG_KWH", FREQ_30S,   cm_heizmodul_wpl},
    {"EL_AUFNAHMELEISTUNG_WW_TAG_WH",    FREQ_30S,   cm_heizmodul_wpl},
    {"EL_AUFNAHMELEISTUNG_WW_TAG_KWH",   FREQ_30S,   cm_heizmodul_wpl},
    {"WAERMEERTRAG_HEIZ_TAG_WH",         FREQ_30S,   cm_heizmodul_wpl},
    {"WAERMEERTRAG_HEIZ_TAG_KWH",        FREQ_30S,   cm_heizmodul_wpl},
    {"WAERMEERTRAG_WW_TAG_WH",           FREQ_30S,   cm_heizmodul_wpl},
    {"WAERMEERTRAG_WW_TAG_KWH",          FREQ_30S,   cm_heizmodul_wpl},

    // ========================================================================
    // WPL17 ACS (CAN-B): HEIZMODUL_WPL (0x514) — Inverter/Verdichter/Kältekreis
    // Rows from the WPL-A 07 table (signal_requests_wpla7.h), the closest inverter
    // analog. Only rows confirmed or plausible on this hardware are active; the
    // rest stay commented out until tested (see header).
    // ========================================================================
    {"HEISSGAS_TEMP",                    FREQ_30S,   cm_heizmodul_wpl}, // 0x0265 hot gas temp (raw 580 = 58.0 °C) ✓
    {"ANZEIGE_HOCHDRUCK",                FREQ_30S,   cm_heizmodul_wpl}, // 0x07a6 high pressure, /100 bar (raw 2217 = 21.59 bar) ✓
    {"ANZEIGE_NIEDERDRUCK",              FREQ_30S,   cm_heizmodul_wpl}, // 0x07a7 low pressure, /100 bar (raw 1015 = ~10.15 bar) ✓
    {"STARTS_ABTAUUNG",                  FREQ_10MIN, cm_heizmodul_wpl}, // 0x0806 defrost starts (raw 3003) ✓
    // Poll the thousands; its reply requests the remainder immediately (fresh pair), as for wpl9.
    {"VERDICHTER_STARTS_K_4EF0",         FREQ_10MIN, cm_heizmodul_wpl}, // 0x4ef0 compressor starts (thousands, 0x4ef1 follows) ✓
    {"LAUFZEIT_VD_HEIZEN",               FREQ_10MIN, cm_heizmodul_wpl}, // 0x4efb compressor heating runtime (raw 7084 h)
    {"LAUFZEIT_VD_WW",                   FREQ_10MIN, cm_heizmodul_wpl}, // 0x4efd compressor DHW runtime (raw 2078 h)
    {"LAUFZEIT_VD_ABTAUEN",              FREQ_10MIN, cm_heizmodul_wpl}, // 0x4f06 compressor defrost runtime (raw 76 h)
    {"LAUFZEIT_DHC1",                    FREQ_10MIN, cm_heizmodul_wpl}, // 0x0259 aux heater 1 runtime (raw 53)
    {"LAUFZEIT_DHC2",                    FREQ_10MIN, cm_heizmodul_wpl}, // 0x025a aux heater 2 runtime (raw 49)
    {"LZ_DHC12",                         FREQ_10MIN, cm_heizmodul_wpl}, // 0x0805 aux heater 1+2 runtime (raw 441)

    // --- NOT YET POLLING: unconfirmed on this hardware — activate and test, -255/0x8000 -> remove ---
    // {"WP_WASSERVOLUMENSTROM",          FREQ_1MIN,  cm_heizmodul_wpl }, // 0x02e2 raw 0 seen, meaning unconfirmed
    // {"ZEITDAUER_LETZTE_ABTAUUNG",      FREQ_10MIN, cm_heizmodul_wpl }, // 0x0807 raw 4, unit unclear
    // Inverter internals (not yet read on this hardware):
    // {"SPANNUNG_INVERTER",              FREQ_1MIN,  cm_heizmodul_wpl }, // 0x06b1 V
    // {"STROM_INVERTER",                 FREQ_1MIN,  cm_heizmodul_wpl }, // 0x06b2 A
    // {"EXV_OEFFNUNGSGRAD",              FREQ_1MIN,  cm_heizmodul_wpl }, // 0x07ca %
    // {"SOLLWERT_UEBERHITZUNG",          FREQ_1MIN,  cm_heizmodul_wpl }, // 0x07f3 K
    // {"ISTWERT_UEBERHITZUNG_VERDAMPFER",FREQ_1MIN,  cm_heizmodul_wpl }, // 0x07f4 K
};

extern const size_t SIGNAL_REQUEST_COUNT_VALUE = sizeof(signalRequests) / sizeof(SignalRequest);

#endif  // SIGNAL_REQUESTS_WPL17ACS_H
