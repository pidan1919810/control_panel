#include "sensor.h"
#include "pins.h"
#include <Wire.h>

bool Sensor::init() {
    Wire.begin(AHT_SDA, AHT_SCL);
    delay(50);

    if (!aht.begin()) {
        connected = false;
        snprintf(errMsg, sizeof(errMsg), "AHT10 not found");
        return false;
    }

    connected = true;
    snprintf(errMsg, sizeof(errMsg), "OK");
    return true;
}

bool Sensor::read(float& temperature, float& humidity) {
    if (!connected) return false;

    sensors_event_t hum, temp;
    if (!aht.getEvent(&hum, &temp)) {
        snprintf(errMsg, sizeof(errMsg), "Read failed");
        return false;
    }

    temperature = temp.temperature;
    humidity    = hum.relative_humidity;

    snprintf(errMsg, sizeof(errMsg), "OK");
    return true;
}
