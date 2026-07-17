#include "network.h"
#include "config.h"
#include "ha_api.h"
#include "persistence.h"
#include <TFT_eSPI.h>
#include <esp_task_wdt.h>

NetworkManager net;

// ============================================================
// 初始化
// ============================================================
void NetworkManager::init() {
    // 使用运行时凭据（优先），未设置时 fallback 到 config.h 宏
#if USE_WEB_PORTAL
    const char* haHostVal   = (credsSet && strlen(creds.haHost))   ? creds.haHost   : HA_HOST;
    uint16_t   haPortVal    = (credsSet && creds.haPort > 0)       ? creds.haPort   : HA_PORT;
    const char* haTokenVal  = (credsSet && strlen(creds.haToken))  ? creds.haToken  : HA_TOKEN;
#else
    const char* haHostVal   = HA_HOST;
    uint16_t   haPortVal    = HA_PORT;
    const char* haTokenVal  = HA_TOKEN;
#endif
    haInit(haHostVal, haPortVal, haTokenVal);

    setupDevices();

    const char* mqttBroker  = (credsSet && strlen(creds.mqttBroker)) ? creds.mqttBroker : MQTT_BROKER;
    uint16_t   mqttPort     = (credsSet && creds.mqttPort)           ? creds.mqttPort   : MQTT_PORT;
    mqtt.setServer(mqttBroker, mqttPort);
    mqtt.setCallback(mqttCallback);

    connectWiFi();
    connectMqtt();
}

// ============================================================
// 设备列表管理
// ============================================================
struct InitDev { const char* name; DeviceType type; };

// 根据 domain 返回 DeviceType
static DeviceType domainToType(const char* domain) {
    return (strcmp(domain, "light") == 0) ? DEVICE_LIGHT : DEVICE_SWITCH;
}

void NetworkManager::setupDevices() {
#if HA_AUTO_DISCOVER
    Serial.println("[Devices] Using auto-discover (HA_AUTO_DISCOVER=1)");
#elif INITIAL_DEVICE_COUNT > 0
    InitDev initList[INITIAL_DEVICE_COUNT] = { INITIAL_DEVICES };
    for (int i = 0; i < INITIAL_DEVICE_COUNT; i++)
        addDevice(initList[i].name, initList[i].type);
    Serial.printf("[Devices] %d devices from config\n", devCount);
#endif
}

// WiFi 连接后解析/发现 HA 实体
void NetworkManager::resolveEntities() {
#if HA_AUTO_DISCOVER
    char names[MAX_DEVICES][24];
    char eids[MAX_DEVICES][64];
    char doms[MAX_DEVICES][16];
    int n = haDiscoverEntities(names, eids, doms, MAX_DEVICES);
    for (int i = 0; i < n; i++) {
        addDevice(names[i], domainToType(doms[i]));
        strncpy(devices[i].entityId, eids[i], sizeof(devices[i].entityId) - 1);
        devices[i].entityId[sizeof(devices[i].entityId) - 1] = '\0';
        strncpy(devices[i].domain, doms[i], sizeof(devices[i].domain) - 1);
        devices[i].domain[sizeof(devices[i].domain) - 1] = '\0';
    }
    Serial.printf("[Devices] Auto-discover: %d entities\n", devCount);
#else
    for (int i = 0; i < devCount; i++) {
        if (devices[i].entityId[0] != '\0') continue;
        char eid[64], dom[16];
        if (haFindEntity(devices[i].name, eid, sizeof(eid), dom, sizeof(dom))) {
            strncpy(devices[i].entityId, eid, sizeof(devices[i].entityId) - 1);
            devices[i].entityId[sizeof(devices[i].entityId) - 1] = '\0';
            strncpy(devices[i].domain, dom, sizeof(devices[i].domain) - 1);
            devices[i].domain[sizeof(devices[i].domain) - 1] = '\0';
        } else {
            Serial.printf("[Devices] WARNING: \"%s\" not found in HA!\n", devices[i].name);
        }
    }
#endif
    entitiesResolved = true;
}

void NetworkManager::addDevice(const char* name, DeviceType type) {
    if (devCount >= MAX_DEVICES) return;
    int i = devCount;
    strncpy(devices[i].name, name, 23); devices[i].name[23] = '\0';
    snprintf(devices[i].dispId, 7, "dev_%d", i);
    devices[i].entityId[0] = '\0';
    devices[i].domain[0] = '\0';
    devices[i].type = type;
    devices[i].state = false;
    devices[i].brightness = 255;
    devices[i].colorTemp = 366;
    devices[i].rgb[0] = 255; devices[i].rgb[1] = 255; devices[i].rgb[2] = 255;
    devCount++;
}

