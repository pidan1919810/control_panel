#include "wificonfig.h"
#include "config.h"
#include <WiFiManager.h>  // tzapu/WiFiManager
#include <esp_task_wdt.h>

WiFiConfig wifiConfig;

// ============================================================
// 初始化
// ============================================================
void WiFiConfig::init() {
    Serial.println("[WiFiConfig] Initializing...");

    // 尝试从 NVS 加载已保存的凭据
    if (loadFromNVS()) {
        status = PROV_SKIPPED;
        Serial.println("[WiFiConfig] Found saved credentials, skipping portal");
    } else {
#if USE_WEB_PORTAL
        status = PROV_NEEDED;
        Serial.println("[WiFiConfig] No credentials found, will start portal");
#else
        // 传统模式：使用 config.h 硬编码凭据
        status = PROV_SKIPPED;
        Serial.println("[WiFiConfig] USE_WEB_PORTAL=0, using hardcoded config");
#endif
    }
}

// ============================================================
// 从 NVS 加载凭据
// ============================================================
bool WiFiConfig::loadFromNVS() {
    if (!persistenceHasCreds()) {
        return false;
    }
    persistenceLoadCreds(creds);
    // 验证完整性：MQTT Broker 和 HA Host 必须非空
    if (strlen(creds.mqttBroker) == 0 || strlen(creds.haHost) == 0) {
        Serial.println("[WiFiConfig] Saved credentials incomplete, clearing");
        persistenceClearCreds();
        return false;
    }
    return strlen(creds.wifiSSID) > 0;
}

// ============================================================
// 启动配网 Portal（阻塞模式）
// ============================================================
bool WiFiConfig::startPortal(int timeoutSeconds) {
    status = PROV_IN_PROGRESS;
    Serial.println("[WiFiConfig] Starting configuration portal...");

    WiFiManager wm;
    wm.setTimeout(timeoutSeconds);
    wm.setConfigPortalTimeout(timeoutSeconds);

    // 自定义标题
    wm.setTitle("Control Panel Setup");

    // 配置自定义参数
    setupCustomParams(wm);

    // 强制启动 AP 模式 Portal，确保用户看到配置表单
    // 注：不调用 autoConnect，否则 ESP32 会优先用内部存储的 WiFi 凭据
    // 直接连接成功，从不显示 Portal 页面，导致自定义参数永远为空

    // Portal 是阻塞操作，需禁用任务看门狗防止超时复位
    esp_task_wdt_delete(NULL);

    wm.setConfigPortalTimeout(timeoutSeconds);
    bool connected = wm.startConfigPortal(apName);

    // 恢复看门狗
    esp_task_wdt_add(NULL);

    if (connected) {
        // 保存前校验自定义参数是否填写完整
        if (!paramMQTTBroker || strlen(paramMQTTBroker->getValue()) == 0) {
            Serial.println("[WiFiConfig] MQTT Broker is empty, portal cancelled");
            status = PROV_FAILED;
            return false;
        }
        saveCustomParams();
        status = PROV_SUCCESS;
        Serial.println("[WiFiConfig] Portal success, credentials saved");
        return true;
    } else {
        status = PROV_FAILED;
        Serial.println("[WiFiConfig] Portal timeout or failed");
        return false;
    }
}

