#include "catch2/catch_amalgamated.hpp"
#include "../esphome/ha-stiebel-control/elster/NTypes.h"
#include "../esphome/ha-stiebel-control/elster/NUtils.h"
#include "../esphome/ha-stiebel-control/elster/ElsterTable.h"
#include "../esphome/ha-stiebel-control/elster/KElsterTable.h"

// ============================================================================
// SetValueType
// ============================================================================
TEST_CASE("SetValueType: 0x8000 sentinel returns -255", "[kelster]") {
    char val[32];
    SetValueType(val, et_dec_val, 0x8000);
    CHECK(std::string(val) == "-255");
}
TEST_CASE("SetValueType: et_dec_val formats with 1 decimal", "[kelster]") {
    char val[32];
    SetValueType(val, et_dec_val, 0x00C8); // 200 raw = 20.0°C
    CHECK(std::string(val) == "20.0");
}
TEST_CASE("SetValueType: et_dec_val negative value", "[kelster]") {
    char val[32];
    // -5.0 → signed short -50 → cast to unsigned short = 0xFFCE
    SetValueType(val, et_dec_val, (unsigned short)(short)(-50));
    CHECK(std::string(val) == "-5.0");
}
TEST_CASE("SetValueType: et_cent_val formats with 2 decimals", "[kelster]") {
    char val[32];
    SetValueType(val, et_cent_val, 314); // 3.14
    CHECK(std::string(val) == "3.14");
}
TEST_CASE("SetValueType: et_mil_val formats with 3 decimals", "[kelster]") {
    char val[32];
    SetValueType(val, et_mil_val, 1000); // 1.000
    CHECK(std::string(val) == "1.000");
}
TEST_CASE("VD runtime counters report whole hours without decimal scaling", "[kelster][runtime]") {
    char val[32];
    for (const auto& sample : {std::pair<unsigned short, const char*>{6129, "6129"},
                              {2803, "2803"}, {0, "0"}, {40000, "40000"}, {65535, "65535"}}) {
        for (unsigned short index = 0x07fc; index <= 0x0801; ++index) {
            const ElsterIndex* ei = GetElsterIndex(index);
            REQUIRE(ei != nullptr);
            SetValueType(val, ei->Type, sample.first);
            CHECK(std::string(val) == sample.second);
        }
    }
    // Existing fractional measurements still use their original decoder.
    SetValueType(val, et_mil_val, 6129);
    CHECK(std::string(val) == "6.129");
    CHECK(std::string(ElsterTypeToName(et_hours)) == "et_hours");
}
TEST_CASE("VD runtime unavailable marker is preserved", "[kelster][runtime]") {
    char val[32];
    SetValueType(val, GetElsterIndex("LZ_VERD_1_HEIZBETRIEB")->Type, 0x8000);
    CHECK(std::string(val) == "-255");
}
TEST_CASE("SetValueType: 0x9000 (function off) is no number on numeric types", "[kelster]") {
    char val[32];
    const unsigned char numericTypes[] = {et_dec_val, et_cent_val, et_mil_val};
    for (unsigned char type : numericTypes) {
        SetValueType(val, type, 0x9000);
        CHECK(std::string(val).empty());
    }
}
TEST_CASE("SetValueType: 0x9000 is unchanged on the other types", "[kelster]") {
    char val[32];
    SetValueType(val, et_default, 0x9000);
    CHECK(std::string(val) == "-28672");
    SetValueType(val, et_hours, 0x9000);          // 36864 h is a valid counter value
    CHECK(std::string(val) == "36864");
    SetValueType(val, et_little_endian, 0x9000);  // byte-swapped: 0x0090
    CHECK(std::string(val) == "144");
    SetValueType(val, et_bool, 0x9000);
    CHECK(std::string(val) == "?");
}
TEST_CASE("SetValueType: et_byte signed", "[kelster]") {
    char val[32];
    SetValueType(val, et_byte, 255); // signed char 255 = -1
    CHECK(std::string(val) == "-1");
}
TEST_CASE("SetValueType: et_bool on", "[kelster]") {
    char val[32];
    SetValueType(val, et_bool, 1);
    CHECK(std::string(val) == "on");
}
TEST_CASE("SetValueType: et_bool off", "[kelster]") {
    char val[32];
    SetValueType(val, et_bool, 0);
    CHECK(std::string(val) == "off");
}
TEST_CASE("SetValueType: et_bool unknown", "[kelster]") {
    char val[32];
    SetValueType(val, et_bool, 42);
    CHECK(std::string(val) == "?");
}
TEST_CASE("SetValueType: et_little_bool on", "[kelster]") {
    char val[32];
    SetValueType(val, et_little_bool, 0x0100);
    CHECK(std::string(val) == "on");
}
TEST_CASE("SetValueType: et_little_bool off", "[kelster]") {
    char val[32];
    SetValueType(val, et_little_bool, 0);
    CHECK(std::string(val) == "off");
}
TEST_CASE("SetValueType: et_little_bool accepts 0x0001 as on", "[kelster]") {
    char val[32];
    SetValueType(val, et_little_bool, 0x0001);
    CHECK(std::string(val) == "on");
    SetValueType(val, et_bool, 0x0100);
    CHECK(std::string(val) == "on");
}
TEST_CASE("SetValueType: et_zeit formats HH:MM", "[kelster]") {
    char val[32];
    // Value = (hour) | (minute << 8) — hour in low byte, minute in high byte
    SetValueType(val, et_zeit, (unsigned short)(14 | (30 << 8)));
    CHECK(std::string(val) == "14:30");
}
TEST_CASE("SetValueType: et_datum formats DD.MM.", "[kelster]") {
    char val[32];
    // Value = (day << 8) | month
    SetValueType(val, et_datum, (unsigned short)((15 << 8) | 6));
    CHECK(std::string(val) == "15.06.");
}
TEST_CASE("SetValueType: et_dev_nr below 0x80 adds 1", "[kelster]") {
    char val[32];
    SetValueType(val, et_dev_nr, 0);
    CHECK(std::string(val) == "1");
}
TEST_CASE("SetValueType: et_dev_nr >= 0x80 returns --", "[kelster]") {
    char val[32];
    SetValueType(val, et_dev_nr, 0x80);
    CHECK(std::string(val) == "--");
}
TEST_CASE("SetValueType: et_dev_id formats N-NN", "[kelster]") {
    char val[32];
    SetValueType(val, et_dev_id, (unsigned short)((2 << 8) | 5));
    CHECK(std::string(val) == "2-05");
}
TEST_CASE("SetValueType: et_default formats as signed int", "[kelster]") {
    char val[32];
    SetValueType(val, et_default, (unsigned short)(short)(-1));
    CHECK(std::string(val) == "-1");
}
TEST_CASE("SetValueType: et_err_status takes the fault number from the high byte", "[kelster][fault]") {
    char val[32];
    // Seen on a WPL 18 E (WPMW II) during high-pressure stops
    SetValueType(val, et_err_status, 0x1D00);   // HEIZMODUL
    CHECK(std::string(val) == "HD-SENSOR-MAX");
    SetValueType(val, et_err_status, 0x0400);   // HEIZMODUL, one second before 0x1D00
    CHECK(std::string(val) == "Hochdruck");
    SetValueType(val, et_err_status, 0x1D45);   // 0x601 (WPM II) at the same time
    CHECK(std::string(val) == "HD-SENSOR-MAX");
    // WPM II without a fault: 0x45 in the low byte only
    SetValueType(val, et_err_status, 0x0045);
    CHECK(std::string(val) == "Keine Stoerung");
    SetValueType(val, et_err_status, 0x0000);
    CHECK(std::string(val) == "Keine Stoerung");
    // Unknown fault numbers show the number, not the raw word
    SetValueType(val, et_err_status, 0x6345);
    CHECK(std::string(val) == "ERR 99");
}
TEST_CASE("SetValueType: et_err_nr keeps the code as is (fault list)", "[kelster][fault]") {
    char val[32];
    SetValueType(val, et_err_nr, 0x001d);
    CHECK(std::string(val) == "HD-SENSOR-MAX");
    SetValueType(val, et_err_nr, 0x0004);
    CHECK(std::string(val) == "Hochdruck");
    SetValueType(val, et_err_nr, 0x1D00);
    CHECK(std::string(val) == "ERR 7424");
}
TEST_CASE("SetValueType: et_little_endian swaps bytes", "[kelster]") {
    char val[32];
    // little endian: result = (value >> 8) + 256*(value & 0xff)
    // value = 0x0102 → (0x01) + 256*(0x02) = 1 + 512 = 513
    SetValueType(val, et_little_endian, 0x0102);
    CHECK(std::string(val) == "513");
}

