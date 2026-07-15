#include "network.h"
#include "config.h"
#include <TFT_eSPI.h>

NetworkManager net;

void NetworkManager::init() {
    setupDevices();
    mqtt.setServer(MQTT_BROKER, MQTT_PORT);
    mqtt.setCallback(mqttCallback);
    connectWiFi();
    connectMqtt();
}

void NetworkManager::setupDevices() {
    addDevice("Living Light",  "home/living_room/light/state", "home/living_room/light/set");
    addDevice("Fan",           "home/living_room/fan/state",   "home/living_room/fan/set");
    addDevice("Bedroom Light", "home/bedroom/light/state",     "home/bedroom/light/set");
    addDevice("Desk Lamp",     "home/desk/lamp/state",          "home/desk/lamp/set");
}

void NetworkManager::addDevice(const char* name, const char* st, const char* ct) {
    if (devCount >= MAX_DEVICES) return;
    int i = devCount;
    strncpy(devices[i].name, name, 23); devices[i].name[23] = '\0';
    snprintf(devices[i].dispId, 7, "dev_%d", i);
    strncpy(devices[i].stateTopic, st, 63); devices[i].stateTopic[63] = '\0';
    strncpy(devices[i].cmdTopic, ct, 63); devices[i].cmdTopic[63] = '\0';
    devices[i].state = false;
    devCount++;
    if (mqtt.connected()) {
        mqtt.subscribe(devices[i].stateTopic);
        mqtt.subscribe(devices[i].cmdTopic);
        // 重新发布开关发现
        char t[128], p[512];
        snprintf(t, sizeof(t), "homeassistant/switch/ctrl_panel/%s/config", devices[i].dispId);
        snprintf(p, sizeof(p), "{\"name\":\"%s\",\"stat_t\":\"%s\",\"cmd_t\":\"%s\",\"uniq_id\":\"cp_%s\",\"dev\":{\"ids\":[\"ctrl_panel\"],\"name\":\"Control Panel\",\"mdl\":\"ESP32\",\"mf\":\"DIY\"}}",
            devices[i].name, devices[i].stateTopic, devices[i].cmdTopic, devices[i].dispId);
        mqtt.publish(t, p, true);
        mqtt.publish(devices[i].stateTopic, "OFF", true);
        Serial.printf("[Dev] Added: %s\n", name);
    }
}

void NetworkManager::clearDevices() {
    for (int i = 0; i < devCount; i++) {
        char t[128];
        snprintf(t, sizeof(t), "homeassistant/switch/ctrl_panel/%s/config", devices[i].dispId);
        mqtt.publish(t, "", true);
    }
    devCount = 0;
    Serial.println("[Dev] Cleared all");
}

void NetworkManager::connectWiFi() {
    Serial.print("[WiFi] "); Serial.println(WIFI_SSID);
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    int a = 0;
    while (WiFi.status() != WL_CONNECTED && a < 40) { delay(500); Serial.print("."); a++; }
    if (WiFi.status() == WL_CONNECTED) { Serial.print(" OK "); Serial.println(WiFi.localIP()); }
    else Serial.println(" FAIL");
}
bool NetworkManager::isWiFiConnected() { return WiFi.status() == WL_CONNECTED; }

void NetworkManager::connectMqtt() {
    if (!isWiFiConnected()) return;
    Serial.print("[MQTT] "); Serial.println(MQTT_BROKER);
    if (mqtt.connect(MQTT_CLIENT_ID, MQTT_USER, MQTT_PASS)) {
        Serial.println(" Connected");
        mqtt.setBufferSize(512);  // 在 connect 之后调用才生效
        for (int i = 0; i < devCount; i++) {
            mqtt.subscribe(devices[i].cmdTopic);
            mqtt.subscribe(devices[i].stateTopic);
        }
        char bSub[64];
        snprintf(bSub, sizeof(bSub), "%s/bgcolor/set", MQTT_TOPIC_PREFIX);
        mqtt.subscribe(bSub);
        snprintf(bSub, sizeof(bSub), "%s/brightness/set", MQTT_TOPIC_PREFIX);
        mqtt.subscribe(bSub);
        snprintf(bSub, sizeof(bSub), "%s/accent/set", MQTT_TOPIC_PREFIX);
        mqtt.subscribe(bSub);
        mqtt.subscribe("homeassistant/ctrl_panel/devices/set");
        Serial.println("  subs: bgcolor, brightness, accent, devices");
        publishDiscovery();
    } else Serial.printf(" FAIL rc=%d\n", mqtt.state());
}

