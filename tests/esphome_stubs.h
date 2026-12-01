/*
 * Minimal stubs for the ESPHome API used by ha-stiebel-control.h and its module headers
 * (id(), millis(), ESP_LOGx, preferences, …), so that the firmware logic
 * (generate_read_id, processCanMessage, hash, …) can be compiled and tested on the host.
 *
 * Only the symbols actually referenced by the tested functions are defined.
 * Nothing here emulates real ESPHome behaviour.
 */
#pragma once
#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>
#include <map>
#include <cstring>

// ── Device model default (normally injected via platformio build_flags) ──────
// Unquoted on purpose — config.h stringifies it (see HA_DEVICE_MODEL_STR).
#ifndef HA_DEVICE_MODEL
#define HA_DEVICE_MODEL test_model
#endif


// ── Logging ──────────────────────────────────────────────────────────────────
// Swallow all ESP_LOGx calls so functions that log remain compilable.
#define ESP_LOGI(tag, fmt, ...) ((void)0)
#define ESP_LOGD(tag, fmt, ...) ((void)0)
#define ESP_LOGW(tag, fmt, ...) ((void)0)
#define ESP_LOGE(tag, fmt, ...) ((void)0)

// ── Arduino / FreeRTOS / ESP-IDF ─────────────────────────────────────────────
inline void delay(uint32_t) {}
// Controllable clock: tests set fake_millis() to step time (default 0)
inline unsigned long& fake_millis() { static unsigned long v = 0; return v; }
inline unsigned long millis() { return fake_millis(); }
inline uint32_t esp_random() { return 42; }

// ── CAN bus stub ─────────────────────────────────────────────────────────────
struct FakeCanBus {
    std::vector<std::vector<uint8_t>> sent;
    void send_data(uint32_t /*id*/, bool /*ext*/, const std::vector<uint8_t>& data) {
        sent.push_back(data);
    }
};
inline FakeCanBus& fake_can() { static FakeCanBus b; return b; }
// id(my_can) → fake_can()
#define my_can fake_can()

// The id() macro used in ESPHome — map every named id to a global accessor
#define id(x) x

// ── MQTT stub ────────────────────────────────────────────────────────────────
struct FakeMqttClient {
    struct Published {
        std::string topic;
        std::string payload;
        bool retained = false;
    };
    std::vector<Published> messages;
    // Overloads for const char* and std::string topics (ha-stiebel-control.h uses both)
    // Like the real client: refused (false) while disconnected or when failing
    bool publish(const char* topic, const char* payload, size_t /*len*/, int /*qos*/, bool retain) {
        if (!connected || fail_publish) return false;
        messages.push_back({topic, payload ? payload : "", retain});
        return true;
    }
    bool publish(const std::string& topic, const char* payload, size_t len, int qos, bool retain) {
        return publish(topic.c_str(), payload, len, qos, retain);
    }
    bool connected = true;
    bool fail_publish = false;
    bool is_connected() const { return connected; }
    void clear() { messages.clear(); }
};
inline FakeMqttClient& mqtt_client_instance() { static FakeMqttClient c; return c; }
#define mqtt_client mqtt_client_instance()

// ── NVS / Preferences stub ───────────────────────────────────────────────────
// ESPPreferenceObject is only needed by EspHomeSgReadyIO which we don't test here.
// Defined as a no-op struct so the header compiles.
struct FakePreferenceStore {
    bool enabled = false, failSave = false, failSync = false;
    unsigned saves = 0, syncs = 0;
    std::map<uint32_t, std::vector<uint8_t>> committed, pending;
};
inline FakePreferenceStore& fake_preferences() {
    static FakePreferenceStore s;
    return s;
}
struct ESPPreferenceObject {
    uint32_t key = 0;
    template <typename T>
    bool save(T* value) {
        auto& s = fake_preferences();
        if (!s.enabled) return true;
        ++s.saves;
        if (s.failSave) return false;
        const auto* data = reinterpret_cast<const uint8_t*>(value);
        s.pending[key] = std::vector<uint8_t>(data, data + sizeof(T));
        return true;
    }
    template <typename T>
    bool load(T* value) {
        auto& s = fake_preferences();
        if (!s.enabled) return false;
        auto it = s.committed.find(key);
        if (it == s.committed.end() || it->second.size() != sizeof(T)) return false;
        std::memcpy(value, it->second.data(), sizeof(T));
        return true;
    }
};
struct ESPPreferences {
    template <typename T>
    ESPPreferenceObject make_preference(uint32_t key, bool /*flash*/) {
        return {key};
    }
    bool sync() {
        auto& s = fake_preferences();
        if (!s.enabled) return true;
        ++s.syncs;
        if (s.failSync) return false;
        for (auto& p : s.pending) s.committed[p.first] = p.second;
        s.pending.clear();
        return true;
    }
};
inline ESPPreferences* global_preferences_instance() {
    static ESPPreferences p; return &p;
}
#define global_preferences global_preferences_instance()

// ── ESPHome sensor publish_state stub ────────────────────────────────────────
struct FakeSensor {
    float last_state = 0.0f;
    void publish_state(float v) { last_state = v; }
};
// Named sensor globals referenced from common.yaml lambdas — not used in our tests
// but needed so the firmware headers compile on the host.
inline FakeSensor& sg_ready_boost_state3_sensor_instance() { static FakeSensor s; return s; }
inline FakeSensor& sg_ready_boost_state4_sensor_instance() { static FakeSensor s; return s; }
struct FakeTextSensor {
    std::string last_state;
    void publish_state(const char* v) { last_state = v; }
};
inline FakeTextSensor& SG_READY_CURRENT_STATE_instance() { static FakeTextSensor s; return s; }
#define sg_ready_boost_state3_sensor sg_ready_boost_state3_sensor_instance()
#define sg_ready_boost_state4_sensor sg_ready_boost_state4_sensor_instance()
#define SG_READY_CURRENT_STATE SG_READY_CURRENT_STATE_instance()
