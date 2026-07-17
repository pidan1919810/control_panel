#pragma once

#include <Arduino.h>
#include <TFT_eSPI.h>

// 页面尺寸（横屏 160x128）
#define SCR_W   160
#define SCR_H   128

// 颜色常量 — 基础
#define CLR_BG      TFT_BLACK
#define CLR_TEXT    0xE73C       // 暖白主文字
#define CLR_SURFACE 0x18E3       // 深灰黑表面背景
#define CLR_ACCENT_DEF 0xFD20    // 默认琥珀金 accent
#define CLR_WARN    TFT_YELLOW
#define CLR_ALERT   TFT_RED
#define CLR_DIM     TFT_DARKGREY

// 颜色常量 — 设计系统
#define CLR_PANEL       0x2104       // 面板/底栏背景
#define CLR_CARD        CLR_PANEL    // 卡片/顶栏背景（与面板统一）
#define CLR_CARD_BG     0x10A2       // 卡片背景（选中行用）
#define CLR_DIVIDER     0x3186       // 分隔线
#define CLR_STATUS_ON   0x07E0       // 绿色状态（=TFT_GREEN）
#define CLR_STATUS_OFF  0x4228       // 暗灰 OFF 状态
#define CLR_MUTED       0x8410       // 弱化文字

// 设计系统 — 布局尺寸
#define PAD_X           6
#define PAD_Y           2
#define ROW_H           22
#define BAR_H           12
#define TOP_BAR_H       12
#define RADIUS_SM       3
#define RADIUS_MD       3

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
    void drawMiniProgressBar(int x, int y, int w, uint8_t percent, uint16_t fg, uint16_t bg);

    // 图标
    void drawThermometer(int x, int y, float temp);
    void drawDroplet(int x, int y);

    // 获取 Sprite 引用（供 UI 页面直接绘制）
    TFT_eSprite& getSprite() { return spr; }

    // 获取底层 TFT_eSPI 引用（供 LVGL 驱动使用）
    TFT_eSPI& getTFT() { return tft; }

private:
    TFT_eSPI   tft;
    TFT_eSprite spr{&tft};  // 离屏缓冲，tft 先构造所以顺序有效
};
