#include "display.h"
#include "pins.h"
#include "config.h"

void Display::init() {
    tft.init();
    tft.setRotation(1);
    tft.fillScreen(DEFAULT_BG_COLOR);

    pinMode(TFT_BL, OUTPUT);
    setBrightness(DEFAULT_BRIGHTNESS);

    tft.setTextWrap(false);

    spr.createSprite(SCR_W, SCR_H);
    spr.fillSprite(DEFAULT_BG_COLOR);
    spr.setTextWrap(false);
}

void Display::setBrightness(uint8_t level) {
    if (level > 100) level = 100;
    analogWrite(TFT_BL, map(level, 0, 100, 0, 255));
}

void Display::beginFrame() {
    spr.fillSprite(CLR_SURFACE);
}

void Display::endFrame() {
    spr.pushSprite(0, 0);
}

void Display::clear() {
    spr.fillSprite(DEFAULT_BG_COLOR);
}

void Display::fill(uint16_t color) {
    spr.fillSprite(color);
}

void Display::drawCenteredText(const char* text, int y, uint8_t font, uint16_t color) {
    spr.setTextFont(font);
    spr.setTextColor(color, CLR_SURFACE);
    int16_t x = (spr.width() - spr.textWidth(text)) / 2;
    if (x < 0) x = 0;
    spr.drawString(text, x, y);
}

void Display::drawRightText(const char* text, int x, int y, uint8_t font, uint16_t color) {
    spr.setTextFont(font);
    spr.setTextColor(color, CLR_SURFACE);
    int16_t rx = x - spr.textWidth(text);
    if (rx < 0) rx = 0;
    spr.drawString(text, rx, y);
}

void Display::drawMiniProgressBar(int x, int y, int w, uint8_t percent, uint16_t fg, uint16_t bg) {
    if (percent > 100) percent = 100;
    int h = 6;
    spr.fillRoundRect(x, y, w, h, 2, bg);
    int fw = map(percent, 0, 100, 2, w - 2);
    if (fw < 2) fw = 2;
    spr.fillRoundRect(x + 1, y + 1, fw, h - 2, 2, fg);
}

void Display::drawProgressBar(int x, int y, int w, int h, uint8_t percent, uint16_t fg, uint16_t bg) {
    if (percent > 100) percent = 100;
    spr.fillRoundRect(x, y, w, h, 3, bg);
    int fw = map(percent, 0, 100, 2, w - 2);
    if (fw < 2) fw = 2;
    spr.fillRoundRect(x + 1, y + 1, fw, h - 2, 2, fg);
}

void Display::drawThermometer(int x, int y, float temp) {
    uint16_t clr = TFT_CYAN;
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