// ============================================================
// WiFi
// ============================================================
void NetworkManager::connectWiFi() {
    const char* ssid = (credsSet && strlen(creds.wifiSSID)) ? creds.wifiSSID : WIFI_SSID;
    const char* pass = (credsSet && strlen(creds.wifiPass)) ? creds.wifiPass : WIFI_PASSWORD;
    Serial.print("[WiFi] "); Serial.println(ssid);
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, pass);
    int a = 0;
    while (WiFi.status() != WL_CONNECTED && a < 40) {
        delay(500);
        esp_task_wdt_reset();
        Serial.print("."); a++;
    }
    if (WiFi.status() == WL_CONNECTED) { Serial.print(" OK "); Serial.println(WiFi.localIP()); }
    else Serial.println(" FAIL");
}
bool NetworkManager::isWiFiConnected() { return WiFi.status() == WL_CONNECTED; }

// ============================================================
// MQTT（仅用于传感器上报和面板设置）
// ============================================================
void NetworkManager::connectMqtt() {
    if (!isWiFiConnected()) return;
#if USE_WEB_PORTAL
    const char* broker  = (credsSet && strlen(creds.mqttBroker)) ? creds.mqttBroker : MQTT_BROKER;
    const char* user    = (credsSet && strlen(creds.mqttUser))   ? creds.mqttUser   : MQTT_USER;
    const char* pass    = (credsSet && strlen(creds.mqttPass))   ? creds.mqttPass   : MQTT_PASS;
    const char* cid     = (credsSet && strlen(creds.mqttClientId)) ? creds.mqttClientId : MQTT_CLIENT_ID;
#else
    const char* broker  = MQTT_BROKER;
    const char* user    = MQTT_USER;
    const char* pass    = MQTT_PASS;
    const char* cid     = MQTT_CLIENT_ID;
#endif
    const char* prefix  = (credsSet && strlen(creds.mqttTopicPrefix)) ? creds.mqttTopicPrefix : MQTT_TOPIC_PREFIX;
    Serial.print("[MQTT] "); Serial.println(broker);
    Serial.printf("  user=%s cid=%s prefix=%s pass_len=%d\n", user, cid, prefix, strlen(pass));
    if (strlen(pass) > 0) {
        int pl = strlen(pass);
        Serial.printf("  pass[0..1]=%02X%02X pass[%d..%d]=%02X%02X\n",
            (uint8_t)pass[0], (uint8_t)pass[1],
            pl-2, pl-1,
            (uint8_t)pass[pl-2], (uint8_t)pass[pl-1]);
    }
    if (mqtt.connect(cid, user, pass)) {
        Serial.println(" Connected");
        mqtt.setBufferSize(MQTT_BUFFER_SIZE);
        // 订阅面板设置主题
        char bSub[64];
        snprintf(bSub, sizeof(bSub), "%s/bgcolor/set", prefix);
        mqtt.subscribe(bSub);
        snprintf(bSub, sizeof(bSub), "%s/brightness/set", prefix);
        mqtt.subscribe(bSub);
        snprintf(bSub, sizeof(bSub), "%s/accent/set", prefix);
        mqtt.subscribe(bSub);
        Serial.println("  subs: bgcolor, brightness, accent");
        // 发布传感器初始状态
        publishSensor(0, 0);
    } else Serial.printf(" FAIL rc=%d\n", mqtt.state());
}

bool NetworkManager::isMqttConnected() { return mqtt.connected(); }
void NetworkManager::setBgColorCallback(BgColorCallback cb) { bgColorCb = cb; }
void NetworkManager::setBrightnessCallback(BrightnessCallback cb) { brightnessCb = cb; }
void NetworkManager::setAccentColorCallback(AccentColorCallback cb) { accentCb = cb; }
void NetworkManager::publishRaw(const char* t, const char* p, bool r) { if (mqtt.connected()) mqtt.publish(t, p, r); }

void NetworkManager::loop() {
    if (!isWiFiConnected()) {
        if (millis() - lastReconnectAttempt > WIFI_RECONNECT_MS) {
            lastReconnectAttempt = millis(); connectWiFi();
        }
        return;
    }
    // WiFi 已连接但还未解析 entity_id -> 立即解析
    if (!entitiesResolved) {
        resolveEntities();
    }
    if (!mqtt.connected()) {
        if (millis() - lastReconnectAttempt > MQTT_RECONNECT_MS) {
            lastReconnectAttempt = millis(); connectMqtt();
        }
        return;
    }
    mqtt.loop();
}

// ---- MQTT 回调（仅处理面板设置）----
static uint16_t colorByName(const char* name);
static const char* colorName(uint16_t v);

