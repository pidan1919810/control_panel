#pragma once

#include <Arduino.h>
#include "display.h"

enum ViewMode { VIEW_SCREENSAVER = 0, VIEW_DASHBOARD, VIEW_SETTINGS };

#define SET_BRIGHTNESS  0
#define SET_WIFI        1
#define SET_MQTT        2
#define SET_ACCENT      3
#define SET_REVERSE     4
#define SET_BACK        5
#define SET_COUNT       6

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

    uint8_t getBrightness() const { return brightness; }
    void setBrightness(uint8_t v);
    void goToScreensaver();
    uint16_t getAccentColor() const { return accentColor; }

private:
    Display& disp;
    ViewMode view;
    uint32_t lastRender = 0;
    uint32_t lastActivity = 0;
    char timeStr[6];
    uint16_t screensaverBgColor = TFT_BLACK;
    uint16_t accentColor = TFT_CYAN;

    int selDev = 0;
    int scrollOffset = 0;
    float animSelY;
    float animSetY = 0.0f;
    int pulseCounter = 0;
    int pulseDevice = -1;

    int setSel = 0;
    bool adjMode = false;
    uint8_t brightness = 80;
    int colorIndex = 0;
    bool encoderReversed = true;

    void renderScreensaver(float temp, float humid);
    void renderDashboard(float temp, float humid);
    void renderSettings();
    void drawBottomBar(float temp, float humid);

    int  dashboardItemCount() const;
    int  visibleStart();
};
