#include <Arduino.h>
#include <time.h>
#include "display.h"
#include "sensor.h"
#include "encoder.h"
#include "ui.h"
#include "network.h"
#include "config.h"

Display   display;
Sensor    sensor;
Encoder   encoder;
PageManager pm(display);

bool sensorOk = false;
float curTemp = 0.0f, curHumid = 0.0f;
unsigned long lastSensorRead = 0;
unsigned long lastMqttReport = 0;
unsigned long lastTimeUpdate = 0;
unsigned long lastActivity = 0;
char timeStr[8];  // "HH:MM\0"

void updateNtpTime();
void showBootScreen();

// ============================================================
void setup() {
    Serial.begin(115200);
    delay(300);
    Serial.println("\n[Control Panel] Starting...");

    display.init();
    sensorOk = sensor.init();
    showBootScreen();
    encoder.init();
    net.init();

    configTime(8 * 3600, 0, "ntp.aliyun.com", "pool.ntp.org");
    {
        struct tm ti; int w = 0;
        while (!getLocalTime(&ti) && w < 50) { delay(100); w++; }
        if (getLocalTime(&ti)) {
            snprintf(timeStr, sizeof(timeStr), "%02d:%02d", ti.tm_hour, ti.tm_min);
            pm.setTime(timeStr);
        }
    }

    net.setBgColorCallback([](uint16_t c) { pm.setScreensaverBgColor(c); });
    net.setBrightnessCallback([](uint8_t b) { pm.setBrightness(b); });
    net.setAccentColorCallback([](uint16_t c) { pm.setAccentColor(c); });

    pm.init();
    if (sensorOk) sensor.read(curTemp, curHumid);

    delay(600);
    display.clear();
    display.endFrame();
    lastActivity = millis();
}

// ============================================================
void loop() {
    unsigned long now = millis();

    // ---- 编码器交互（委托给 PageManager）----
    EncDir dir = encoder.readDirection();
    BtnEvent btn = encoder.readButton();

    if (btn == BTN_CLICK) pm.onClick();
    else if (btn == BTN_LONG_PRESS) pm.onLongPress();

    if (dir == ENC_CW) pm.onRotate(true);
    else if (dir == ENC_CCW) pm.onRotate(false);

    // 有操作重置活动计时
    if (dir != ENC_NONE || btn != BTN_NONE) lastActivity = now;

    // ---- 8 秒无操作自动回屏保 ----
    if (!pm.isScreensaver() && now - lastActivity >= 8000) {
        pm.goToScreensaver();
    }

    // ---- 网络 ----
    net.loop();

    // ---- 传感器（2 秒）----
    if (now - lastSensorRead >= 2000) {
        lastSensorRead = now;
        if (sensorOk) sensor.read(curTemp, curHumid);
    }

    // ---- MQTT 上报 + 状态回发（30 秒）----
    if (now - lastMqttReport >= 30000) {
        lastMqttReport = now;
        net.publishSensor(curTemp, curHumid);
        if (net.isMqttConnected()) {
            char b[8];
            snprintf(b, sizeof(b), "%d", pm.getBrightness());
            net.publishRaw("homeassistant/brightness", b, true);
        }
    }

    // ---- 时间更新（每秒）----
    if (now - lastTimeUpdate >= 1000) {
        lastTimeUpdate = now;
        updateNtpTime();
    }

    // ---- 渲染 ----
    pm.render(curTemp, curHumid);

    delay(20);
}

// ============================================================
void updateNtpTime() {
    struct tm tm;
    if (getLocalTime(&tm)) {
        snprintf(timeStr, sizeof(timeStr), "%02d:%02d", tm.tm_hour, tm.tm_min);
        pm.setTime(timeStr);
    }
}

// ============================================================
void showBootScreen() {
    display.beginFrame();
    display.drawCenteredText("Control Panel", 30, 2, TFT_CYAN);
    display.drawCenteredText("Desk Dashboard", 56, 2, TFT_WHITE);
    display.drawCenteredText("WiFi + MQTT", 80, 1, TFT_DARKGREY);
    if (!sensorOk) display.drawCenteredText("AHT10: NOT FOUND", 110, 1, TFT_RED);
    display.endFrame();
    for (int p = 0; p <= 100; p += 5) {
        display.drawProgressBar(14, 105, 100, 10, p, TFT_GREEN, TFT_DARKGREY);
        display.endFrame();
        delay(30);
    }
}