// ============================================================================
// SetDoubleType
// ============================================================================
TEST_CASE("SetDoubleType: et_double_val 3 decimals", "[kelster]") {
    char val[32];
    SetDoubleType(val, et_double_val, 3.141);
    CHECK(std::string(val) == "3.141");
}
TEST_CASE("SetDoubleType: et_triple_val 6 decimals", "[kelster]") {
    char val[32];
    SetDoubleType(val, et_triple_val, 1.234567);
    // sprintf %g may trim trailing zeros — just check prefix
    std::string s(val);
    CHECK(s.find("1.234567") != std::string::npos);
}
TEST_CASE("SetDoubleType: default type uses %g", "[kelster]") {
    char val[32];
    SetDoubleType(val, et_default, 100.0);
    CHECK(std::string(val) == "100");
}

// ============================================================================
// GetElsterType
// ============================================================================
TEST_CASE("GetElsterType: known type name round-trips", "[kelster]") {
    CHECK(GetElsterType("et_dec_val")  == et_dec_val);
    CHECK(GetElsterType("et_bool")     == et_bool);
    CHECK(GetElsterType("et_betriebsart") == et_betriebsart);
}
TEST_CASE("GetElsterType: unknown name returns et_default", "[kelster]") {
    CHECK(GetElsterType("garbage") == et_default);
    CHECK(GetElsterType(nullptr)   == et_default);
}

