#include "weather.h"
#include "config.h"
#include "network.h"

WeatherManager weather;

// ============================================================
void WeatherManager::init(const char* weatherEntityId) {
    if (weatherEntityId && strlen(weatherEntityId) > 0) {
        strncpy(entityId, weatherEntityId, sizeof(entityId) - 1);
        entityId[sizeof(entityId) - 1] = '\0';
    }

    // 如果已通过 setHAConfig 设置了连接参数，跳过从 NetworkManager 读取
    if (strlen(haHost) == 0) {
        // 从 NetworkManager 获取 HA 连接信息
        char haHostBuf[64] = "";
        char haTokenBuf[256] = "";
        net.getHAConfig(haHostBuf, sizeof(haHostBuf), &haPort, haTokenBuf, sizeof(haTokenBuf));
        if (strlen(haHostBuf) > 0) {
            strncpy(haHost, haHostBuf, sizeof(haHost) - 1);
            haHost[sizeof(haHost) - 1] = '\0';
            snprintf(authHeader, sizeof(authHeader), "Bearer %s", haTokenBuf);
        }
    }

    if (strlen(haHost) > 0) {
        initialized = (strlen(entityId) > 0);
        Serial.printf("[Weather] Init: %s (entity: %s)\n", haHost, initialized ? entityId : "NONE");
    } else {
        Serial.println("[Weather] Init skipped: no HA config");
    }
}

void WeatherManager::setHAConfig(const char* host, uint16_t port, const char* token) {
    if (host && strlen(host) > 0) {
        strncpy(haHost, host, sizeof(haHost) - 1);
        haHost[sizeof(haHost) - 1] = '\0';
    }
    haPort = port;
    if (token && strlen(token) > 0) {
        snprintf(authHeader, sizeof(authHeader), "Bearer %s", token);
    }
    initialized = (strlen(haHost) > 0 && strlen(entityId) > 0);
}

void WeatherManager::setEntityId(const char* eid) {
    if (eid && strlen(eid) > 0) {
        strncpy(entityId, eid, sizeof(entityId) - 1);
        entityId[sizeof(entityId) - 1] = '\0';
        initialized = (strlen(haHost) > 0);
    }
}

// ============================================================
// 刷新天气数据
// ============================================================
bool WeatherManager::refresh() {
    if (!initialized || strlen(entityId) == 0) {
        // 尝试 auto-discover：搜索第一个 weather.* 实体
        if (!autoDiscoverEntity()) {
            return false;
        }
    }

    char url[256];
    WiFiClient client;
    HTTPClient http;

    snprintf(url, sizeof(url), "http://%s:%u/api/states/%s", haHost, haPort, entityId);

    http.begin(client, url);
    http.addHeader("Authorization", authHeader);
    int code = http.GET();

    if (code != 200) {
        Serial.printf("[Weather] GET %s -> %d\n", entityId, code);
        http.end();
        return false;
    }

    String body = http.getString();
    http.end();

    bool ok = parseWeatherJson(body, data);
    if (ok) {
        data.valid = true;
        data.entityId[0] = '\0';  // 不存储 entity 到 data 中
        lastRefresh = millis();
        Serial.printf("[Weather] OK: %.1f°C %s %d%%\n",
            data.temperature, data.conditionText, data.humidity);
    }
    return ok;
}