bool NetworkManager::isMqttConnected() { return mqtt.connected(); }
void NetworkManager::setBgColorCallback(BgColorCallback cb) { bgColorCb = cb; }
void NetworkManager::setBrightnessCallback(BrightnessCallback cb) { brightnessCb = cb; }
void NetworkManager::setAccentColorCallback(AccentColorCallback cb) { accentCb = cb; }
void NetworkManager::publishRaw(const char* t, const char* p, bool r) { if (mqtt.connected()) mqtt.publish(t, p, r); }

void NetworkManager::loop() {
    if (!isWiFiConnected()) { if (millis() - lastReconnectAttempt > 10000) { lastReconnectAttempt = millis(); connectWiFi(); } return; }
    if (!mqtt.connected()) { if (millis() - lastReconnectAttempt > 5000) { lastReconnectAttempt = millis(); connectMqtt(); } return; }
    mqtt.loop();
}

// ---- HA 发现 ----
static const uint16_t COLOR_VALS[] = {TFT_BLACK,0x001F,0xF800,0x07E0,0xFFE0,0xF81F,0x07FF,0xFFFF};
static const char* COLOR_NAMES[] = {"Black","Navy","Red","Green","Yellow","Magenta","Cyan","White"};

void NetworkManager::publishDiscovery() {
    char t[128], p[640];
    auto pub = [&](const char* topic) {
        if (!mqtt.publish(t, p, true)) Serial.printf(" FAIL: %s\n", t);
        else Serial.printf(" Disc: %s\n", t);
    };

    // 温度
    snprintf(t, sizeof(t), "homeassistant/sensor/ctrl_panel/temperature/config");
    snprintf(p, sizeof(p), "{\"name\":\"Temperature\",\"stat_t\":\"%s/temperature\",\"unit_of_meas\":\"°C\",\"uniq_id\":\"cp_temp\",\"dev_cls\":\"temperature\",\"dev\":{\"ids\":[\"ctrl_panel\"],\"name\":\"Control Panel\",\"mdl\":\"ESP32\",\"mf\":\"DIY\"}}", MQTT_TOPIC_PREFIX);
    pub(t);

    // 湿度
    snprintf(t, sizeof(t), "homeassistant/sensor/ctrl_panel/humidity/config");
    snprintf(p, sizeof(p), "{\"name\":\"Humidity\",\"stat_t\":\"%s/humidity\",\"unit_of_meas\":\"%%\",\"uniq_id\":\"cp_hum\",\"dev_cls\":\"humidity\",\"dev\":{\"ids\":[\"ctrl_panel\"],\"name\":\"Control Panel\",\"mdl\":\"ESP32\",\"mf\":\"DIY\"}}", MQTT_TOPIC_PREFIX);
    pub(t);

    // 亮度
    snprintf(t, sizeof(t), "homeassistant/number/ctrl_panel/brightness/config");
    snprintf(p, sizeof(p), "{\"name\":\"Brightness\",\"stat_t\":\"%s/brightness\",\"cmd_t\":\"%s/brightness/set\",\"min\":0,\"max\":100,\"step\":5,\"mode\":\"slider\",\"uniq_id\":\"cp_brightness\",\"dev\":{\"ids\":[\"ctrl_panel\"],\"name\":\"Control Panel\",\"mdl\":\"ESP32\",\"mf\":\"DIY\"}}", MQTT_TOPIC_PREFIX, MQTT_TOPIC_PREFIX);
    pub(t);

    // 背景色
    snprintf(t, sizeof(t), "homeassistant/select/ctrl_panel/bgcolor/config");
    snprintf(p, sizeof(p), "{\"name\":\"Bg Color\",\"stat_t\":\"%s/bgcolor\",\"cmd_t\":\"%s/bgcolor/set\",\"options\":[\"Black\",\"Navy\",\"Red\",\"Green\",\"Yellow\",\"Magenta\",\"Cyan\",\"White\"],\"uniq_id\":\"cp_bgcolor\",\"dev\":{\"ids\":[\"ctrl_panel\"],\"name\":\"Control Panel\",\"mdl\":\"ESP32\",\"mf\":\"DIY\"}}", MQTT_TOPIC_PREFIX, MQTT_TOPIC_PREFIX);
    pub(t);

    // 强调色
    snprintf(t, sizeof(t), "homeassistant/select/ctrl_panel/accent/config");
    snprintf(p, sizeof(p), "{\"name\":\"Accent Color\",\"stat_t\":\"%s/accent\",\"cmd_t\":\"%s/accent/set\",\"options\":[\"Black\",\"Navy\",\"Red\",\"Green\",\"Yellow\",\"Magenta\",\"Cyan\",\"White\"],\"uniq_id\":\"cp_accent\",\"dev\":{\"ids\":[\"ctrl_panel\"],\"name\":\"Control Panel\",\"mdl\":\"ESP32\",\"mf\":\"DIY\"}}", MQTT_TOPIC_PREFIX, MQTT_TOPIC_PREFIX);
    pub(t);

    // 开关设备
    for (int i = 0; i < devCount; i++) {
        snprintf(t, sizeof(t), "homeassistant/switch/ctrl_panel/%s/config", devices[i].dispId);
        snprintf(p, sizeof(p), "{\"name\":\"%s\",\"stat_t\":\"%s\",\"cmd_t\":\"%s\",\"uniq_id\":\"cp_%s\",\"dev\":{\"ids\":[\"ctrl_panel\"],\"name\":\"Control Panel\",\"mdl\":\"ESP32\",\"mf\":\"DIY\"}}",
            devices[i].name, devices[i].stateTopic, devices[i].cmdTopic, devices[i].dispId);
        pub(t);
    }
    // 初始状态
    for (int i = 0; i < devCount; i++)
        mqtt.publish(devices[i].stateTopic, devices[i].state ? "ON" : "OFF", true);
}

