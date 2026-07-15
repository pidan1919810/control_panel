#ifndef NETWORK_H
#define NETWORK_H

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>

#define MAX_DEVICES 8

struct DeviceInfo {
    char name[24];
    char dispId[8];
    char stateTopic[64];
    char cmdTopic[64];
    bool state;
};

class NetworkManager {
public:
    void init();
    void loop();
    void publishSensor(float temp, float humid);
    bool isWiFiConnected();
    bool isMqttConnected();

    int  deviceCount() const { return devCount; }
    const char* deviceName(int idx);
    bool deviceState(int idx);
    void toggleDevice(int idx);

    using BgColorCallback = void (*)(uint16_t);
    using BrightnessCallback = void (*)(uint8_t);
    using AccentColorCallback = void (*)(uint16_t);

    void setBgColorCallback(BgColorCallback cb);
    void setBrightnessCallback(BrightnessCallback cb);
    void setAccentColorCallback(AccentColorCallback cb);

    void publishRaw(const char* topic, const char* payload, bool retain);

private:
    static void mqttCallback(char* topic, byte* payload, unsigned int length);

    WiFiClient wifiClient;
    PubSubClient mqtt{wifiClient};
    unsigned long lastReconnectAttempt = 0;

    int devCount = 0;
    DeviceInfo devices[MAX_DEVICES];
    BgColorCallback bgColorCb = nullptr;
    BrightnessCallback brightnessCb = nullptr;
    AccentColorCallback accentCb = nullptr;

    void connectWiFi();
    void connectMqtt();
    void publishDiscovery();
    void setupDevices();
    void addDevice(const char* name, const char* stateT, const char* cmdT);
    void clearDevices();
    void updateStateFromTopic(const char* topic, const char* payload);
};

extern NetworkManager net;
#endif
