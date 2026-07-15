#include "display.h"
#include "pins.h"

void Display::init() {
    tft.init();
    tft.setRotation(1);    // 横屏：USB 口在左侧
    tft.fillScreen(CLR_BG);

    // 背光
    pinMode(TFT_BL, OUTPUT);
    setBrightness(80);

    tft.setTextWrap(false);

    // 创建 Sprite 离屏缓冲（128×160×2 = 40 KB）
    spr.createSprite(SCR_W, SCR_H);
    spr.fillSprite(CLR_BG);
    spr.setTextWrap(false);
}

void Display::setBrightness(uint8_t level) {
    if (level > 100) level = 100;
    analogWrite(TFT_BL, map(level, 0, 100, 0, 255));
}

// ========== Sprite 帧控制 ==========

void Display::beginFrame() {
    spr.fillSprite(CLR_BG);
}

void Display::endFrame() {
    spr.pushSprite(0, 0);
}

// ========== 基础绘制（全部画到 Sprite）==========

void Display::clear() {
    spr.fillSprite(CLR_BG);
}

void Display::fill(uint16_t color) {
    spr.fillSprite(color);
}

void Display::drawCenteredText(const char* text, int y, uint8_t font, uint16_t color) {
    spr.setTextFont(font);
    spr.setTextColor(color, CLR_BG);
    int16_t x = (spr.width() - spr.textWidth(text)) / 2;
    if (x < 0) x = 0;
    spr.drawString(text, x, y);
}

void Display::drawRightText(const char* text, int x, int y, uint8_t font, uint16_t color) {
    spr.setTextFont(font);
    spr.setTextColor(color, CLR_BG);
    int16_t rx = x - spr.textWidth(text);
    if (rx < 0) rx = 0;
    spr.drawString(text, rx, y);
}

void Display::drawProgressBar(int x, int y, int w, int h, uint8_t percent, uint16_t fg, uint16_t bg) {
    if (percent > 100) percent = 100;
    spr.fillRoundRect(x, y, w, h, 3, bg);
    int fw = map(percent, 0, 100, 2, w - 2);
    if (fw < 2) fw = 2;
    spr.fillRoundRect(x + 1, y + 1, fw, h - 2, 2, fg);
}

// ---------- 简易图标 ----------

void Display::drawThermometer(int x, int y, float temp) {
    uint16_t clr = (temp > 35.0f) ? CLR_ALERT : (temp > 28.0f) ? CLR_WARN : CLR_ACCENT;
    spr.fillCircle(x + 4, y + 14, 5, clr);
    spr.drawCircle(x + 4, y + 14, 5, TFT_WHITE);
    spr.fillRect(x + 2, y, 4, 14, clr);
    spr.drawRect(x + 2, y, 4, 14, TFT_WHITE);
    spr.drawFastHLine(x + 6, y + 4, 3, TFT_WHITE);
}

void Display::drawDroplet(int x, int y) {
    uint16_t clr = TFT_CYAN;
    spr.fillTriangle(x + 4, y, x, y + 10, x + 8, y + 10, clr);
    spr.fillCircle(x + 4, y + 9, 4, clr);
    spr.drawCircle(x + 4, y + 9, 4, TFT_WHITE);
}
