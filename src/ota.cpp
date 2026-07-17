#include "ota.h"
#include "config.h"
#include <ArduinoOTA.h>

OTAManager otaMgr;

// ============================================================
void OTAManager::init() {
    // ArduinoOTA 默认使用 hostname 或 "esp32-xxxx"
    ArduinoOTA.setHostname("control-panel");
    ArduinoOTA.setPassword("admin");

    ArduinoOTA.onStart([]() {
        Serial.println("[OTA] Start");
    });
    ArduinoOTA.onEnd([]() {
        Serial.println("[OTA] End");
    });
    ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
        static unsigned long lastReport = 0;
        unsigned long now = millis();
        if (now - lastReport > 1000) {
            lastReport = now;
            Serial.printf("[OTA] Progress: %u%%\r", progress / (total / 100));
        }
    });
    ArduinoOTA.onError([](ota_error_t error) {
        Serial.printf("[OTA] Error: %u\n", error);
    });

    ArduinoOTA.begin();
    otaStarted = true;
    Serial.println("[OTA] Ready — use PlatformIO Upload or Arduino IDE");
}

// ============================================================
void OTAManager::loop() {
    if (!otaStarted) return;
    ArduinoOTA.handle();
}
