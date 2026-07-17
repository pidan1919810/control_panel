#include <Arduino.h>
#include <time.h>
#include <esp_task_wdt.h>
#include "display.h"
#include "sensor.h"
#include "encoder.h"
#include "ui.h"
#include "network.h"
#include "persistence.h"
#include "wificonfig.h"
#include "ota.h"
#include "weather.h"
#include "alarm.h"
#include "ha_api.h"
#include "config.h"

// LVGL UI（迁移中，与旧 UI 并存）
#include <lvgl.h>
#include "lv_port_disp.h"
#include "lv_port_indev.h"
#include "lv_ui.h"

Display   display;
Sensor    sensor;
Encoder   encoder;
PageManager pm(display);

bool sensorOk = false;
float curTemp = 0.0f, curHumid = 0.0f;
unsigned long lastSensorRead = 0;
unsigned long lastMqttReport = 0;
unsigned long lastTimeUpdate = 0;
unsigned long lastWeatherRefresh = 0;
char timeStr[6];  // "HH:MM\0"
bool needStateRestore = false;  // 启动后恢复设备状态

void updateNtpTime();
void showBootScreen();
void showProvisionScreen();

// ============================================================
void setup() {
    Serial.begin(SERIAL_BAUD);
    delay(300);
    Serial.println("\n[Control Panel] Starting...");

    // 看门狗：10 秒超时，loop 中喂狗
    esp_task_wdt_init(10, true);
    esp_task_wdt_add(NULL);

    // ---- 第一步：持久化 + 显示 ----
    persistenceInit();
    display.init();
    display.beginFrame();
    display.drawCenteredText("Control Panel", 30, 2, TFT_CYAN);
    display.drawCenteredText(FW_VERSION, 56, 2, TFT_WHITE);
    display.endFrame();

    // ---- 第二步：配网检查 ----
    wifiConfig.init();

#if USE_WEB_PORTAL
    if (wifiConfig.getStatus() == PROV_NEEDED) {
        // 无凭据 — 显示配网引导并启动 Portal
        showProvisionScreen();

        bool ok = wifiConfig.startPortal(180);  // 3 分钟超时
        if (ok) {
            Serial.println("[Main] Provisioning OK, restarting...");
            display.beginFrame();
            display.drawCenteredText("Configured!", 60, 2, TFT_GREEN);
            display.drawCenteredText("Rebooting...", 80, 1, TFT_WHITE);
            display.endFrame();
            delay(1500);
        } else {
            Serial.println("[Main] Provisioning failed, retrying...");
            display.beginFrame();
            display.drawCenteredText("Setup Failed", 60, 2, TFT_RED);
            display.drawCenteredText("Rebooting...", 80, 1, TFT_WHITE);
            display.endFrame();
            delay(3000);
        }
        ESP.restart();
    }
#endif

    // ---- 第三步：凭据就绪，正常启动 ----
    PersistedState ps;
    persistenceLoad(ps);

    sensorOk = sensor.init();
    showBootScreen();
    encoder.init();

    // LVGL 初始化
    lv_port_disp_init(&display.getTFT());
    lv_port_indev_init(&encoder);
    lv_ui_init();

    // 将运行时凭据传给网络管理器
    net.setCreds(wifiConfig.getCreds());
    net.init();

    // OTA 无线更新（WiFi 就绪后方可启动）
    otaMgr.init();

    // 标记需要恢复设备状态（等 entitiesResolved 后在 loop 中执行）
    needStateRestore = true;

    // NTP 时间同步
    configTime(NTP_GMT_OFFSET_SEC, 0, NTP_SERVER1, NTP_SERVER2);
    {
        struct tm ti; int w = 0;
        while (!getLocalTime(&ti) && w < NTP_RETRY_MAX) { delay(100); w++; }
        if (getLocalTime(&ti)) {
            snprintf(timeStr, sizeof(timeStr), "%02d:%02d", ti.tm_hour, ti.tm_min);
            pm.setTime(timeStr);
        }
    }

    // 应用持久化值
    pm.setBrightness(ps.brightness);
    pm.setScreensaverBgColor(ps.bgColor);
    pm.setAccentColor(ps.accentColor);
    pm.setEncoderReversed(ps.encoderReversed);

    // 绑定持久化回调（面板设置）
    pm.setEncoderReversedCallback([](bool v) { persistenceSaveEncoderReversed(v); });

    // 绑定恢复出厂回调（从设置菜单触发）
    pm.setFactoryResetCallback([]() {
        Serial.println("[Main] Factory reset from settings menu");
        display.beginFrame();
        display.drawCenteredText("Factory Reset", 50, 2, TFT_RED);
        display.drawCenteredText("Clearing data...", 70, 1, TFT_WHITE);
        display.endFrame();
        wifiConfig.factoryReset();
    });

    // 绑定 MQTT 回调（同步持久化）
    net.setBgColorCallback([](uint16_t c) {
        pm.setScreensaverBgColor(c);
        persistenceSaveBgColor(c);
    });
    net.setBrightnessCallback([](uint8_t b) {
        pm.setBrightness(b);
        persistenceSaveBrightness(b);
    });
    net.setAccentColorCallback([](uint16_t c) {
        pm.setAccentColor(c);
        persistenceSaveAccentColor(c);
    });

    pm.init();
    pm.setSensorStatus(sensorOk);

    // 初始化天气（需在 net.init 之后）
    weather.init(WEATHER_ENTITY_ID);

    // 初始化闹钟
    alarmMgr.init();

    if (sensorOk) sensor.read(curTemp, curHumid);

    delay(600);
    display.clear();
    display.endFrame();
}

