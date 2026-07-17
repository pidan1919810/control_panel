#include "persistence.h"
#include "config.h"
#include "network.h"
#include <TFT_eSPI.h>   // 提供 TFT_BLACK/TFT_CYAN 等颜色宏

static Preferences prefs;

void persistenceInit() {
    prefs.begin("ctrl_panel", false);
}

void persistenceLoad(PersistedState& s) {
    s.brightness      = prefs.getUChar("brightness", DEFAULT_BRIGHTNESS);
    s.bgColor         = prefs.getUShort("bgcolor",   DEFAULT_BG_COLOR);
    s.accentColor     = prefs.getUShort("accent",    DEFAULT_ACCENT_COLOR);
    s.encoderReversed = prefs.getBool("reverse",     ENC_REVERSED_DEFAULT);
}

void persistenceSaveBrightness(uint8_t v) {
    prefs.putUChar("brightness", v);
}

void persistenceSaveBgColor(uint16_t c) {
    prefs.putUShort("bgcolor", c);
}

void persistenceSaveAccentColor(uint16_t c) {
    prefs.putUShort("accent", c);
}

void persistenceSaveEncoderReversed(bool v) {
    prefs.putBool("reverse", v);
}

// ============================================================
// 网络凭据持久化（WiFi / MQTT / HA）
// ============================================================
void persistenceSaveCreds(const NetworkCreds& creds) {
    prefs.putString("wifi_ssid",    creds.wifiSSID);
    prefs.putString("wifi_pass",    creds.wifiPass);
    prefs.putString("mqtt_broker",  creds.mqttBroker);
    prefs.putUShort("mqtt_port",    creds.mqttPort);
    prefs.putString("mqtt_user",    creds.mqttUser);
    prefs.putString("mqtt_pass",    creds.mqttPass);
    prefs.putString("mqtt_cid",     creds.mqttClientId);
    prefs.putString("ha_host",      creds.haHost);
    prefs.putUShort("ha_port",      creds.haPort);
    prefs.putString("ha_token",     creds.haToken);
    prefs.putString("mqtt_prefix",  creds.mqttTopicPrefix);
    Serial.println("[NVS] Network credentials saved");
}

void persistenceLoadCreds(NetworkCreds& creds) {
    String v;
    v = prefs.getString("wifi_ssid", "");   strncpy(creds.wifiSSID, v.c_str(), sizeof(creds.wifiSSID) - 1);
    v = prefs.getString("wifi_pass", "");   strncpy(creds.wifiPass, v.c_str(), sizeof(creds.wifiPass) - 1);
    v = prefs.getString("mqtt_broker", ""); strncpy(creds.mqttBroker, v.c_str(), sizeof(creds.mqttBroker) - 1);
    creds.mqttPort = prefs.getUShort("mqtt_port", 1883);
    v = prefs.getString("mqtt_user", "");   strncpy(creds.mqttUser, v.c_str(), sizeof(creds.mqttUser) - 1);
    v = prefs.getString("mqtt_pass", "");   strncpy(creds.mqttPass, v.c_str(), sizeof(creds.mqttPass) - 1);
    v = prefs.getString("mqtt_cid", "control_panel_esp32"); strncpy(creds.mqttClientId, v.c_str(), sizeof(creds.mqttClientId) - 1);
    v = prefs.getString("ha_host", "");     strncpy(creds.haHost, v.c_str(), sizeof(creds.haHost) - 1);
    creds.haPort = prefs.getUShort("ha_port", 8123);
    v = prefs.getString("ha_token", "");    strncpy(creds.haToken, v.c_str(), sizeof(creds.haToken) - 1);
    v = prefs.getString("mqtt_prefix", "homeassistant"); strncpy(creds.mqttTopicPrefix, v.c_str(), sizeof(creds.mqttTopicPrefix) - 1);
}

bool persistenceHasCreds() {
    String ssid = prefs.getString("wifi_ssid", "");
    return ssid.length() > 0;
}

void persistenceClearCreds() {
    prefs.remove("wifi_ssid");
    prefs.remove("wifi_pass");
    prefs.remove("mqtt_broker");
    prefs.remove("mqtt_port");
    prefs.remove("mqtt_user");
    prefs.remove("mqtt_pass");
    prefs.remove("mqtt_cid");
    prefs.remove("ha_host");
    prefs.remove("ha_port");
    prefs.remove("ha_token");
    prefs.remove("mqtt_prefix");
    Serial.println("[NVS] All credentials cleared");
}

// ---- 设备状态持久化 ----
void persistenceSaveDeviceState(int idx, bool state, uint8_t type,
                                uint8_t brightness, uint16_t colorTemp,
                                uint8_t r, uint8_t g, uint8_t b) {
    char key[8];
    snprintf(key, sizeof(key), "d%d_st", idx);
    prefs.putBool(key, state);
    snprintf(key, sizeof(key), "d%d_tp", idx);
    prefs.putUChar(key, (uint8_t)type);
    snprintf(key, sizeof(key), "d%d_br", idx);
    prefs.putUChar(key, brightness);
    snprintf(key, sizeof(key), "d%d_ct", idx);
    prefs.putUShort(key, colorTemp);
    snprintf(key, sizeof(key), "d%d_r", idx);
    prefs.putUChar(key, r);
    snprintf(key, sizeof(key), "d%d_g", idx);
    prefs.putUChar(key, g);
    snprintf(key, sizeof(key), "d%d_b", idx);
    prefs.putUChar(key, b);
}

void persistenceLoadDeviceState(int idx, bool* state, uint8_t* type,
                                uint8_t* brightness, uint16_t* colorTemp,
                                uint8_t* rgb) {
    char key[8];
    snprintf(key, sizeof(key), "d%d_st", idx);
    *state = prefs.getBool(key, false);
    snprintf(key, sizeof(key), "d%d_tp", idx);
    *type = prefs.getUChar(key, DEVICE_SWITCH);
    snprintf(key, sizeof(key), "d%d_br", idx);
    *brightness = prefs.getUChar(key, 255);
    snprintf(key, sizeof(key), "d%d_ct", idx);
    *colorTemp = prefs.getUShort(key, 366);
    snprintf(key, sizeof(key), "d%d_r", idx);
    rgb[0] = prefs.getUChar(key, 255);
    snprintf(key, sizeof(key), "d%d_g", idx);
    rgb[1] = prefs.getUChar(key, 255);
    snprintf(key, sizeof(key), "d%d_b", idx);
    rgb[2] = prefs.getUChar(key, 255);
}