void NetworkManager::mqttCallback(char* topic, byte* payload, unsigned int length) {
    char buf[128];
    unsigned int len = (length < 127) ? length : 127;
    memcpy(buf, payload, len); buf[len] = '\0';

    char bTopic[64];
    const char* prefix = net.getTopicPrefix();
    // 背景色
    snprintf(bTopic, sizeof(bTopic), "%s/bgcolor/set", prefix);
    if (strcmp(topic, bTopic) == 0) {
        uint16_t c = colorByName(buf);
        if (net.bgColorCb) net.bgColorCb(c);
        snprintf(bTopic, sizeof(bTopic), "%s/bgcolor", MQTT_TOPIC_PREFIX);
        net.mqtt.publish(bTopic, colorName(c), true);
        Serial.printf("[MQTT] Bg: %s\n", colorName(c));
        return;
    }
    // 强调色
    snprintf(bTopic, sizeof(bTopic), "%s/accent/set", prefix);
    if (strcmp(topic, bTopic) == 0) {
        uint16_t c = colorByName(buf);
        if (net.accentCb) net.accentCb(c);
        snprintf(bTopic, sizeof(bTopic), "%s/accent", MQTT_TOPIC_PREFIX);
        net.mqtt.publish(bTopic, colorName(c), true);
        Serial.printf("[MQTT] Accent: %s\n", colorName(c));
        return;
    }
    // 亮度
    snprintf(bTopic, sizeof(bTopic), "%s/brightness/set", prefix);
    if (strcmp(topic, bTopic) == 0) {
        uint8_t b = atoi(buf); if (b > 100) b = 100;
        if (net.brightnessCb) net.brightnessCb(b);
        char rp[8]; snprintf(rp, sizeof(rp), "%d", b);
        snprintf(bTopic, sizeof(bTopic), "%s/brightness", MQTT_TOPIC_PREFIX);
        net.mqtt.publish(bTopic, rp, true);
        Serial.printf("[MQTT] Bright: %d\n", b);
        return;
    }
}

void NetworkManager::publishSensor(float temp, float humid) {
    if (!mqtt.connected()) return;
    const char* prefix = getTopicPrefix();
    char t[64], p[16];
    snprintf(t, sizeof(t), "%s/temperature", MQTT_TOPIC_PREFIX);
    snprintf(p, sizeof(p), "%.1f", temp); mqtt.publish(t, p, true);
    snprintf(t, sizeof(t), "%s/humidity", MQTT_TOPIC_PREFIX);
    snprintf(p, sizeof(p), "%.0f", humid); mqtt.publish(t, p, true);
}

// ---- 颜色辅助 ----
static const uint16_t COLOR_VALS[] = {TFT_BLACK,0x001F,0xF800,0x07E0,0xFFE0,0xF81F,0x07FF,0xFFFF};
static const char* COLOR_NAMES[] = {"Black","Navy","Red","Green","Yellow","Magenta","Cyan","White"};
static uint16_t colorByName(const char* name) {
    for (int i = 0; i < 8; i++) if (strcmp(name, COLOR_NAMES[i]) == 0) return COLOR_VALS[i];
    long lc = strtol(name, NULL, 16);
    if (lc < 0) lc = 0;
    if (lc > 0xFFFF) lc = 0xFFFF;
    return (uint16_t)lc;
}
static const char* colorName(uint16_t v) {
    for (int i = 0; i < 8; i++) if (COLOR_VALS[i] == v) return COLOR_NAMES[i];
    return "Black";
}

// ============================================================
// 设备控制（通过 HA REST API）
// ============================================================
const char* NetworkManager::deviceName(int idx) {
    if (idx < 0 || idx >= devCount) return "";
    return devices[idx].name;
}
bool NetworkManager::deviceState(int idx) {
    if (idx < 0 || idx >= devCount) return false;
    return devices[idx].state;
}
DeviceType NetworkManager::deviceType(int idx) {
    if (idx < 0 || idx >= devCount) return DEVICE_SWITCH;
    return devices[idx].type;
}
uint8_t NetworkManager::deviceBrightness(int idx) {
    if (idx < 0 || idx >= devCount) return 255;
    return devices[idx].brightness;
}
uint16_t NetworkManager::deviceColorTemp(int idx) {
    if (idx < 0 || idx >= devCount) return 366;
    return devices[idx].colorTemp;
}
const uint8_t* NetworkManager::deviceRGB(int idx) {
    static uint8_t fallback[3] = {255,255,255};
    if (idx < 0 || idx >= devCount) return fallback;
    return devices[idx].rgb;
}
const char* NetworkManager::deviceEntityId(int idx) {
    if (idx < 0 || idx >= devCount) return "";
    return devices[idx].entityId;
}
const char* NetworkManager::deviceDomain(int idx) {
    if (idx < 0 || idx >= devCount) return "";
    return devices[idx].domain;
}

