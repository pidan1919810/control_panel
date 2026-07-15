#pragma once

#include <Arduino.h>
#include <TFT_eSPI.h>

// 页面尺寸（横屏 160x128）
#define SCR_W   160
#define SCR_H   128

// 颜色常量
#define CLR_BG      TFT_BLACK
#define CLR_TEXT    TFT_WHITE
#define CLR_ACCENT  TFT_CYAN
#define CLR_WARN    TFT_YELLOW
#define CLR_ALERT   TFT_RED
#define CLR_DIM     TFT_DARKGREY

class Display {
public:
    void init();
    void setBrightness(uint8_t level); // 0-100

    // ---- Sprite 帧控制（消除闪烁）----
    void beginFrame();  // 清空离屏缓冲开始绘制
    void endFrame();    // 将缓冲一次性推送到屏幕

    // ---- 基础绘制（所有操作均离屏到 Sprite）----
    void clear();
    void fill(uint16_t color);
    void drawCenteredText(const char* text, int y, uint8_t font, uint16_t color);
    void drawRightText(const char* text, int x, int y, uint8_t font, uint16_t color);
    void drawProgressBar(int x, int y, int w, int h, uint8_t percent, uint16_t fg, uint16_t bg);

    // 图标
    void drawThermometer(int x, int y, float temp);
    void drawDroplet(int x, int y);

    // 获取 Sprite 引用（供 UI 页面直接绘制）
    TFT_eSprite& getSprite() { return spr; }

private:
    TFT_eSPI   tft;
    TFT_eSprite spr{&tft};  // 离屏缓冲，tft 先构造所以顺序有效
};