// ============================================================
// 自定义参数（MQTT + HA 配置）
// ============================================================
void WiFiConfig::setupCustomParams(WiFiManager& wm) {
    char defaultPort[8], defaultHAPort[8];
    snprintf(defaultPort, sizeof(defaultPort), "%d", creds.mqttPort ? creds.mqttPort : 1883);
    snprintf(defaultHAPort, sizeof(defaultHAPort), "%d", creds.haPort ? creds.haPort : 8123);

    paramMQTTBroker   = new WiFiManagerParameter("mqtt_broker", "MQTT Broker IP", creds.mqttBroker, 63);
    paramMQTTPort     = new WiFiManagerParameter("mqtt_port", "MQTT Port", defaultPort, 6);
    paramMQTTUser     = new WiFiManagerParameter("mqtt_user", "MQTT Username", creds.mqttUser, 31);
    paramMQTTPass     = new WiFiManagerParameter("mqtt_pass", "MQTT Password", creds.mqttPass, 95, "type=\"password\"");
    paramMQTTClientId = new WiFiManagerParameter("mqtt_cid", "MQTT Client ID", creds.mqttClientId, 31);
    paramHAHost       = new WiFiManagerParameter("ha_host", "HA Host (IP)", creds.haHost, 63);
    paramHAPort       = new WiFiManagerParameter("ha_port", "HA Port", defaultHAPort, 6);
    paramHAToken      = new WiFiManagerParameter("ha_token", "HA Long-Lived Token", creds.haToken, 127, "type=\"password\"");
    paramMQTTPrefix   = new WiFiManagerParameter("mqtt_prefix", "MQTT Topic Prefix", creds.mqttTopicPrefix, 31);

    wm.addParameter(paramMQTTBroker);
    wm.addParameter(paramMQTTPort);
    wm.addParameter(paramMQTTUser);
    wm.addParameter(paramMQTTPass);
    wm.addParameter(paramMQTTClientId);
    wm.addParameter(paramHAHost);
    wm.addParameter(paramHAPort);
    wm.addParameter(paramHAToken);
    wm.addParameter(paramMQTTPrefix);
}

void WiFiConfig::saveCustomParams() {
    if (paramMQTTBroker) strncpy(creds.mqttBroker, paramMQTTBroker->getValue(), sizeof(creds.mqttBroker) - 1);
    if (paramMQTTPort)   creds.mqttPort = atoi(paramMQTTPort->getValue());
    if (paramMQTTUser)   strncpy(creds.mqttUser, paramMQTTUser->getValue(), sizeof(creds.mqttUser) - 1);
    if (paramMQTTPass)   strncpy(creds.mqttPass, paramMQTTPass->getValue(), sizeof(creds.mqttPass) - 1);
    if (paramMQTTClientId) strncpy(creds.mqttClientId, paramMQTTClientId->getValue(), sizeof(creds.mqttClientId) - 1);
    if (paramHAHost)     strncpy(creds.haHost, paramHAHost->getValue(), sizeof(creds.haHost) - 1);
    if (paramHAPort)     creds.haPort = atoi(paramHAPort->getValue());
    if (paramHAToken)    strncpy(creds.haToken, paramHAToken->getValue(), sizeof(creds.haToken) - 1);
    if (paramMQTTPrefix) strncpy(creds.mqttTopicPrefix, paramMQTTPrefix->getValue(), sizeof(creds.mqttTopicPrefix) - 1);

    // 同时保存 WiFi 凭据（WiFiManager 已连接，自动获取）
    strncpy(creds.wifiSSID, WiFi.SSID().c_str(), sizeof(creds.wifiSSID) - 1);
    // WiFi 密码需要从 WiFiManager 内部获取，但我们可以留空，重连时会用
    // 实际上 WiFiManager 已经保存了 WiFi 凭据到其自己的 SPIFFS，但我们要集中到 NVS
    strncpy(creds.wifiPass, WiFi.psk().c_str(), sizeof(creds.wifiPass) - 1);

    persistenceSaveCreds(creds);
}

// ============================================================
// 恢复出厂设置
// ============================================================
void WiFiConfig::factoryReset() {
    status = PROV_FACTORY_RESET;
    Serial.println("[WiFiConfig] Factory reset initiated...");
    persistenceClearCreds();
    WiFi.disconnect(true);
    delay(500);
    ESP.restart();
}

// ============================================================
// 状态文本（供 UI 显示）
// ============================================================
const char* WiFiConfig::statusText() const {
    switch (status) {
        case PROV_NONE:         return "Init...";
        case PROV_SKIPPED:      return "Configured";
        case PROV_NEEDED:       return "Setup Required";
        case PROV_IN_PROGRESS:  return "WiFi Setup AP";
        case PROV_SUCCESS:      return "Configured!";
        case PROV_FAILED:       return "Setup Failed";
        case PROV_FACTORY_RESET:return "Factory Reset";
        default:                return "Unknown";
    }
}
