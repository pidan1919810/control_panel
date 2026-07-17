#include "app_context.h"
#include "display.h"
#include "sensor.h"
#include "encoder.h"
#include "network.h"
#include "persistence.h"
#include "wificonfig.h"
#include "ota.h"
#include "weather.h"
#include "alarm.h"
#include "ha_api.h"
#include "config.h"
#include "task_scheduler.h"
#include <lvgl.h>
#include "lv_port_disp.h"
#include "lv_port_indev.h"
#include "lv_ui.h"
#include <time.h>
#include <esp_task_wdt.h>

// ============================================================
// 外部声明 — 各模块的全局实例（Phase 3 将陆续迁移到 AppContext）
// ============================================================
extern Display     display;
extern Sensor      sensor;
extern Encoder     encoder;
extern NetworkManager net;
extern WiFiConfig wifiConfig;
extern OTAManager otaMgr;
extern WeatherManager weather;
extern AlarmManager alarmMgr;
extern bool        sensorOk;
extern char        timeStr[6];

// ============================================================
// 全局 AppContext 实例
// ============================================================
AppContext ctx;

// ============================================================
AppContext::AppContext() {}

// ============================================================
void AppContext::runInitSequence() {
    phase0SerialWatchdog();
    phase1PersistDisplay();

#if USE_WEB_PORTAL
    phase2Provisioning();
#endif

    phase3Boot();
    phase4Lvgl();
    phase5Network();
    phase6Applications();
}

// ============================================================
bool AppContext::allRequiredReady() const {
    // 核心模块必须就绪
    ModuleId required[] = {
        ModuleId::MOD_SERIAL, ModuleId::MOD_WATCHDOG,
        ModuleId::MOD_PERSISTENCE, ModuleId::MOD_DISPLAY,
        ModuleId::MOD_LVGL, ModuleId::MOD_NETWORK
    };
    for (auto id : required) {
        if (getStatus(id) != ModuleStatus::READY) return false;
    }
    return true;
}

// ============================================================
void AppContext::restart() {
    ESP.restart();
}

// ============================================================
const char* AppContext::getStatusStr(ModuleId id) const {
    switch (getStatus(id)) {
        case ModuleStatus::UNINITIALIZED: return "UNINIT";
        case ModuleStatus::INITIALIZING:  return "INITING";
        case ModuleStatus::READY:         return "READY";
        case ModuleStatus::FAILED:        return "FAILED";
        case ModuleStatus::SKIPPED:       return "SKIPPED";
        default: return "?";
    }
}

// ============================================================
bool AppContext::isPhaseDone(InitPhase phase) const {
    return static_cast<int>(phase) < static_cast<int>(currentPhase);
}

// ============================================================
// 内部
// ============================================================
void AppContext::mark(ModuleId id, ModuleStatus s) {
    status[static_cast<int>(id)] = s;
}

// ============================================================
// PHASE 0: 串口 + 看门狗
// ============================================================
void AppContext::phase0SerialWatchdog() {
    currentPhase = InitPhase::PHASE_0_SERIAL_WATCHDOG;

    mark(ModuleId::MOD_SERIAL, ModuleStatus::INITIALIZING);
    Serial.begin(SERIAL_BAUD);
    delay(300);
    Serial.println("\n[App] Control Panel Starting...");
    markReady(ModuleId::MOD_SERIAL);

    mark(ModuleId::MOD_WATCHDOG, ModuleStatus::INITIALIZING);
    esp_task_wdt_init(10, true);
    esp_task_wdt_add(NULL);
    markReady(ModuleId::MOD_WATCHDOG);
}

// ============================================================
// PHASE 1: 持久化 + 显示
// ============================================================
void AppContext::phase1PersistDisplay() {
    currentPhase = InitPhase::PHASE_1_PERSIST_DISPLAY;

    // 持久化
    mark(ModuleId::MOD_PERSISTENCE, ModuleStatus::INITIALIZING);
    persistenceInit();
    markReady(ModuleId::MOD_PERSISTENCE);

    // 显示器
    mark(ModuleId::MOD_DISPLAY, ModuleStatus::INITIALIZING);
    pDisplay = &display;  // 绑定全局实例
    display.init();
    display.beginFrame();
    display.drawCenteredText("Control Panel", 30, 2, TFT_CYAN);
    display.drawCenteredText(FW_VERSION, 56, 2, TFT_WHITE);
    display.endFrame();
    markReady(ModuleId::MOD_DISPLAY);
}

// ============================================================
// PHASE 2: 配网（USE_WEB_PORTAL 时执行）
// ============================================================
void AppContext::phase2Provisioning() {
    currentPhase = InitPhase::PHASE_2_PROVISIONING;

    mark(ModuleId::MOD_WIFI_CONFIG, ModuleStatus::INITIALIZING);
    pWiFiConfig = &wifiConfig;
    wifiConfig.init();

    if (wifiConfig.getStatus() == PROV_NEEDED) {
        extern void showProvisionScreen();
        showProvisionScreen();

        bool ok = wifiConfig.startPortal(180);
        if (ok) {
            Serial.println("[App] Provisioning OK, restarting...");
            display.beginFrame();
            display.drawCenteredText("Configured!", 60, 2, TFT_GREEN);
            display.drawCenteredText("Rebooting...", 80, 1, TFT_WHITE);
            display.endFrame();
            delay(1500);
        } else {
            Serial.println("[App] Provisioning failed, retrying...");
            display.beginFrame();
            display.drawCenteredText("Setup Failed", 60, 2, TFT_RED);
            display.drawCenteredText("Rebooting...", 80, 1, TFT_WHITE);
            display.endFrame();
            delay(3000);
        }
        ESP.restart();
    }
    markReady(ModuleId::MOD_WIFI_CONFIG);
}

