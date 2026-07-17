#include "ha_api.h"
#include <WiFi.h>
#include <HTTPClient.h>

static char haHost[64] = "";
static uint16_t haPort = 8123;
static char authHeader[256] = "";  // "Bearer <token>"

void haInit(const char* host, uint16_t port, const char* token) {
    strncpy(haHost, host, sizeof(haHost) - 1);
    haHost[sizeof(haHost) - 1] = '\0';
    haPort = port;
    snprintf(authHeader, sizeof(authHeader), "Bearer %s", token);
}

// ---- HTTP 辅助 ----
static WiFiClient wifiClient;

// 执行 HTTP GET 并返回 body 字符串（空字符串表示失败）
static String httpGet(const char* url) {
    HTTPClient http;
    http.begin(wifiClient, url);
    http.addHeader("Authorization", authHeader);
    int code = http.GET();
    if (code != 200) {
        Serial.printf("[HA] GET %s -> %d\n", url, code);
        http.end();
        return String();
    }
    String body = http.getString();
    http.end();
    return body;
}

// 执行 HTTP POST 并返回 true 表示成功
static bool httpPost(const char* url, const char* jsonBody) {
    HTTPClient http;
    http.begin(wifiClient, url);
    http.addHeader("Authorization", authHeader);
    http.addHeader("Content-Type", "application/json");
    int code = http.POST((uint8_t*)jsonBody, strlen(jsonBody));
    http.end();
    if (code < 200 || code >= 300) {
        Serial.printf("[HA] POST %s -> %d\n", url, code);
        return false;
    }
    return true;
}

// ---- 从 entity_id 提取 domain（如 "light.living_room" -> "light"）----
static void extractDomain(const String& eid, char* domainOut, size_t domainSize) {
    int dot = eid.indexOf('.');
    if (dot > 0) {
        strncpy(domainOut, eid.substring(0, dot).c_str(), domainSize - 1);
        domainOut[domainSize - 1] = '\0';
    } else {
        strncpy(domainOut, eid.c_str(), domainSize - 1);
        domainOut[domainSize - 1] = '\0';
    }
}

// ---- 查找设备 ----
bool haFindEntity(const char* name, char* entityIdOut, size_t entityIdSize,
                  char* domainOut, size_t domainSize) {
    char url[128];
    snprintf(url, sizeof(url), "https://%s:%u/api/states", haHost, haPort);

    String body = httpGet(url);
    if (body.length() == 0) {
        Serial.printf("[HA] Find \"%s\" FAIL (empty response)\n", name);
        return false;
    }

    // 搜索 "friendly_name":"<name>"
    char searchFor[128];
    snprintf(searchFor, sizeof(searchFor), "\"friendly_name\":\"%s\"", name);
    int foundAt = body.indexOf(searchFor);
    if (foundAt < 0) {
        Serial.printf("[HA] Find \"%s\" NOT FOUND\n", name);
        return false;
    }

    // 向前搜索 "entity_id":" 得到 entity_id
    int eidStart = body.lastIndexOf("\"entity_id\":\"", foundAt);
    if (eidStart < 0) return false;
    eidStart += 13; // skip past "\"entity_id\":\""
    int eidEnd = body.indexOf('"', eidStart);
    if (eidEnd < 0) return false;

    String eid = body.substring(eidStart, eidEnd);
    strncpy(entityIdOut, eid.c_str(), entityIdSize - 1);
    entityIdOut[entityIdSize - 1] = '\0';
    extractDomain(eid, domainOut, domainSize);

    Serial.printf("[HA] Find \"%s\" -> %s (domain=%s)\n", name, entityIdOut, domainOut);
    return true;
}