// ============================================================
// 从 HA JSON 解析天气数据
// ============================================================
bool WeatherManager::parseWeatherJson(const String& json, WeatherData& out) {
    // 使用简单字符串搜索而非完整 JSON 库（减少内存占用）
    // 提取 "state":"<condition>"
    out.condition = WEATHER_UNKNOWN;
    out.conditionText[0] = '\0';

    int si = json.indexOf("\"state\":\"");
    if (si >= 0) {
        si += 9;
        int se = json.indexOf('"', si);
        if (se > si) {
            String cond = json.substring(si, se);
            cond.toLowerCase();
            strncpy(out.conditionText, cond.c_str(), sizeof(out.conditionText) - 1);

            if (cond == "sunny" || cond == "clear")           out.condition = WEATHER_SUNNY;
            else if (cond == "cloudy")                         out.condition = WEATHER_CLOUDY;
            else if (cond == "partlycloudy")                   out.condition = WEATHER_PARTLY_CLOUDY;
            else if (cond == "rainy" || cond == "rain")        out.condition = WEATHER_RAINY;
            else if (cond == "pouring" || cond == "heavyrain") out.condition = WEATHER_RAINY;
            else if (cond == "lightrain" || cond == "drizzle") out.condition = WEATHER_RAINY_LIGHT;
            else if (cond == "snowy" || cond == "snow")        out.condition = WEATHER_SNOWY;
            else if (cond == "fog" || cond == "foggy")        out.condition = WEATHER_FOGGY;
            else if (cond == "thunderstorm" || cond == "lightning") out.condition = WEATHER_THUNDERSTORM;
            else if (cond == "windy")                          out.condition = WEATHER_WINDY;
        }
    }

    // 提取 "temperature":<value>
    out.temperature = NAN;
    int ti = json.indexOf("\"temperature\":");
    if (ti >= 0) {
        ti += 14;
        int te = json.indexOf(',', ti);
        if (te < 0) te = json.indexOf('}', ti);
        if (te > ti) {
            out.temperature = json.substring(ti, te).toFloat();
        }
    }

    // 提取 "humidity":<value>
    out.humidity = 0;
    int hi = json.indexOf("\"humidity\":");
    if (hi >= 0) {
        hi += 10;
        int he = json.indexOf(',', hi);
        if (he < 0) he = json.indexOf('}', hi);
        if (he > hi) {
            out.humidity = (uint8_t)json.substring(hi, he).toInt();
        }
    }

    return (si >= 0);  // 至少找到了 state 字段就算成功
}

// ============================================================
// 自动发现 HA 中的 weather 实体
// ============================================================
bool WeatherManager::autoDiscoverEntity() {
    if (strlen(haHost) == 0) return false;

    char url[256];
    WiFiClient client;
    HTTPClient http;

    snprintf(url, sizeof(url), "http://%s:%u/api/states", haHost, haPort);
    http.begin(client, url);
    http.addHeader("Authorization", authHeader);
    int code = http.GET();

    if (code != 200) { http.end(); return false; }

    String body = http.getString();
    http.end();

    // 搜索 "entity_id":"weather." 模式
    const char pattern[] = "\"entity_id\":\"weather.";
    int pos = 0;
    while (true) {
        int f = body.indexOf(pattern, pos);
        if (f < 0) break;
        f += 15;  // skip past "\"entity_id\":\"weather."
        int e = body.indexOf('"', f);
        if (e > f) {
            String eid = body.substring(f, e);
            snprintf(entityId, sizeof(entityId), "weather.%s", eid.c_str());
            initialized = true;
            Serial.printf("[Weather] Auto-discovered: %s\n", entityId);
            return true;
        }
        pos = f + 1;
    }

    Serial.println("[Weather] No weather entity found in HA");
    return false;
}

// ============================================================
// 辅助方法
// ============================================================
unsigned long WeatherManager::getAge() const {
    if (lastRefresh == 0) return 0;
    return (millis() - lastRefresh) / 1000;
}

const char* WeatherManager::getIconChar() const {
    switch (data.condition) {
        case WEATHER_SUNNY:         return "S";  // ☀
        case WEATHER_PARTLY_CLOUDY: return "PC"; // ⛅
        case WEATHER_CLOUDY:        return "C";  // ☁
        case WEATHER_RAINY:         return "R";  // 🌧
        case WEATHER_RAINY_LIGHT:   return "r";  // 🌦
        case WEATHER_SNOWY:         return "Sn"; // ❄
        case WEATHER_FOGGY:         return "F";  // 🌫
        case WEATHER_THUNDERSTORM:  return "T";  // ⛈
        case WEATHER_WINDY:         return "W";  // 💨
        default:                    return "?";
    }
}
