#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include "config.h"

// 持久化状态结构（由 persistenceLoad 填充，使用者负责初始化默认值）
struct PersistedState {
    uint8_t  brightness;
    uint16_t bgColor;
    uint16_t accentColor;
    bool     encoderReversed;
};

// 网络凭据结构，供配网系统使用
struct NetworkCreds {
    char wifiSSID[64] = "";
    char wifiPass[64] = "";
    char mqttBroker[64] = "";
    uint16_t mqttPort = 1883;
    char mqttUser[64] = "";
    char mqttPass[96] = "";
    char mqttClientId[32] = "control_panel_esp32";
    char haHost[64] = "";
    uint16_t haPort = 8123;
    char haToken[128] = "";
    char mqttTopicPrefix[32] = "homeassistant";
};

void persistenceInit();
void persistenceLoad(PersistedState& state);
void persistenceSaveBrightness(uint8_t v);
void persistenceSaveBgColor(uint16_t c);
void persistenceSaveAccentColor(uint16_t c);
void persistenceSaveEncoderReversed(bool v);

// 网络凭据存取
void persistenceSaveCreds(const NetworkCreds& creds);
void persistenceLoadCreds(NetworkCreds& creds);
bool persistenceHasCreds();
void persistenceClearCreds();

// 设备状态持久化（用于灯光/开关断电恢复）
void persistenceSaveDeviceState(int idx, bool state, uint8_t type,
                                uint8_t brightness, uint16_t colorTemp,
                                uint8_t r, uint8_t g, uint8_t b);
void persistenceLoadDeviceState(int idx, bool* state, uint8_t* type,
                                uint8_t* brightness, uint16_t* colorTemp,
                                uint8_t* rgb);
