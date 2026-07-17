#pragma once

#include <Arduino.h>
#include "display.h"

// 统一底栏组件 — 12px 高，用于屏保/仪表盘/灯光页
class BottomBar {
public:
    BottomBar(Display& display);

    // 温湿度 + 设备状态指示灯
    // getDeviceState: 回调函数，传入设备索引返回开关状态
    void draw(float temp, float humid, int deviceCount,
              bool (*getDeviceState)(int idx));

    // Toast 消息（覆盖底栏）
    void drawToast(const char* msg, uint16_t color);

private:
    Display& disp;
};