// ============================================================================
// ElsterTypeToName
// ============================================================================
TEST_CASE("ElsterTypeToName: known index returns name", "[kelster]") {
    CHECK(std::string(ElsterTypeToName(et_dec_val)) == "et_dec_val");
    CHECK(std::string(ElsterTypeToName(et_bool))    == "et_bool");
}
TEST_CASE("ElsterTypeToName: et_err_status round-trips", "[kelster]") {
    CHECK(std::string(ElsterTypeToName(et_err_status)) == "et_err_status");
    CHECK(GetElsterType("et_err_status") == et_err_status);
}
TEST_CASE("ElsterTypeToName: out-of-range returns et_default string", "[kelster]") {
    CHECK(std::string(ElsterTypeToName(999)) == "et_default");
}

// ============================================================================
// GetElsterIndex by name
// ============================================================================
TEST_CASE("GetElsterIndex by name: known signal found", "[kelster]") {
    const ElsterIndex* ei = GetElsterIndex("HYSTERESEZEIT");
    CHECK(std::string(ei->Name) == "HYSTERESEZEIT");
}
TEST_CASE("GetElsterIndex by name: unknown returns INDEX_NOT_FOUND sentinel", "[kelster]") {
    const ElsterIndex* ei = GetElsterIndex("DOES_NOT_EXIST");
    CHECK(std::string(ei->Name) == "INDEX_NOT_FOUND");
}
TEST_CASE("GetElsterIndex by name: cache hit returns same pointer", "[kelster]") {
    const ElsterIndex* a = GetElsterIndex("HYSTERESEZEIT");
    const ElsterIndex* b = GetElsterIndex("HYSTERESEZEIT");
    CHECK(a == b);
}