// 颜色名→值
static uint16_t colorByName(const char* name) {
    for (int i = 0; i < 8; i++) if (strcmp(name, COLOR_NAMES[i]) == 0) return COLOR_VALS[i];
    return strtol(name, NULL, 16);
}
static const char* colorName(uint16_t v) {
    for (int i = 0; i < 8; i++) if (COLOR_VALS[i] == v) return COLOR_NAMES[i];
    return "Black";
}

// ---- MQTT 回调 ----
void NetworkManager::mqttCallback(char* topic, byte* payload, unsigned int length) {
    char buf[128];
    unsigned int len = (length < 127) ? length : 127;
    memcpy(buf, payload, len); buf[len] = '\0';

    char bTopic[64];
    // 背景色
    snprintf(bTopic, sizeof(bTopic), "%s/bgcolor/set", MQTT_TOPIC_PREFIX);
    if (strcmp(topic, bTopic) == 0) {
        uint16_t c = colorByName(buf);
        if (net.bgColorCb) net.bgColorCb(c);
        snprintf(bTopic, sizeof(bTopic), "%s/bgcolor", MQTT_TOPIC_PREFIX);
        net.mqtt.publish(bTopic, colorName(c), true);
        Serial.printf("[MQTT] Bg: %s\n", colorName(c));
        return;
    }
    // 强调色
    snprintf(bTopic, sizeof(bTopic), "%s/accent/set", MQTT_TOPIC_PREFIX);
    if (strcmp(topic, bTopic) == 0) {
        uint16_t c = colorByName(buf);
        if (net.accentCb) net.accentCb(c);
        snprintf(bTopic, sizeof(bTopic), "%s/accent", MQTT_TOPIC_PREFIX);
        net.mqtt.publish(bTopic, colorName(c), true);
        Serial.printf("[MQTT] Accent: %s\n", colorName(c));
        return;
    }
    // 亮度
    snprintf(bTopic, sizeof(bTopic), "%s/brightness/set", MQTT_TOPIC_PREFIX);
    if (strcmp(topic, bTopic) == 0) {
        uint8_t b = atoi(buf); if (b > 100) b = 100;
        if (net.brightnessCb) net.brightnessCb(b);
        char rp[8]; snprintf(rp, sizeof(rp), "%d", b);
        snprintf(bTopic, sizeof(bTopic), "%s/brightness", MQTT_TOPIC_PREFIX);
        net.mqtt.publish(bTopic, rp, true);
        Serial.printf("[MQTT] Bright: %d\n", b);
        return;
    }
    // 设备配置
    if (strcmp(topic, "homeassistant/ctrl_panel/devices/set") == 0) {
        if (strcmp(buf, "CLEAR") == 0) { net.clearDevices(); return; }
        // 格式: name|stateTopic|cmdTopic
        char* p1 = strchr(buf, '|');
        if (!p1) return;
        *p1 = '\0'; p1++;
        char* p2 = strchr(p1, '|');
        if (!p2) return;
        *p2 = '\0'; p2++;
        net.addDevice(buf, p1, p2);
        return;
    }

    // 设备状态
    for (unsigned int i = 0; i < len; i++) buf[i] = toupper(buf[i]);
    net.updateStateFromTopic(topic, buf);
}

