#pragma once

#include <Arduino.h>
#include "display.h"
#include "config.h"
#include "components/topbar.h"
#include "components/bottombar.h"
#include "components/selection_row.h"
#include "components/scrollbar.h"
#include "weather.h"
#include "alarm.h"

enum ViewMode { VIEW_SCREENSAVER = 0, VIEW_DASHBOARD, VIEW_SETTINGS, VIEW_LIGHT_ADJUST, VIEW_ALARM_SET };

#define SET_BRIGHTNESS  0
#define SET_WIFI        1
#define SET_MQTT        2
#define SET_ACCENT      3
#define SET_REVERSE     4
#define SET_FACTORY     5
#define SET_BACK        6
#define SET_COUNT       7

// 灯光调节页
#define LIGHT_BRIGHTNESS  0
#define LIGHT_COLOR_TEMP  1
#define LIGHT_RGB         2
#define LIGHT_BACK        3
#define LIGHT_COUNT       4

class PageManager {
public:
    PageManager(Display& disp);
    void init();
    void render(float temp, float humid);
    void forceRender();

    void setTime(const char* t);
    void setScreensaverBgColor(uint16_t color);
    void setAccentColor(uint16_t color);

    void onRotate(bool clockwise);
    void onClick();
    void onLongPress();
    bool isScreensaver() const { return view == VIEW_SCREENSAVER; }
    bool shouldAutoScreensaver(uint32_t now, uint32_t timeoutMs) const;

    uint8_t  getBrightness() const   { return brightness; }
    void     setBrightness(uint8_t v);
    uint16_t getAccentColor() const  { return accentColor; }
    void     goToScreensaver();
    bool     getEncoderReversed() const { return encoderReversed; }
    void     setEncoderReversed(bool v);

    using EncoderReversedCallback = void (*)(bool);
    void setEncoderReversedCallback(EncoderReversedCallback cb) { encRevCb = cb; }

    using FactoryResetCallback = void (*)();
    void setFactoryResetCallback(FactoryResetCallback cb) { factoryResetCb = cb; }

    // 供 main.cpp 编码器操作时更新活动时间
    void markActivity(uint32_t now) { lastActivity = now; }

    // Toast 消息（短暂显示在底栏）
    void showToast(const char* msg, uint16_t color = CLR_STATUS_ON, uint32_t durationMs = 2000);

    // 更新传感器状态（供外部设置）
    void setSensorStatus(bool ok) { sensorOk = ok; }

    // 天气数据
    void setWeather(const WeatherData& wd) { weatherData = wd; }

    // 闹钟闪烁（供 main.cpp 调用）
    bool isAlarmRinging() const { return alarmActive; }
    void setAlarmRinging(bool v) { alarmActive = v; }

private:
    Display& disp;
    TopBar topBar;
    BottomBar bottomBar;
    ViewMode view;
    uint32_t lastRender = 0;
    uint32_t lastActivity = 0;
    char timeStr[6];
    uint16_t screensaverBgColor = DEFAULT_BG_COLOR;
    uint16_t accentColor = DEFAULT_ACCENT_COLOR;

    int selDev = 0;
    int scrollOffset = 0;
    float animSelY;
    float animSetY = 0.0f;
    int pulseCounter = 0;
    int pulseDevice = -1;

    int setSel = 0;
    int setScrollOffset = 0;
    bool adjMode = false;
    int lightDevIdx = -1;  // -1 表示不在灯光调节模式
    uint8_t brightness = DEFAULT_BRIGHTNESS;
    int colorIndex = 0;
    bool encoderReversed = ENC_REVERSED_DEFAULT;
    static constexpr int SET_ROW_H = 20;
    static constexpr int SET_VISIBLE = 5;
    EncoderReversedCallback encRevCb = nullptr;
    FactoryResetCallback factoryResetCb = nullptr;

    // Toast 消息状态
    char toastMsg[32] = "";
    uint16_t toastColor = CLR_STATUS_ON;
    uint32_t toastEnd = 0;

    // 传感器状态
    bool sensorOk = true;

    // 天气
    WeatherData weatherData;

    // 闹钟闪烁
    bool alarmActive = false;
    unsigned long alarmFlashStart = 0;

    void renderScreensaver(float temp, float humid);
    void renderDashboard(float temp, float humid);
    void renderSettings();
    void renderLightAdjust(float temp, float humid);

    void drawAppBottom(float temp, float humid);

    int  dashboardItemCount() const;
    int  visibleStart();
};
