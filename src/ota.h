#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <ArduinoOTA.h>

/**
 * OTA 固件更新管理器
 * 
 * 集成 ArduinoOTA，支持无线固件更新。
 * 在设置页新增「固件升级」入口触发。
 */
class OTAManager {
public:
    void init();
    void loop();

    // 检查是否需要重启以应用 OTA 更新
    bool isPendingReboot() const { return pendingReboot; }

private:
    bool otaStarted = false;
    bool pendingReboot = false;

    // OTA 事件回调
    static void onStart();
    static void onEnd();
    static void onProgress(unsigned int progress, unsigned int total);
    static void onError(ota_error_t error);
};

extern OTAManager otaMgr;
