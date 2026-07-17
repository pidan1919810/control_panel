#pragma once

#include <Arduino.h>
#include "display.h"

// 统一顶栏组件 — 12px 高，用于仪表盘/灯光/设置页
class TopBar {
public:
    TopBar(Display& display);

    // 简单标题
    void draw(const char* title);

    // 标题 + 右侧标签（如 "LIGHT"）
    void drawWithLabel(const char* title, const char* label, uint16_t labelColor);

    // 标题 + WiFi/MQTT 状态指示灯
    void drawWithStatus(const char* title, bool wifiOn, bool mqttOn);

    // 标题 + 右侧标签 + WiFi 指示灯
    void drawFull(const char* title, const char* label, uint16_t labelColor, bool wifiOn);

private:
    Display& disp;

    void drawWifiDot(bool on);
    void drawMqttDot(bool on);
};
