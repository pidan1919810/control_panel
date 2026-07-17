#include "components/topbar.h"

TopBar::TopBar(Display& display) : disp(display) {}

void TopBar::draw(const char* title) {
    auto& s = disp.getSprite();
    s.fillRect(0, 0, SCR_W, TOP_BAR_H, CLR_CARD);
    s.setTextFont(1);
    s.setTextColor(CLR_TEXT, CLR_CARD);
    s.drawString(title, PAD_X, PAD_Y + 1);
}

void TopBar::drawWithLabel(const char* title, const char* label, uint16_t labelColor) {
    auto& s = disp.getSprite();
    s.fillRect(0, 0, SCR_W, TOP_BAR_H, CLR_CARD);
    s.setTextFont(1);
    s.setTextColor(CLR_TEXT, CLR_CARD);
    s.drawString(title, PAD_X, PAD_Y + 1);
    s.setTextColor(labelColor, CLR_CARD);
    s.drawString(label, 90, PAD_Y + 1);
}

void TopBar::drawWithStatus(const char* title, bool wifiOn, bool mqttOn) {
    auto& s = disp.getSprite();
    s.fillRect(0, 0, SCR_W, TOP_BAR_H, CLR_CARD);
    s.setTextFont(1);
    s.setTextColor(CLR_TEXT, CLR_CARD);
    s.drawString(title, PAD_X, PAD_Y + 1);
    drawWifiDot(wifiOn);
    drawMqttDot(mqttOn);
}

void TopBar::drawFull(const char* title, const char* label, uint16_t labelColor, bool wifiOn) {
    auto& s = disp.getSprite();
    s.fillRect(0, 0, SCR_W, TOP_BAR_H, CLR_CARD);
    s.setTextFont(1);
    s.setTextColor(CLR_TEXT, CLR_CARD);
    s.drawString(title, PAD_X, PAD_Y + 1);
    s.setTextColor(labelColor, CLR_CARD);
    s.drawString(label, 90, PAD_Y + 1);
    drawWifiDot(wifiOn);
}

void TopBar::drawWifiDot(bool on) {
    auto& s = disp.getSprite();
    s.fillCircle(150, 6, 2, on ? CLR_STATUS_ON : CLR_ALERT);
    s.setTextColor(CLR_TEXT, CLR_CARD);
    s.drawString("W", 155, PAD_Y + 1);
}

void TopBar::drawMqttDot(bool on) {
    auto& s = disp.getSprite();
    s.fillCircle(132, 6, 2, on ? CLR_STATUS_ON : CLR_ALERT);
    s.drawString("M", 137, PAD_Y + 1);
}