// ---- 获取实体状态 ----
bool haGetState(const char* entityId, bool* state,
                uint8_t* brightness, uint16_t* colorTemp, uint8_t* rgb) {
    char url[192];
    snprintf(url, sizeof(url), "https://%s:%u/api/states/%s", haHost, haPort, entityId);

    String body = httpGet(url);
    if (body.length() == 0) return false;

    // 提取 "state":"ON" 或 "state":"OFF"
    *state = false;
    int si = body.indexOf("\"state\":\"");
    if (si >= 0) {
        si += 9;
        if (body.substring(si, si + 2) == "ON") *state = true;
    }

    // 提取亮度
    if (brightness) {
        *brightness = 0;
        int bi = body.indexOf("\"brightness\":");
        if (bi >= 0) {
            bi += 13;
            int be = body.indexOf(',', bi);
            if (be < 0) be = body.indexOf('}', bi);
            if (be < 0) be = body.indexOf(']', bi);
            if (be > bi) *brightness = (uint8_t)body.substring(bi, be).toInt();
        }
    }

    // 提取色温
    if (colorTemp) {
        *colorTemp = 366;
        int ci = body.indexOf("\"color_temp\":");
        if (ci >= 0) {
            ci += 12;
            int ce = body.indexOf(',', ci);
            if (ce < 0) ce = body.indexOf('}', ci);
            if (ce > ci) *colorTemp = (uint16_t)body.substring(ci, ce).toInt();
        }
    }

    // 提取 RGB
    if (rgb) {
        rgb[0] = 255; rgb[1] = 255; rgb[2] = 255;
        int ri = body.indexOf("\"rgb_color\":[");
        if (ri >= 0) {
            ri += 12;
            int r = body.substring(ri).toInt();
            int gi = body.indexOf(',', ri);
            int g = (gi > 0) ? body.substring(gi + 1).toInt() : 255;
            int bi = body.indexOf(',', gi + 1);
            int b = (bi > 0) ? body.substring(bi + 1).toInt() : 255;
            rgb[0] = (uint8_t)r; rgb[1] = (uint8_t)g; rgb[2] = (uint8_t)b;
        }
    }

    return true;
}

// ---- 通用服务调用 ----
bool haCallService(const char* domain, const char* service,
                   const char* jsonPayload) {
    char url[192];
    snprintf(url, sizeof(url), "https://%s:%u/api/services/%s/%s",
             haHost, haPort, domain, service);
    bool ok = httpPost(url, jsonPayload);
    Serial.printf("[HA] %s/%s %s\n", domain, service, ok ? "OK" : "FAIL");
    return ok;
}

// ---- 便捷函数 ----
bool haTurnOn(const char* domain, const char* entityId) {
    char payload[128];
    snprintf(payload, sizeof(payload), "{\"entity_id\":\"%s\"}", entityId);
    return haCallService(domain, "turn_on", payload);
}

bool haTurnOff(const char* domain, const char* entityId) {
    char payload[128];
    snprintf(payload, sizeof(payload), "{\"entity_id\":\"%s\"}", entityId);
    return haCallService(domain, "turn_off", payload);
}

bool haLightSet(const char* entityId, bool on,
                uint8_t brightness, uint16_t colorTemp, const uint8_t* rgb) {
    if (!on) {
        // 关灯
        char payload[128];
        snprintf(payload, sizeof(payload), "{\"entity_id\":\"%s\"}", entityId);
        return haCallService("light", "turn_off", payload);
    }
    // 开灯 + 参数
    // HA REST API 接受: brightness (0-255), color_temp (mireds), rgb_color (array)
    char payload[256];
    snprintf(payload, sizeof(payload),
             "{\"entity_id\":\"%s\",\"brightness\":%u,\"color_temp\":%u,\"rgb_color\":[%u,%u,%u]}",
             entityId, brightness, colorTemp, rgb[0], rgb[1], rgb[2]);
    return haCallService("light", "turn_on", payload);
}