// ============================================================
void loop() {
    unsigned long now = millis();

    // ---- 编码器交互 ----
    EncDir dir = encoder.readDirection();
    BtnEvent btn = encoder.readButton();

    if (dir == ENC_CW)       pm.onRotate(true);
    else if (dir == ENC_CCW) pm.onRotate(false);

    if (btn == BTN_CLICK) {
        // 闹钟响铃时单击关闭
        if (alarmMgr.isRinging()) {
            alarmMgr.dismiss();
            pm.setAlarmRinging(false);
            pm.showToast("Alarm off", CLR_STATUS_ON, 1500);
        } else {
            pm.onClick();
        }
    }
    else if (btn == BTN_LONG_PRESS) {
        // 闹钟响铃时长按贪睡
        if (alarmMgr.isRinging()) {
            alarmMgr.snooze();
            pm.setAlarmRinging(false);
            pm.showToast("Snooze 5m", TFT_YELLOW, 1500);
        } else {
            pm.onLongPress();
        }
    }

    // ---- 8 秒无操作自动回屏保 ----
    if (pm.shouldAutoScreensaver(now, AUTO_SCREENSAVER_MS)) {
        pm.goToScreensaver();
    }

    // ---- 网络 ----
    net.loop();
    esp_task_wdt_reset();

    // ---- OTA 更新 ----
    otaMgr.loop();

    // ---- 启动后恢复设备状态（等待 entitiesResolved）----
    if (needStateRestore && net.isEntitiesResolved()) {
        needStateRestore = false;
        Serial.println("[State] Restoring device states...");
        for (int i = 0; i < net.deviceCount(); i++) {
            bool st; uint8_t tp, bri, rgb[3]; uint16_t ct;
            persistenceLoadDeviceState(i, &st, &tp, &bri, &ct, rgb);
            if ((uint8_t)net.deviceType(i) != tp) continue;  // 类型变了跳过
            if (net.deviceEntityId(i)[0] == '\0') continue;  // 无 entity 跳过
            if (net.deviceType(i) == DEVICE_LIGHT) {
                net.setLightBrightness(i, bri);
            } else if (st) {
                const char* dom = net.deviceDomain(i);
                if (dom[0] == '\0') dom = "switch";
                haTurnOn(dom, net.deviceEntityId(i));
            }
        }
        Serial.println("[State] Restore done");
    }

    // ---- HA 状态轮询（2 秒，与传感器同一间隔）----
    if (now - lastSensorRead >= SENSOR_READ_INTERVAL) {
        net.pollDeviceStates();
    }

    // ---- 传感器（2 秒）----
    if (now - lastSensorRead >= SENSOR_READ_INTERVAL) {
        lastSensorRead = now;
        if (sensorOk) sensor.read(curTemp, curHumid);
    }

    // ---- MQTT 上报（30 秒）----
    if (now - lastMqttReport >= MQTT_REPORT_INTERVAL) {
        lastMqttReport = now;
        net.publishSensor(curTemp, curHumid);
        if (net.isMqttConnected()) {
            char b[8], topic[64];
            snprintf(b, sizeof(b), "%d", pm.getBrightness());
            snprintf(topic, sizeof(topic), "%s/brightness", net.getTopicPrefix());
            net.publishRaw(topic, b, true);
        }
    }

    // ---- 时间更新 + 闹钟检查（每秒）----
    if (now - lastTimeUpdate >= TIME_UPDATE_INTERVAL) {
        lastTimeUpdate = now;
        updateNtpTime();

        // 闹钟检查（使用同一 NTP 时间）
        struct tm tm;
        if (getLocalTime(&tm)) {
            alarmMgr.loop(now, tm.tm_hour, tm.tm_min);
        }
        pm.setAlarmRinging(alarmMgr.isRinging());
    }

    // ---- 天气刷新（每 10 分钟）----
    if (now - lastWeatherRefresh >= WEATHER_REFRESH_MS) {
        lastWeatherRefresh = now;
        if (weather.refresh()) {
            pm.setWeather(weather.getData());
            Serial.println("[Weather] Updated on screensaver");
        }
    }

    // ---- 渲染（旧 UI 禁用中，等待 LVGL 完全接管）----
    // pm.render(curTemp, curHumid);

    // ---- LVGL 定时器处理----
    lv_timer_handler();

    // ---- 喂狗 ----
    esp_task_wdt_reset();

    delay(LOOP_DELAY_MS);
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
    if (sensorOk) {
        display.drawCenteredText("AHT10 Ready", 100, 1, TFT_GREEN);
    } else {
        display.drawCenteredText("AHT10: NOT FOUND", 100, 1, TFT_RED);
    }
    display.endFrame();
    for (int p = 0; p <= 100; p += 5) {
        display.drawProgressBar(30, 110, 100, 10, p, TFT_GREEN, TFT_DARKGREY);
        display.endFrame();
        delay(30);
    }
}

// ============================================================
void showProvisionScreen() {
    display.clear();
    display.endFrame();
    delay(100);

    for (int i = 0; i < 6; i++) {
        display.beginFrame();
        display.drawCenteredText("Welcome!", 20, 2, TFT_CYAN);
        display.drawCenteredText("Connect to AP:", 48, 1, TFT_WHITE);
        display.drawCenteredText("ControlPanel-Setup", 64, 1, TFT_YELLOW);
        display.drawCenteredText("Open browser to", 80, 1, TFT_DARKGREY);
        display.drawCenteredText("192.168.4.1", 90, 1, TFT_GREEN);
        display.drawCenteredText("to configure", 100, 1, TFT_GREEN);

        // 等待动画
        {
            char dot[6] = ".....";
            int d = i % 5;
            dot[d] = ' ';
            char waiting[16];
            snprintf(waiting, sizeof(waiting), "Waiting%s", dot);
            display.drawCenteredText(waiting, 120, 1, TFT_DARKGREY);
        }
        display.endFrame();
        delay(800);
    }
}