// ============================================================================
// GetElsterIndex by index
// ============================================================================
TEST_CASE("GetElsterIndex by index: round-trip via HYSTERESEZEIT", "[kelster]") {
    const ElsterIndex* byName = GetElsterIndex("HYSTERESEZEIT");
    const ElsterIndex* byIndex = GetElsterIndex(byName->Index);
    // Both are from the same TU's KElsterTable.cpp, so pointer equality holds here
    CHECK(byIndex == byName);
}
TEST_CASE("ElsterTable: one shared copy, lookups point into it (#56)", "[kelster]") {
    REQUIRE(ElsterTableCount > 3000);
    const ElsterIndex* ei = GetElsterIndex("HYSTERESEZEIT");
    CHECK(ei >= &ElsterTable[0]);
    CHECK(ei < &ElsterTable[0] + ElsterTableCount);
    CHECK(GetElsterIndex((unsigned short)0xDEAD) == &ElsterTable[0]);
    CHECK(std::string(ElsterTable[0].Name) == "INDEX_NOT_FOUND");
    CHECK(BetriebsartListCount == 6);
}
TEST_CASE("GetElsterIndex by index: same result as a linear search for every index", "[kelster]") {
    // The sorted lookup must return the first table row with that index, and row 0 for
    // indices that are not in the table (a raw bus scan asks for all of them).
    for (unsigned idx = 0; idx <= 0xFFFF; idx++) {
        const ElsterIndex* expected = &ElsterTable[0];
        for (size_t i = 0; i < ElsterTableCount; i++)
            if (ElsterTable[i].Index == idx) { expected = &ElsterTable[i]; break; }
        if (GetElsterIndex(static_cast<unsigned short>(idx)) != expected) {
            FAIL("index 0x" << std::hex << idx);
        }
    }
    SUCCEED();
}

TEST_CASE("GetElsterIndex by index: unknown index returns INDEX_NOT_FOUND sentinel", "[kelster]") {
    const ElsterIndex* ei = GetElsterIndex((unsigned short)0xDEAD);
    CHECK(std::string(ei->Name) == "INDEX_NOT_FOUND");
}

