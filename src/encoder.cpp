#include "encoder.h"
#include "pins.h"

AiEsp32RotaryEncoder* Encoder::pEncoder = nullptr;

// ---------- ISR ----------
void IRAM_ATTR Encoder::isrReadEncoder() {
    if (pEncoder) pEncoder->readEncoder_ISR();
}

// ---------- 初始化 ----------
void Encoder::init() {
    // AiEsp32RotaryEncoder 构造函数内部会自动设 CLK/DT 的 pinMode
    // 第 6 参数 false：使用 INPUT_PULLUP（默认 true 会错用 INPUT_PULLDOWN）
    enc = AiEsp32RotaryEncoder(ENC_CLK, ENC_DT, ENC_SW, -1, 4, false);
    pEncoder = &enc;

    // 按钮引脚需要手动设（构造函数不管）
    pinMode(ENC_SW, INPUT_PULLUP);

    enc.setBoundaries(-10000, 10000, false);
    enc.setAcceleration(50);

    attachInterrupt(digitalPinToInterrupt(ENC_CLK), isrReadEncoder, CHANGE);
    attachInterrupt(digitalPinToInterrupt(ENC_DT),  isrReadEncoder, CHANGE);
}

// ---------- 读取旋转方向（每次调用返回一次变化）----------
EncDir Encoder::readDirection() {
    int32_t delta = enc.encoderChanged();
    if (delta > 0) return ENC_CW;
    if (delta < 0) return ENC_CCW;
    return ENC_NONE;
}

// ---------- 按钮事件检测 ----------
BtnEvent Encoder::readButton() {
    bool pressed = (digitalRead(ENC_SW) == LOW);  // 按下 = LOW
    static bool lastSw = HIGH;
    static unsigned long pressStart = 0;
    static bool longFired = false;
    static bool waitRelease = false;

    // 下降沿：按钮按下
    if (pressed && lastSw == HIGH) {
        pressStart = millis();
        longFired = false;
        waitRelease = false;
        lastSw = LOW;
        return BTN_NONE;
    }

    // 上升沿：按钮释放
    if (!pressed && lastSw == LOW) {
        lastSw = HIGH;
        if (!longFired) {
            unsigned long dur = millis() - pressStart;
            if (dur >= 30 && dur < 800) return BTN_CLICK;
        }
        return BTN_NONE;
    }

    // 持续按住 → 长按
    if (pressed && !longFired && (millis() - pressStart >= 800)) {
        longFired = true;
        return BTN_LONG_PRESS;
    }

    return BTN_NONE;
}

// ---------- 计数器 ----------
int32_t Encoder::getCounter() {
    return enc.readEncoder();
}

void Encoder::resetCounter(int32_t val) {
    enc.setEncoderValue(val);
}
