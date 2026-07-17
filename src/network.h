#ifndef NETWORK_H
#define NETWORK_H

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <functional>
#include "persistence.h"
#include "config.h"

// 前向声明
class AppContext;

// 设备类型
enum DeviceType : uint8_t {
    DEVICE_SWITCH = 0,
    DEVICE_LIGHT  = 1,
    DEVICE_MEDIA_PLAYER = 2
};

struct DeviceInfo {
    char name[24];
    char dispId[8];
    char entityId[64];   // HA entity_id，如 "light.living_room"
    char domain[16];     // HA domain，如 "light", "switch", "fan"
    DeviceType type;
    bool state;
    // Light-specific fields
    uint8_t brightness;
    uint16_t colorTemp;
    uint8_t rgb[3];
    // Media player fields
    uint8_t volume;          // 0-100
    char mediaTitle[32];     // 当前播放曲目
};

class NetworkManager {
public:
    void init();
    void loop();

    /// 设置 AppContext 引用（依赖注入）
    void setContext(AppContext* ctx) { appCtx = ctx; }

    void publishSensor(float temp, float humid);
    bool isWiFiConnected();
    bool isMqttConnected();

    // 设置运行时凭据（配网系统调用）
    void setCreds(const NetworkCreds& c) { creds = c; credsSet = true; }

    int  deviceCount() const { return devCount; }
    const char* deviceName(int idx);
    bool deviceState(int idx);
    DeviceType deviceType(int idx);
    uint8_t deviceBrightness(int idx);
    uint16_t deviceColorTemp(int idx);
    const uint8_t* deviceRGB(int idx);
    const char* deviceEntityId(int idx);
    const char* deviceDomain(int idx);

    // 设备控制（通过 HA REST API）
    void toggleDevice(int idx);
    void setLightBrightness(int idx, uint8_t val);
    void setLightColorTemp(int idx, uint16_t val);
    void setLightRGB(int idx, uint8_t r, uint8_t g, uint8_t b);

    // 媒体播放器控制
    void mediaPlay(int idx);
    void mediaPause(int idx);
    void mediaNext(int idx);
    void mediaPrev(int idx);
    void mediaVolumeSet(int idx, uint8_t volume); // 0-100
    int  mediaVolume(int idx);  // 当前音量

    // 状态轮询（主循环定期调用）
    void pollDeviceStates();

    using BgColorCallback = std::function<void(uint16_t)>;
    using BrightnessCallback = std::function<void(uint8_t)>;
    using AccentColorCallback = std::function<void(uint16_t)>;

    void setBgColorCallback(BgColorCallback cb);
    void setBrightnessCallback(BrightnessCallback cb);
    void setAccentColorCallback(AccentColorCallback cb);

    void publishRaw(const char* topic, const char* payload, bool retain);

    // 查询 entity 解析状态
    bool isEntitiesResolved() const { return entitiesResolved; }
    // HA REST API 是否可达（基于最近 poll 结果）
    bool isHAConnected() const { return haPollOk; }

    // 获取当前 topic prefix（供 static 回调使用）
    const char* getTopicPrefix() const {
        return (credsSet && strlen(creds.mqttTopicPrefix)) ? creds.mqttTopicPrefix : MQTT_TOPIC_PREFIX;
    }

    // 获取 HA 连接信息（供 weather 等模块使用）
    void getHAConfig(char* hostOut, size_t hostSize, uint16_t* portOut,
                     char* tokenOut, size_t tokenSize) const {
        const char* h = (credsSet && strlen(creds.haHost)) ? creds.haHost : HA_HOST;
        const char* t = (credsSet && strlen(creds.haToken)) ? creds.haToken : HA_TOKEN;
        uint16_t p = (credsSet && creds.haPort) ? creds.haPort : HA_PORT;
        strncpy(hostOut, h, hostSize - 1); hostOut[hostSize - 1] = '\0';
        strncpy(tokenOut, t, tokenSize - 1); tokenOut[tokenSize - 1] = '\0';
        if (portOut) *portOut = p;
    }

private:
    static void mqttCallback(char* topic, byte* payload, unsigned int length);

    WiFiClient wifiClient;
    PubSubClient mqtt{wifiClient};
    unsigned long lastReconnectAttempt = 0;
    unsigned long lastStatePoll = 0;
    bool entitiesResolved = false;
    bool haPollOk = false;
    bool credsSet = false;
    NetworkCreds creds;

    int devCount = 0;
    DeviceInfo devices[MAX_DEVICES];
    BgColorCallback bgColorCb = nullptr;
    BrightnessCallback brightnessCb = nullptr;
    AccentColorCallback accentCb = nullptr;

    // AppContext 引用（可选，用于依赖注入）
    AppContext* appCtx = nullptr;

    void connectWiFi();
    void connectMqtt();
    void resolveEntities();
    void setupDevices();
    void addDevice(const char* name, DeviceType type);
};

extern NetworkManager net;
#endif