// ============================================================================
// TranslateString — round-trip: SetValueType output → TranslateString input
// ============================================================================
TEST_CASE("TranslateString: et_dec_val round-trip 20.0", "[kelster]") {
    char val[32];
    SetValueType(val, et_dec_val, 200); // 200/10 = 20.0
    const char* p = val;
    int result = TranslateString(p, et_dec_val);
    CHECK(result == 200);
}
TEST_CASE("TranslateString: et_dec_val round-trip negative -5.0", "[kelster]") {
    char val[32];
    unsigned short raw = (unsigned short)(short)(-50); // -5.0
    SetValueType(val, et_dec_val, raw);
    const char* p = val;
    int result = TranslateString(p, et_dec_val);
    CHECK((short)result == -50);
}
TEST_CASE("TranslateString: et_bool on → 1", "[kelster]") {
    const char* s = "on";
    CHECK(TranslateString(s, et_bool) == 1);
}
TEST_CASE("TranslateString: et_bool off → 0", "[kelster]") {
    const char* s = "off";
    CHECK(TranslateString(s, et_bool) == 0);
}
TEST_CASE("TranslateString: et_little_bool on → 0x0100", "[kelster]") {
    const char* s = "on";
    CHECK(TranslateString(s, et_little_bool) == 0x0100);
}
TEST_CASE("TranslateString: et_little_bool off → 0", "[kelster]") {
    const char* s = "off";
    CHECK(TranslateString(s, et_little_bool) == 0);
}
TEST_CASE("TranslateString: et_betriebsart Automatik", "[kelster]") {
    const char* s = BetriebsartList[2].Name;
    int result = TranslateString(s, et_betriebsart);
    CHECK(result == 0x0200);  // Valid betriebsart index
}
TEST_CASE("TranslateString: et_default parses integer", "[kelster]") {
    const char* s = "42";
    CHECK(TranslateString(s, et_default) == 42);
}
TEST_CASE("TranslateString: et_default negative", "[kelster]") {
    const char* s = "-1";
    int r = TranslateString(s, et_default);
    CHECK((short)r == -1);
}
TEST_CASE("TranslateString: et_cent_val round-trip 3.14", "[kelster]") {
    // 3.14 * 100 = 314
    const char* s = "3.14";
    CHECK(TranslateString(s, et_cent_val) == 314);
}
TEST_CASE("TranslateString: et_mil_val round-trip 1.000", "[kelster]") {
    const char* s = "1.000";
    CHECK(TranslateString(s, et_mil_val) == 1000);
}
TEST_CASE("TranslateString: et_zeit 14:30", "[kelster]") {
    const char* s = "14:30";
    int r = TranslateString(s, et_zeit);
    // hour in low byte, minute in high byte: (30 << 8) | 14 = 0x1E0E
    CHECK(r == (int)((30 << 8) | 14));
}
TEST_CASE("TranslateString: et_datum 15.06.", "[kelster]") {
    const char* s = "15.06.";
    int r = TranslateString(s, et_datum);
    // (day << 8) | month = (15 << 8) | 6 = 0x0F06
    CHECK(r == (int)((15 << 8) | 6));
}
TEST_CASE("TranslateString: invalid input returns -1", "[kelster]") {
    const char* s = "notanumber";
    CHECK(TranslateString(s, et_dec_val) == -1);
}
TEST_CASE("TranslateString: et_datum invalid day 32 returns -1", "[kelster]") {
    const char* s = "32.01.";
    CHECK(TranslateString(s, et_datum) == -1);
}
TEST_CASE("TranslateString: et_datum Feb 29 returns -1", "[kelster]") {
    const char* s = "29.02.";
    CHECK(TranslateString(s, et_datum) == -1);
}
TEST_CASE("TranslateString: et_zeit 24:00 returns -1 (24:mm only valid when mm==0 but hour<24 required)", "[kelster]") {
    // Code path: Get_Time accepts h==24&&m==0, but TranslateString requires hour<24 to encode.
    // So 24:00 returns -1.
    const char* s = "24:00";
    CHECK(TranslateString(s, et_zeit) == -1);
}
TEST_CASE("TranslateString: et_zeit 24:01 returns -1", "[kelster]") {
    const char* s = "24:01";
    CHECK(TranslateString(s, et_zeit) == -1);
}
TEST_CASE("TranslateString: et_time_domain empty string → 0x8080", "[kelster]") {
    const char* s = "";
    CHECK(TranslateString(s, et_time_domain) == 0x8080);
}
TEST_CASE("TranslateString: et_time_domain valid range", "[kelster]") {
    const char* s = "08:00-16:00";
    int r = TranslateString(s, et_time_domain);
    CHECK(r > 0);
}
TEST_CASE("TranslateString: leading spaces are skipped", "[kelster]") {
    const char* s = "   42";
    CHECK(TranslateString(s, et_default) == 42);
}

// ============================================================================
// WPL-A 07 (PR 2, #129): types of existing rows, checked on the display.
// Expected texts come from the display check of 2026-11-20/22 (plan/display-check.csv,
// docs/display-menue.md in the control repo): raw scan value or display value x scale.
// Other models keep the upstream rows.
// ============================================================================
namespace {
struct TypeCase { unsigned short index; const char* name; unsigned short raw; const char* text; };
}