void NetworkManager::updateStateFromTopic(const char* topic, const char* payload) {
    bool newState = (strcmp(payload, "ON") == 0);
    for (int i = 0; i < devCount; i++) {
        if (strcmp(topic, devices[i].cmdTopic) == 0) {
            devices[i].state = newState;
            mqtt.publish(devices[i].stateTopic, newState ? "ON" : "OFF", true);
            Serial.printf("[MQTT] %s <- HA: %s\n", devices[i].name, newState ? "ON" : "OFF");
            return;
        }
        if (strcmp(topic, devices[i].stateTopic) == 0) {
            devices[i].state = newState;
            return;
        }
    }
}

void NetworkManager::publishSensor(float temp, float humid) {
    if (!mqtt.connected()) return;
    char t[64], p[16];
    snprintf(t, sizeof(t), "%s/temperature", MQTT_TOPIC_PREFIX);
    snprintf(p, sizeof(p), "%.1f", temp); mqtt.publish(t, p, true);
    snprintf(t, sizeof(t), "%s/humidity", MQTT_TOPIC_PREFIX);
    snprintf(p, sizeof(p), "%.0f", humid); mqtt.publish(t, p, true);
}

const char* NetworkManager::deviceName(int idx) {
    if (idx < 0 || idx >= devCount) return "";
    return devices[idx].name;
}
bool NetworkManager::deviceState(int idx) {
    if (idx < 0 || idx >= devCount) return false;
    return devices[idx].state;
}
void NetworkManager::toggleDevice(int idx) {
    if (idx < 0 || idx >= devCount) return;
    if (!mqtt.connected()) { Serial.printf("[MQTT] Toggle FAIL: MQTT down\n"); return; }
    bool ns = !devices[idx].state;
    devices[idx].state = ns;
    mqtt.publish(devices[idx].cmdTopic, ns ? "ON" : "OFF");
    mqtt.publish(devices[idx].stateTopic, ns ? "ON" : "OFF", true);
    Serial.printf("[MQTT] Toggle %s -> %s\n", devices[idx].name, ns ? "ON" : "OFF");
}
