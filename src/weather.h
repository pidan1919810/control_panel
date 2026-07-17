#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>

// 天气状况枚举（简化版）
enum WeatherCondition {
    WEATHER_UNKNOWN = 0,
    WEATHER_SUNNY,
    WEATHER_CLOUDY,
    WEATHER_PARTLY_CLOUDY,
    WEATHER_RAINY,
    WEATHER_RAINY_LIGHT,
    WEATHER_SNOWY,
    WEATHER_FOGGY,
    WEATHER_THUNDERSTORM,
    WEATHER_WINDY,
};

// 天气数据结构
struct WeatherData {
    float temperature = NAN;       // 温度 °C
    uint8_t humidity = 0;          // 湿度 %
    WeatherCondition condition = WEATHER_UNKNOWN;
    char conditionText[16] = "";   // 文本描述（如 "多云"）
    bool valid = false;
    char entityId[48] = "";        // HA entity_id
};

/**
 * WeatherManager — 天气信息获取
 * 
 * 通过 HA REST API 获取 weather 实体状态。
 * 在 config.h 中配置 WEATHER_ENTITY_ID（如 "weather.home"）。
 */
class WeatherManager {
public:
    void init(const char* weatherEntityId);
    void setEntityId(const char* eid);

    /// 设置 HA 连接参数（依赖注入，替代从 NetworkManager 读取）
    void setHAConfig(const char* host, uint16_t port, const char* token);

    // 刷新天气数据（建议每 10-30 分钟调用一次）
    // 返回 true 表示成功获取
    bool refresh();

    // 获取最新数据
    const WeatherData& getData() const { return data; }
    bool isReady() const { return data.valid; }

    // 上次刷新距今秒数
    unsigned long getAge() const;

    // 天气图标字符（可显示在屏幕上的简单符号）
    const char* getIconChar() const;

private:
    WeatherData data;
    unsigned long lastRefresh = 0;
    char haHost[64] = "";
    uint16_t haPort = 8123;
    char authHeader[256] = "";
    char entityId[48] = "";
    bool initialized = false;

    // 从 HA state 字符串解析 weather 属性
    bool parseWeatherJson(const String& json, WeatherData& out);

    // 自动发现 HA 中的 weather 实体
    bool autoDiscoverEntity();
};

extern WeatherManager weather;
