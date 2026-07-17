#include "app.h"
#include "task_scheduler.h"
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
#include "app_context.h"
#include <lvgl.h>
#include "lv_port_disp.h"
#include "lv_port_indev.h"
#include "lv_ui.h"
#include <time.h>
#include <esp_task_wdt.h>

// ============================================================
// 全局实例（Phase 3 将迁移到 AppContext 内部）
// ============================================================
Display   display;
Sensor    sensor;
Encoder   encoder;

bool sensorOk = false;
char timeStr[6] = "";  // "HH:MM\0"

App app;  // 全局 App 实例

// ============================================================
// 构造/析构
// ============================================================
App::App() {}
App::~App() {}

// ============================================================
// setup() — 初始化入口
// 委托给 AppContext 的阶段式初始化序列
// ============================================================
void App::setup() {
    ctx.runInitSequence();

    needStateRestore = true;

    // 注册调度任务（使用 AppContext 的调度器）
    TaskScheduler& s = ctx.getScheduler();
    taskSensor     = s.add("sensor",     [this](){ onSensorTask(); },     SENSOR_READ_INTERVAL);
    taskMqttReport = s.add("mqtt",       [this](){ onMqttReportTask(); }, MQTT_REPORT_INTERVAL);
    taskTimeUpdate = s.add("time",       [this](){ onTimeUpdateTask(); }, TIME_UPDATE_INTERVAL);
    taskWeather    = s.add("weather",    [this](){ onWeatherTask(); },    WEATHER_REFRESH_MS);
    taskDebugLog   = s.add("debug_log",  [this](){ onDebugLogTask(); },  3000);
}

// ============================================================
// loop() — 每帧调度入口
// ============================================================
void App::loop() {
    unsigned long now = millis();

    // LVGL tick 刷新
    lv_tick_inc(now);

    // 网络维护
    net.loop();
    esp_task_wdt_reset();

    // OTA
    otaMgr.loop();

    // 调度周期性任务
    ctx.getScheduler().run(now);

    // 状态恢复（单次，在 entitiesResolved 后执行）
    if (needStateRestore && net.isEntitiesResolved()) {
        restoreDeviceStates();
    }

    // LVGL 闹钟闪烁
    lv_ui_set_alarm(alarmMgr.isRinging());

    // 自动屏保检查
    lv_ui_auto_screensaver_check(now, AUTO_SCREENSAVER_MS);

    // LVGL 定时器处理
    lv_timer_handler();

    // 喂狗
    esp_task_wdt_reset();

    delay(LOOP_DELAY_MS);
}

// ============================================================
// 内部 — 调度任务回调
// ============================================================

void App::onSensorTask() {
    if (sensorOk) sensor.read(curTemp, curHumid);
    lv_ui_update_sensor(curTemp, curHumid);
    net.pollDeviceStates();
}

void App::onMqttReportTask() {
    net.publishSensor(curTemp, curHumid);
    if (net.isMqttConnected()) {
        char b[8], topic[64];
        snprintf(b, sizeof(b), "%d", lv_ui_get_brightness());
        snprintf(topic, sizeof(topic), "%s/brightness", net.getTopicPrefix());
        net.publishRaw(topic, b, true);
    }
}

void App::onTimeUpdateTask() {
    struct tm tm;
    if (getLocalTime(&tm)) {
        snprintf(timeStr, sizeof(timeStr), "%02d:%02d", tm.tm_hour, tm.tm_min);
        lv_ui_update_time(timeStr);
        alarmMgr.loop(millis(), tm.tm_hour, tm.tm_min);
    }
    lv_ui_update_status();
}

void App::onWeatherTask() {
    if (weather.refresh()) {
        lv_ui_update_status();
        Serial.println("[Weather] Updated");
    }
}

void App::onDebugLogTask() {
    Serial.printf("[LOOP] tick=%lu\n", lv_tick_get());
}

// ============================================================
// 状态恢复
// ============================================================
void App::restoreDeviceStates() {
    needStateRestore = false;
    Serial.println("[State] Restoring device states...");
    for (int i = 0; i < net.deviceCount(); i++) {
        bool st; uint8_t tp, bri, rgb[3]; uint16_t ct;
        persistenceLoadDeviceState(i, &st, &tp, &bri, &ct, rgb);
        if ((uint8_t)net.deviceType(i) != tp) continue;
        if (net.deviceEntityId(i)[0] == '\0') continue;
        if (net.deviceType(i) == DEVICE_LIGHT) {
            net.setLightBrightness(i, bri);
        } else if (st) {
            const char* dom = net.deviceDomain(i);
            if (dom[0] == '\0') dom = "switch";
            haTurnOn(dom, net.deviceEntityId(i));
        }
    }
    Serial.println("[State] Restore done");
    lv_ui_rebuild_device_list();
}

// ============================================================
// 重启
// ============================================================
void App::restart() {
    ESP.restart();
}
