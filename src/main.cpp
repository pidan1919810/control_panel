#include <Arduino.h>
#include "app.h"
#include "display.h"
#include "sensor.h"
#include "config.h"

// ============================================================
// main.cpp — 应用程序入口
// 初始化和调度委托给 App 类，此文件仅保留入口和辅助函数。
// ============================================================

// 全局引用（在 app.cpp 中定义）
extern Display display;
extern bool sensorOk;

// ============================================================
void setup() {
    app.setup();
}

void loop() {
    app.loop();
}

// ============================================================
// 辅助函数 — 由 App 类通过 extern 声明调用
// ============================================================

void showBootScreen() {
    display.beginFrame();
    display.drawCenteredText("Control Panel", 30, 2, TFT_CYAN);
    display.drawCenteredText("Desk Dashboard", 56, 2, TFT_WHITE);
    display.drawCenteredText("WiFi + MQTT", 80, 1, TFT_DARKGREY);
    if (sensorOk) {
        display.drawCenteredText("AHT10 Ready", 100, 1, TFT_GREEN);
    } else {
        display.drawCenteredText("AHT10: NOT FOUND", 100, 1, TFT_RED);
    }
    display.endFrame();
    for (int p = 0; p <= 100; p += 5) {
        display.drawProgressBar(30, 110, 100, 10, p, TFT_GREEN, TFT_DARKGREY);
        display.endFrame();
        delay(30);
    }
}

void showProvisionScreen() {
    display.clear();
    display.endFrame();
    delay(100);

    for (int i = 0; i < 6; i++) {
        display.beginFrame();
        display.drawCenteredText("Welcome!", 20, 2, TFT_CYAN);
        display.drawCenteredText("Connect to AP:", 48, 1, TFT_WHITE);
        display.drawCenteredText("ControlPanel-Setup", 64, 1, TFT_YELLOW);
        display.drawCenteredText("Open browser to", 80, 1, TFT_DARKGREY);
        display.drawCenteredText("192.168.4.1", 90, 1, TFT_GREEN);
        display.drawCenteredText("to configure", 100, 1, TFT_GREEN);

        {
            char dot[6] = ".....";
            int d = i % 5;
            dot[d] = ' ';
            char waiting[16];
            snprintf(waiting, sizeof(waiting), "Waiting%s", dot);
            display.drawCenteredText(waiting, 120, 1, TFT_DARKGREY);
        }
        display.endFrame();
        delay(800);
    }
}
