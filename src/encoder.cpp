#include "encoder.h"
#include "pins.h"
#include "config.h"

AiEsp32RotaryEncoder* Encoder::pEncoder = nullptr;

void IRAM_ATTR Encoder::isrReadEncoder() {
    if (pEncoder) pEncoder->readEncoder_ISR();
}

void Encoder::init() {
    enc = AiEsp32RotaryEncoder(ENC_CLK, ENC_DT, ENC_SW, -1, ENC_STEPS, false);
    pEncoder = &enc;

    pinMode(ENC_SW, INPUT_PULLUP);

    enc.setBoundaries(ENC_MIN, ENC_MAX, false);
    enc.setAcceleration(ENC_ACCELERATION);

    attachInterrupt(digitalPinToInterrupt(ENC_CLK), isrReadEncoder, CHANGE);
    attachInterrupt(digitalPinToInterrupt(ENC_DT),  isrReadEncoder, CHANGE);
}

EncDir Encoder::readDirection() {
    int32_t delta = enc.encoderChanged();
    if (delta > 0) return ENC_CW;
    if (delta < 0) return ENC_CCW;
    return ENC_NONE;
}

BtnEvent Encoder::readButton() {
    bool pressed = (digitalRead(ENC_SW) == LOW);
    static bool lastSw = HIGH;
    static unsigned long pressStart = 0;
    static bool longFired = false;
    static bool waitRelease = false;

    if (pressed && lastSw == HIGH) {
        pressStart = millis();
        heldSince = pressStart;
        heldReported = false;
        longFired = false;
        waitRelease = false;
        lastSw = LOW;
        return BTN_NONE;
    }

    if (!pressed && lastSw == LOW) {
        lastSw = HIGH;
        heldSince = 0;
        heldReported = false;
        if (!longFired) {
            unsigned long dur = millis() - pressStart;
            if (dur >= BTN_DEBOUNCE_MS && dur < BTN_LONG_PRESS_MS) return BTN_CLICK;
        }
        return BTN_NONE;
    }

    if (pressed && !longFired && (millis() - pressStart >= BTN_LONG_PRESS_MS)) {
        longFired = true;
        return BTN_LONG_PRESS;
    }

    return BTN_NONE;
}

int32_t Encoder::getCounter() {
    return enc.readEncoder();
}

void Encoder::resetCounter(int32_t val) {
    enc.setEncoderValue(val);
}

bool Encoder::isButtonHeld(uint32_t ms) {
    if (digitalRead(ENC_SW) == LOW) {
        if (heldSince == 0) {
            return false;
        }
        return (millis() - heldSince >= ms);
    }
    return false;
}
