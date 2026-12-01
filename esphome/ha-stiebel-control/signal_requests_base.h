/*
 * Universal Signal Requests — Base Set
 *
 * These signals exist on all Stiebel Eltron heat pumps that use the Elster
 * CAN protocol. Include this file in every model-specific signal request file
 * via the SIGNAL_REQUESTS_BASE macro to avoid duplication.
 *
 * Usage in your model file (e.g. signal_requests_wpl13e.h):
 *
 *   #include "signal_requests_base.h"
 *
 *   static const SignalRequest signalRequests[] = {
 *       SIGNAL_REQUESTS_BASE          // universal signals
 *       {"YOUR_MODEL_SIGNAL", FREQ_30S, cm_manager},  // model-specific
 *   };
 *   #define SIGNAL_REQUEST_COUNT (sizeof(signalRequests) / sizeof(SignalRequest))
 *
 * Notes:
 * - cm_other queries all three main CAN members (kessel, manager, heizmodul).
 *   Use it when the responding member varies by heat pump model.
 * - Energy counter signals are included here because COP calculations in
 *   energy.h depend on them universally. If a model lacks them,
 *   the signals simply never respond and COP stays unpublished — no harm done.
 */

#ifndef SIGNAL_REQUESTS_BASE_H
#define SIGNAL_REQUESTS_BASE_H

#include "model_profile.h"

#if defined(HA_HAS_WPM_DISPLAY_COUNTERS)
#define ELECTRIC_ENERGY_MEMBER cm_heizmodul_wpl
#define THERMAL_ENERGY_MEMBER  cm_heizmodul_wpl
#else
#define ELECTRIC_ENERGY_MEMBER cm_heizmodul
#define THERMAL_ENERGY_MEMBER  cm_heizmodul
#endif

#define SIGNAL_REQUESTS_BASE                                                                                                                                                                                                              \
                                                                                                                                                                                                                                          \
    /* -------------------------------------------------------------------- */                                                                                                                                                            \
    /* DATE AND TIME                                                         */                                                                                                                                                           \
    /* -------------------------------------------------------------------- */                                                                                                                                                            \
    {"JAHR", FREQ_1MIN, cm_manager},                                                                                                                                                                                                      \
        {"MONAT", FREQ_1MIN, cm_manager},                                                                                                                                                                                                 \
        {"TAG", FREQ_1MIN, cm_manager},                                                                                                                                                                                                   \
        {"STUNDE", FREQ_1MIN, cm_manager},                                                                                                                                                                                                \
        {"MINUTE", FREQ_1MIN, cm_manager},                                                                                                                                                                                                \
        {"SEKUNDE", FREQ_1MIN, cm_manager},                                                                                                                                                                                               \
                                                                                                                                                                                                                                          \
        /* -------------------------------------------------------------------- */ /* OPERATING STATE                                                       */ /* -------------------------------------------------------------------- */ \
        {"EVU_SPERRE_AKTIV", FREQ_1MIN, cm_manager},                                                                                                                                                                                      \
        {"PROGRAMMSCHALTER", FREQ_10MIN, cm_manager},                                                                                                                                                                                     \
        {"SOMMERBETRIEB", FREQ_1MIN, cm_manager},                                                                                                                                                                                         \
        {"VERDICHTER", FREQ_30S, cm_heizmodul},                                                                                                                                                                                           \
                                                                                                                                                                                                                                          \
        /* -------------------------------------------------------------------- */ /* ENERGY COUNTERS — required for COP calculations                      */ /* -------------------------------------------------------------------- */  \
        {"EL_AUFNAHMELEISTUNG_HEIZ_SUM_MWH", FREQ_10MIN, ELECTRIC_ENERGY_MEMBER},                                                                                                                                                         \
        {"EL_AUFNAHMELEISTUNG_WW_SUM_MWH", FREQ_10MIN, ELECTRIC_ENERGY_MEMBER},                                                                                                                                                           \
        {"WAERMEERTRAG_WW_SUM_MWH", FREQ_10MIN, THERMAL_ENERGY_MEMBER},                                                                                                                                                                   \
        {"WAERMEERTRAG_HEIZ_SUM_MWH", FREQ_10MIN, THERMAL_ENERGY_MEMBER},                                                                                                                                                                 \
        {"WAERMEERTRAG_2WE_WW_SUM_MWH", FREQ_10MIN, THERMAL_ENERGY_MEMBER},                                                                                                                                                               \
        {"WAERMEERTRAG_2WE_HEIZ_SUM_MWH", FREQ_10MIN, THERMAL_ENERGY_MEMBER},

// Daily and total energy counters of the heat pump module (IWS), in kWh and Wh. Used by models
// whose HEIZMODUL answers them (wpl9, wpl10ac, wpl13e/wpl18e); one definition for all (#101).
#define SIGNAL_REQUESTS_ENERGY_IWS                                                \
    {"EL_AUFNAHMELEISTUNG_HEIZ_SUM_KWH", FREQ_10MIN, ELECTRIC_ENERGY_MEMBER},     \
        {"EL_AUFNAHMELEISTUNG_HEIZ_TAG_WH", FREQ_10MIN, ELECTRIC_ENERGY_MEMBER},  \
        {"EL_AUFNAHMELEISTUNG_HEIZ_TAG_KWH", FREQ_10MIN, ELECTRIC_ENERGY_MEMBER}, \
        {"EL_AUFNAHMELEISTUNG_WW_SUM_KWH", FREQ_10MIN, ELECTRIC_ENERGY_MEMBER},   \
        {"EL_AUFNAHMELEISTUNG_WW_TAG_WH", FREQ_10MIN, ELECTRIC_ENERGY_MEMBER},    \
        {"EL_AUFNAHMELEISTUNG_WW_TAG_KWH", FREQ_10MIN, ELECTRIC_ENERGY_MEMBER},   \
        {"WAERMEERTRAG_HEIZ_SUM_KWH", FREQ_10MIN, THERMAL_ENERGY_MEMBER},         \
        {"WAERMEERTRAG_HEIZ_TAG_WH", FREQ_10MIN, THERMAL_ENERGY_MEMBER},          \
        {"WAERMEERTRAG_HEIZ_TAG_KWH", FREQ_10MIN, THERMAL_ENERGY_MEMBER},         \
        {"WAERMEERTRAG_WW_SUM_KWH", FREQ_10MIN, THERMAL_ENERGY_MEMBER},           \
        {"WAERMEERTRAG_WW_TAG_WH", FREQ_10MIN, THERMAL_ENERGY_MEMBER},            \
        {"WAERMEERTRAG_WW_TAG_KWH", FREQ_10MIN, THERMAL_ENERGY_MEMBER},

#endif // SIGNAL_REQUESTS_BASE_H