#if defined(HA_CONTROLLER_WPLA)
TEST_CASE("WPL-A 07: corrected types decode the displayed values", "[kelster][wpla7]") {
    const TypeCase cases[] = {
        {0x07a6, "ANZEIGE_HOCHDRUCK", 2166, "21.66"},                      // scan raw 2166, display 21.44 bar
        {0x07a7, "ANZEIGE_NIEDERDRUCK", 569, "5.69"},                      // scan raw 569, display 5.72 bar
        {0x07a9, "VERDAMPFERISTTEMP_KOMPENSIERT", 56, "5.6"},              // scan raw 56, display 5.6 C
        {0x033d, "INTEGRAL_REGELABWEICHUNG", 9, "0.9"},                    // display 0.9 K
        {0x07ca, "EXV_OEFFNUNGSGRAD", 277, "27.7"},                        // display 27.7 %
        {0x07f4, "ISTWERT_UEBERHITZUNG_VERDAMPFER", (unsigned short)(short)-20, "-2.0"},  // display -2.0 K
        {0x07f6, "VORSTEUER_OEFFNUNGSGRAD", 288, "28.8"},                  // display 28.8 %
        {0x07f7, "P_ANTEIL_EXV", 100, "1.00"},                             // display P-Faktor 1.00
        {0x07f8, "I_ANTEIL_EXV", 94, "0.94"},                              // display I-Faktor 0.94
        {0x07f9, "D_ANTEIL_EXV", 100, "1.00"},                             // display D-Faktor 1.00
        {0x4f2b, "STEIGUNG_HEIZKURVE", 40, "0.40"},                        // display 0.40, raw 40
        {0x4fac, "VERDICHTERDREHZAHLGRENZE", 1028, "1028"},                // display 1028, plain integer
        {0x4f28, "ANTILEGIONELLENBEHANDLUNG", 0x0001, "on"},               // display EIN
        {0x02e2, "WP_WASSERVOLUMENSTROM", 100, "10.0"},                    // display 10.0 l/min
        {0x0a36, "FROSTSCHUTZTEMPERATUR", 583, "58.3"},                    // scan 58.3 C
        {0x0a37, "VERFLUESSIGER_TEMP_WPLA", 474, "47.4"},                  // display 47.4 C
        {0x0a39, "OELSUMPFTEMP", 792, "79.2"},                             // display 79.2 C
    };
    for (const TypeCase& c : cases) {
        INFO("index " << std::hex << c.index << " " << c.name);
        const ElsterIndex* ei = GetElsterIndex(c.index);
        REQUIRE(ei != nullptr);
        CHECK(std::string(ei->Name) == c.name);
        char val[32];
        SetValueType(val, ei->Type, c.raw);
        CHECK(std::string(val) == c.text);
    }
    char off[32];
    SetValueType(off, GetElsterIndex(0x4f28)->Type, 0);
    CHECK(std::string(off) == "off");
}

TEST_CASE("WPL-A 07: corrected rows carry the units of the display", "[kelster][wpla7]") {
    struct MetaCase { unsigned short index; const char* unit; };
    const MetaCase cases[] = {
        {0x07a6, "bar"}, {0x07a7, "bar"}, {0x07a9, "\xC2\xB0" "C"}, {0x07ca, "%"}, {0x07f6, "%"}, {0x07f4, "K"},
        {0x02e2, "l/min"}, {0x0a36, "\xC2\xB0" "C"}, {0x0a37, "\xC2\xB0" "C"}, {0x0a39, "\xC2\xB0" "C"},
    };
    for (const MetaCase& c : cases) {
        INFO("index " << std::hex << c.index);
        const ElsterMeta* m = GetElsterMeta(GetElsterIndex(c.index));
        REQUIRE(m != nullptr);
        CHECK(std::string(m->unit) == c.unit);
    }
    CHECK(std::string(GetElsterMeta(GetElsterIndex(0x07a6))->haDeviceClass) == "pressure");
    CHECK(std::string(GetElsterMeta(GetElsterIndex(0x07a7))->haDeviceClass) == "pressure");
    const ElsterMeta* leg = GetElsterMeta(GetElsterIndex(0x4f28));
    REQUIRE(leg != nullptr);
    CHECK(std::string(leg->haComponent) == "binary_sensor");
}
#else
TEST_CASE("other models keep the upstream types of the rows corrected for the WPL-A 07", "[kelster][wpla7]") {
    // Upstream main (4b18bc1): type 0 = et_default without metadata
    // A row that a model does not have (the WPL family rows are not in every table) has nothing to keep.
    struct Keep { unsigned short index; unsigned type; };
#if defined(HA_CONTROLLER_WPMW2)
    const unsigned t07a6 = et_cent_val, t07a9 = et_dec_val;   // WPMW II rows
#elif defined(HA_CONTROLLER_WPL9)
    const unsigned t07a6 = et_cent_val, t07a9 = et_default;  // pressures in bar (#195)
#else
    const unsigned t07a6 = et_dec_val, t07a9 = et_default;
#endif
    const Keep keep[] = {
        {0x033d, et_default}, {0x07ca, et_default}, {0x07f6, et_default}, {0x07f7, et_default},
        {0x07f8, et_default}, {0x07f9, et_default}, {0x4f28, et_default},
        {0x4f2b, et_dec_val}, {0x4fac, et_dec_val},
        {0x02e2, et_default}, {0x0a36, et_default}, {0x0a37, et_default}, {0x0a39, et_default},
        {0x07a6, t07a6}, {0x07a7, t07a6}, {0x07a9, t07a9}, {0x07f4, t07a9},
    };
    for (const Keep& k : keep) {
        INFO("index " << std::hex << k.index);
        const ElsterIndex* ei = GetElsterIndex(k.index);
        if (ei->Index != k.index) continue;   // not in this model's table
        CHECK(ei->Type == k.type);
    }
}
#endif