// ============================================================
// PHASE 3: 正常启动 — 传感器/编码器/持久化状态恢复
// ============================================================
void AppContext::phase3Boot() {
    currentPhase = InitPhase::PHASE_3_BOOT;

    PersistedState ps;
    persistenceLoad(ps);

    // 传感器
    mark(ModuleId::MOD_SENSOR, ModuleStatus::INITIALIZING);
    pSensor = &sensor;
    sensorOk = sensor.init();
    mark(sensorOk ? ModuleId::MOD_SENSOR : ModuleId::MOD_SENSOR,
         sensorOk ? ModuleStatus::READY : ModuleStatus::FAILED);

    // 引导画面
    extern void showBootScreen();
    showBootScreen();

    // 编码器
    mark(ModuleId::MOD_ENCODER, ModuleStatus::INITIALIZING);
    pEncoder = &encoder;
    encoder.init();
    markReady(ModuleId::MOD_ENCODER);

    // 持久化值在 phase6 中应用到 LVGL
}

// ============================================================
// PHASE 4: LVGL 初始化
// ============================================================
void AppContext::phase4Lvgl() {
    currentPhase = InitPhase::PHASE_4_LVGL;

    mark(ModuleId::MOD_LVGL, ModuleStatus::INITIALIZING);
    lv_port_disp_init(&display.getTFT());
    lv_port_indev_init(&encoder);
    lv_ui_init();
    Serial.println("[App] LVGL UI init done");
    markReady(ModuleId::MOD_LVGL);
}

// ============================================================
// PHASE 5: 网络 + OTA
// ============================================================
void AppContext::phase5Network() {
    currentPhase = InitPhase::PHASE_5_NETWORK;

    mark(ModuleId::MOD_NETWORK, ModuleStatus::INITIALIZING);
    pNet = &net;
    net.setContext(this);
    net.setCreds(wifiConfig.getCreds());
    net.init();
    markReady(ModuleId::MOD_NETWORK);

    mark(ModuleId::MOD_OTA, ModuleStatus::INITIALIZING);
    pOTA = &otaMgr;
    otaMgr.init();
    markReady(ModuleId::MOD_OTA);
}

// ============================================================
// PHASE 6: 应用层 — NTP/天气/闹钟 + 持久化回调绑定
// ============================================================
void AppContext::phase6Applications() {
    currentPhase = InitPhase::PHASE_6_APPLICATIONS;

    // NTP
    mark(ModuleId::MOD_NTP, ModuleStatus::INITIALIZING);
    configTime(NTP_GMT_OFFSET_SEC, 0, NTP_SERVER1, NTP_SERVER2);
    {
        struct tm ti;
        int w = 0;
        while (!getLocalTime(&ti) && w < NTP_RETRY_MAX) {
            delay(100);
            w++;
        }
        if (getLocalTime(&ti)) {
            snprintf(timeStr, sizeof(timeStr), "%02d:%02d", ti.tm_hour, ti.tm_min);
            lv_ui_update_time(timeStr);
        }
    }
    markReady(ModuleId::MOD_NTP);

    // 应用持久化值到 LVGL
    PersistedState ps;
    persistenceLoad(ps);
    lv_ui_set_brightness(ps.brightness);
    lv_ui_set_screensaver_bg_color(ps.bgColor);
    lv_ui_set_accent_color(ps.accentColor);
    lv_ui_set_encoder_reversed(ps.encoderReversed);

    // Factory reset 回调
    lv_ui_set_factory_reset_callback([]() {
        Serial.println("[App] Factory reset from settings menu");
        wifiConfig.factoryReset();
    });

    bindMqttCallbacks();

    // 天气
    mark(ModuleId::MOD_WEATHER, ModuleStatus::INITIALIZING);
    pWeather = &weather;
    weather.init(WEATHER_ENTITY_ID);
    markReady(ModuleId::MOD_WEATHER);

    // 闹钟
    mark(ModuleId::MOD_ALARM, ModuleStatus::INITIALIZING);
    pAlarm = &alarmMgr;
    alarmMgr.init();
    markReady(ModuleId::MOD_ALARM);

    // 传感器首次读取（调度任务 onSensorTask 将接管后续读取）
    if (sensorOk) {
        float t, h;
        sensor.read(t, h);
    }

    delay(600);
    display.clear();
    display.endFrame();

    Serial.println("[App] All phases complete");
}

// ============================================================
void AppContext::bindMqttCallbacks() {
    net.setBgColorCallback([](uint16_t c) {
        lv_ui_set_screensaver_bg_color(c);
        persistenceSaveBgColor(c);
    });
    net.setBrightnessCallback([](uint8_t b) {
        lv_ui_set_brightness(b);
        persistenceSaveBrightness(b);
    });
    net.setAccentColorCallback([](uint16_t c) {
        lv_ui_set_accent_color(c);
        persistenceSaveAccentColor(c);
    });
}
