#pragma once

#include <Arduino.h>
#include <WiFiManager.h>
#include "persistence.h"

// 配网状态
enum ProvisionStatus {
    PROV_NONE,          // 未初始化
    PROV_SKIPPED,       // 已有凭据，跳过配网
    PROV_NEEDED,        // 无凭据，需要配网
    PROV_IN_PROGRESS,   // 配网进行中（AP模式）
    PROV_SUCCESS,       // 配网完成
    PROV_FAILED,        // 配网失败/超时
    PROV_FACTORY_RESET  // 正在恢复出厂设置
};

/**
 * WiFiConfig 配网管理器
 * 
 * 职责：
 * 1. 检查 NVS 中是否有已保存的网络凭据
 * 2. 若无凭据，启动 WiFiManager AP + Captive Portal
 * 3. 用户填写 WiFi/MQTT/HA 信息后保存到 NVS
 * 4. 支持长按编码器按钮进入恢复出厂模式
 */
class WiFiConfig {
public:
    void init();
    ProvisionStatus getStatus() const { return status; }
    const char* getAPName() const { return apName; }
    const NetworkCreds& getCreds() const { return creds; }

    // 从 NVS 加载凭据，检查是否已配置
    bool loadFromNVS();

    // 启动配网 Portal（阻塞模式，直到配置完成或超时）
    // 返回 true 表示配置成功
    bool startPortal(int timeoutSeconds = 180);

    // 清除 NVS 凭据并重启（恢复出厂）
    void factoryReset();

    // 在屏幕上显示配网状态（由外部渲染函数调用）
    const char* statusText() const;

private:
    ProvisionStatus status = PROV_NONE;
    char apName[32] = "ControlPanel-Setup";
    NetworkCreds creds;

    // WiFiManager 自定义参数
    WiFiManagerParameter* paramMQTTBroker = nullptr;
    WiFiManagerParameter* paramMQTTPort = nullptr;
    WiFiManagerParameter* paramMQTTUser = nullptr;
    WiFiManagerParameter* paramMQTTPass = nullptr;
    WiFiManagerParameter* paramMQTTClientId = nullptr;
    WiFiManagerParameter* paramHAHost = nullptr;
    WiFiManagerParameter* paramHAPort = nullptr;
    WiFiManagerParameter* paramHAToken = nullptr;
    WiFiManagerParameter* paramMQTTPrefix = nullptr;

    void setupCustomParams(WiFiManager& wm);
    void saveCustomParams();
};

extern WiFiConfig wifiConfig;