TEST_CASE("FESTWERT (0x01c0) decodes as a tenths setpoint (#135)", "[kelster]") {
    // WPMW II (TTL 33) answers raw 0x0195 after 40.5 °C was set on the display.
    const ElsterIndex* ei = GetElsterIndex((unsigned short)0x01c0);
    REQUIRE(std::string(ei->Name) == "FESTWERT");
    char val[32];
    SetValueType(val, ei->Type, 0x0195);
    CHECK(std::string(val) == "40.5");
    SetValueType(val, ei->Type, 0x0000);  // fixed-value mode off
    CHECK(std::string(val) == "0.0");
}

// ============================================================================
// WPC 7 (#185): refrigerant pressures in tenths of bar, checked on the display
// (DHW 35.7 / 8.6 bar, heating 21.1 / 6.8 bar).
// ============================================================================
#if HA_MODEL_ID == HA_MODEL_ID_wpc7
TEST_CASE("WPC 7: refrigerant pressures decode the displayed values in bar", "[kelster][wpc7]") {
    const TypeCase cases[] = {
        {0x0268, "MASCHINENDRUCK",        357, "35.7"},
        {0x07a5, "MESSSTROM_NIEDERDRUCK", 86,  "8.6" },
        {0x0268, "MASCHINENDRUCK",        211, "21.1"},
        {0x07a5, "MESSSTROM_NIEDERDRUCK", 68,  "6.8" },
    };
    char val[32];
    for (const TypeCase& c : cases) {
        INFO("index " << std::hex << c.index << " " << c.name);
        const ElsterIndex* ei = GetElsterIndex(c.index);
        REQUIRE(std::string(ei->Name) == c.name);
        SetValueType(val, ei->Type, c.raw);
        CHECK(std::string(val) == c.text);
        const ElsterMeta* m = GetElsterMeta(ei);
        REQUIRE(m != nullptr);
        CHECK(std::string(m->haDeviceClass) == "pressure");
        CHECK(std::string(m->unit) == "bar");
        // not available stays the -255 marker, not -25.5 or -3276.8 bar
        SetValueType(val, ei->Type, 0x8000);
        CHECK(std::string(val) == "-255");
    }
}
#else
TEST_CASE("other models keep their rows for the WPC 7 pressure registers", "[kelster][wpc7]") {
    CHECK_FALSE(kModel.wpc7RefrigerantPressure);
    const ElsterIndex* hp = GetElsterIndex(0x0268);
    REQUIRE(std::string(hp->Name) == "MASCHINENDRUCK");
    CHECK(hp->Type == et_default);
    CHECK(GetElsterMeta(hp) == nullptr);
    const ElsterIndex* lp = GetElsterIndex(0x07a5);
    REQUIRE(std::string(lp->Name) == "MESSSTROM_NIEDERDRUCK");
#if defined(HA_CONTROLLER_WPMW2)
    CHECK(lp->Type == et_dec_val);
    REQUIRE(GetElsterMeta(lp) != nullptr);
    CHECK(std::string(GetElsterMeta(lp)->unit) == "mA");
#else
    CHECK(lp->Type == et_default);  // WPL-A 07 polls this row for the sensor current
    CHECK(GetElsterMeta(lp) == nullptr);
#endif
}
#endif
