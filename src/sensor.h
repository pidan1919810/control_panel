#pragma once

#include <Arduino.h>
#include <Adafruit_AHTX0.h>

class Sensor {
public:
    bool init();
    bool read(float& temperature, float& humidity);
    bool isConnected() const { return connected; }
    const char* lastError() const { return errMsg; }

private:
    Adafruit_AHTX0 aht;
    bool connected = false;
    char errMsg[32];
};