void NetworkManager::toggleDevice(int idx) {
    if (idx < 0 || idx >= devCount) return;
    if (devices[idx].entityId[0] == '\0') {
        Serial.printf("[HA] Toggle %s FAIL: no entity_id\n", devices[idx].name);
        return;
    }
    bool oldState = devices[idx].state;
    bool ns = !oldState;
    devices[idx].state = ns;  // 乐观更新

    const char* dom = devices[idx].domain;
    if (dom[0] == '\0') dom = (devices[idx].type == DEVICE_LIGHT) ? "light" : "switch";

    bool ok = false;
    if (devices[idx].type == DEVICE_LIGHT) {
        ok = haLightSet(devices[idx].entityId, ns,
                        devices[idx].brightness,
                        devices[idx].colorTemp,
                        devices[idx].rgb);
    } else {
        if (ns) ok = haTurnOn(dom, devices[idx].entityId);
        else ok = haTurnOff(dom, devices[idx].entityId);
    }

    if (ok) {
        Serial.printf("[HA] Toggle %s -> %s\n", devices[idx].name, ns ? "ON" : "OFF");
        persistenceSaveDeviceState(idx, ns, (uint8_t)devices[idx].type,
            devices[idx].brightness, devices[idx].colorTemp,
            devices[idx].rgb[0], devices[idx].rgb[1], devices[idx].rgb[2]);
    } else {
        devices[idx].state = oldState;  // 回滚
        Serial.printf("[HA] Toggle %s FAILED, rolled back\n", devices[idx].name);
    }
}

void NetworkManager::setLightBrightness(int idx, uint8_t val) {
    if (idx < 0 || idx >= devCount || devices[idx].entityId[0] == '\0') return;
    if (val > 255) val = 255;
    devices[idx].brightness = val;
    devices[idx].state = (val > 0);
    haLightSet(devices[idx].entityId, devices[idx].state, val,
               devices[idx].colorTemp, devices[idx].rgb);
    persistenceSaveDeviceState(idx, devices[idx].state, (uint8_t)DEVICE_LIGHT,
        val, devices[idx].colorTemp,
        devices[idx].rgb[0], devices[idx].rgb[1], devices[idx].rgb[2]);
}

void NetworkManager::setLightColorTemp(int idx, uint16_t val) {
    if (idx < 0 || idx >= devCount || devices[idx].entityId[0] == '\0') return;
    if (val < 153) val = 153;
    if (val > 500) val = 500;
    devices[idx].colorTemp = val;
    devices[idx].state = true;
    haLightSet(devices[idx].entityId, true,
               devices[idx].brightness, val, devices[idx].rgb);
    persistenceSaveDeviceState(idx, devices[idx].state, (uint8_t)DEVICE_LIGHT,
        devices[idx].brightness, val,
        devices[idx].rgb[0], devices[idx].rgb[1], devices[idx].rgb[2]);
}

void NetworkManager::setLightRGB(int idx, uint8_t r, uint8_t g, uint8_t b) {
    if (idx < 0 || idx >= devCount || devices[idx].entityId[0] == '\0') return;
    devices[idx].rgb[0] = r; devices[idx].rgb[1] = g; devices[idx].rgb[2] = b;
    devices[idx].state = true;
    haLightSet(devices[idx].entityId, true,
               devices[idx].brightness, devices[idx].colorTemp,
               devices[idx].rgb);
    persistenceSaveDeviceState(idx, devices[idx].state, (uint8_t)DEVICE_LIGHT,
        devices[idx].brightness, devices[idx].colorTemp, r, g, b);
}

// ============================================================
// 状态轮询（每 2 秒拉取 HA 实体状态更新 UI）
// ============================================================
void NetworkManager::pollDeviceStates() {
    unsigned long now = millis();
    if (now - lastStatePoll < SENSOR_READ_INTERVAL) return;
    lastStatePoll = now;

    bool anyOk = false;
    for (int i = 0; i < devCount; i++) {
        if (devices[i].entityId[0] == '\0') continue;

        bool newState;
        uint8_t newBri = devices[i].brightness;
        uint16_t newCt = devices[i].colorTemp;
        uint8_t newRgb[3] = {devices[i].rgb[0], devices[i].rgb[1], devices[i].rgb[2]};

        if (haGetState(devices[i].entityId, &newState,
                       (devices[i].type == DEVICE_LIGHT) ? &newBri : nullptr,
                       (devices[i].type == DEVICE_LIGHT) ? &newCt : nullptr,
                       (devices[i].type == DEVICE_LIGHT) ? newRgb : nullptr)) {
            anyOk = true;
            devices[i].state = newState;
            if (devices[i].type == DEVICE_LIGHT) {
                devices[i].brightness = newBri;
                devices[i].colorTemp = newCt;
                devices[i].rgb[0] = newRgb[0];
                devices[i].rgb[1] = newRgb[1];
                devices[i].rgb[2] = newRgb[2];
            }
        }
    }
    haPollOk = anyOk;
}
