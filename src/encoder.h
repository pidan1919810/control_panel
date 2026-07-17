#pragma once

#include <Arduino.h>
#include <AiEsp32RotaryEncoder.h>

// 编码器方向
enum EncDir { ENC_NONE = 0, ENC_CW = 1, ENC_CCW = -1 };

// 按钮事件
enum BtnEvent {
    BTN_NONE = 0,
    BTN_CLICK,       // 短按单击
    BTN_LONG_PRESS,  // 长按 (> 800ms)
};

class Encoder {
public:
    void init();
    EncDir readDirection();       // 读取旋转方向（单次调用返回一次变化）
    BtnEvent readButton();        // 读取按钮事件
    int32_t getCounter();        // 当前计数值
    void resetCounter(int32_t val = 0);

    // 检查按钮是否持续按住超过给定毫秒数（用于恢复出厂等操作）
    bool isButtonHeld(uint32_t ms);

private:
    static void IRAM_ATTR isrReadEncoder();  // ISR
    static AiEsp32RotaryEncoder* pEncoder;   // ISR 用的静态指针

    AiEsp32RotaryEncoder enc;
    unsigned long btnLastPress = 0;
    bool btnPressed = false;
    unsigned long heldSince = 0;
    bool heldReported = false;
};