// ---- 自动发现（流式解析，避免大内存分配）----
int haDiscoverEntities(char names[][24], char entityIds[][64],
                       char domains[][16], int maxCount) {
    char url[128];
    snprintf(url, sizeof(url), "https://%s:%u/api/states", haHost, haPort);

    HTTPClient http;
    http.begin(wifiClient, url);
    http.addHeader("Authorization", authHeader);
    int code = http.GET();
    if (code != 200) {
        Serial.printf("[HA] Discover GET -> %d\n", code);
        http.end();
        return 0;
    }

    WiFiClient* stream = http.getStreamPtr();
    if (!stream) { http.end(); return 0; }

    // 可控的 domain 前缀
    const char* controllable[] = {
        "light.", "switch.", "fan.", "input_boolean.",
        "climate.",      // 空调 / 温控器
        "cover.",        // 窗帘 / 卷帘
        "lock.",         // 门锁
        "media_player."  // 音箱 / 电视
    };
    const int nDomains = 8;

    int count = 0;
    // 读取缓冲 + 状态机
    // eidState: 0=找 entity_id, 1=读 entity_id, 2=找 friendly_name, 3=读 friendly_name
    int eidState = 0;
    char entBuf[128], fnBuf[128];
    int entPos = 0, fnPos = 0;
    int eidPpos = 0, fnPpos = 0;
    const char eidPattern[] = "\"entity_id\":\"";
    const char fnPattern[] = "\"friendly_name\":\"";
    const int eidPatLen = sizeof(eidPattern) - 1;
    const int fnPatLen = sizeof(fnPattern) - 1;

    unsigned long timeout = millis() + 10000;  // 10秒超时
    while (millis() < timeout && count < maxCount) {
        // 等待数据可用
        while (!stream->available()) {
            if (!stream->connected()) { timeout = 0; break; }
            delay(1);
            if (millis() >= timeout) break;
        }
        if (!stream->available()) break;  // 超时或连接断开

        int ch = stream->read();
        if (ch < 0) continue;  // 非阻塞，重试

        char c = (char)ch;

        // ---- 状态机 ----
        if (eidState == 0) {
            // 匹配 "\"entity_id\":\""
            if (c == eidPattern[eidPpos]) {
                eidPpos++;
                if (eidPpos >= eidPatLen) {
                    eidState = 1;
                    entPos = 0;
                    eidPpos = 0;
                }
            } else {
                eidPpos = 0;
                if (c == eidPattern[0]) eidPpos = 1;
            }
        } else if (eidState == 1) {
            // 读取 entity_id 直到 "
            if (c == '"') {
                entBuf[entPos] = '\0';
                eidState = 2;  // 开始找 friendly_name
                fnPpos = 0;
                fnPos = 0;
            } else if (entPos < 120) {
                entBuf[entPos++] = c;
            }
        } else if (eidState == 2) {
            // 匹配 "\"friendly_name\":\""
            if (c == fnPattern[fnPpos]) {
                fnPpos++;
                if (fnPpos >= fnPatLen) {
                    eidState = 3;
                    fnPos = 0;
                    fnPpos = 0;
                }
            } else {
                fnPpos = 0;
                if (c == fnPattern[0]) fnPpos = 1;
            }
        } else if (eidState == 3) {
            // 读取 friendly_name 直到 "
            if (c == '"') {
                fnBuf[fnPos] = '\0';
                // ---- 检查 domain 并输出 ----
                int dot = -1;
                for (int i = 0; entBuf[i]; i++) {
                    if (entBuf[i] == '.') { dot = i; break; }
                }
                if (dot > 0) {
                    char dom[32];
                    int dlen = (dot < 31) ? dot : 31;
                    memcpy(dom, entBuf, dlen); dom[dlen] = '\0';
                    // 检查是否可控
                    bool isCtrl = false;
                    for (int d = 0; d < nDomains; d++) {
                        int plen = strlen(controllable[d]) - 1; // without dot
                        if (dlen == plen && memcmp(dom, controllable[d], plen) == 0) {
                            isCtrl = true; break;
                        }
                    }
                    if (isCtrl) {
                        strncpy(names[count], fnBuf[0] ? fnBuf : entBuf, 23);
                        names[count][23] = '\0';
                        strncpy(entityIds[count], entBuf, 63);
                        entityIds[count][63] = '\0';
                        strncpy(domains[count], dom, 15);
                        domains[count][15] = '\0';
                        Serial.printf("[HA] Discover #%d: %s (%s)\n",
                            count, names[count], entityIds[count]);
                        count++;
                    }
                }
                eidState = 0;  // 继续找下一个
            } else if (fnPos < 120) {
                fnBuf[fnPos++] = c;
            }
        }
    }

    http.end();
    Serial.printf("[HA] Discover: total %d controllable entities\n", count);
    return count;
}
