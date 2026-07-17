#pragma once

#include <Arduino.h>
#include "task_scheduler.h"

// 前向声明
class Display;
class Sensor;
class Encoder;
class NetworkManager;
class WiFiConfig;
class OTAManager;
class WeatherManager;
class AlarmManager;

// 模块标识
enum class ModuleId : uint8_t {
    MOD_SERIAL,
    MOD_WATCHDOG,
    MOD_PERSISTENCE,
    MOD_DISPLAY,
    MOD_WIFI_CONFIG,
    MOD_SENSOR,
    MOD_ENCODER,
    MOD_LVGL,
    MOD_NETWORK,
    MOD_OTA,
    MOD_NTP,
    MOD_WEATHER,
    MOD_ALARM,

    COUNT  // 始终在最后
};

// 模块初始化状态
enum class ModuleStatus : uint8_t {
    UNINITIALIZED = 0,
    INITIALIZING,
    READY,
    FAILED,
    SKIPPED
};

// 初始化阶段
enum class InitPhase : uint8_t {
    PHASE_0_SERIAL_WATCHDOG = 0,
    PHASE_1_PERSIST_DISPLAY,
    PHASE_2_PROVISIONING,
    PHASE_3_BOOT,
    PHASE_4_LVGL,
    PHASE_5_NETWORK,
    PHASE_6_APPLICATIONS,

    COUNT
};

// ============================================================
// AppContext — 依赖注入容器
// 追踪所有模块的初始化状态，管理初始化序列。
// 全局 extern 引用最终将迁移为 context.getXxx() 方式访问。
// ============================================================
class AppContext {
public:
    AppContext();

    // === 初始化序列 ===
    /// 执行完整的初始化流程（由 App::setup() 调用）
    void runInitSequence();

    /// 检查是否所有必要的模块都已就绪
    bool allRequiredReady() const;

    /// 重启（标记状态后委托给 ESP.restart）
    void restart();

    // === 状态查询 ===
    ModuleStatus getStatus(ModuleId id) const { return status[static_cast<int>(id)]; }
    const char*   getStatusStr(ModuleId id) const;
    bool          isReady(ModuleId id) const { return getStatus(id) == ModuleStatus::READY; }
    bool          isPhaseDone(InitPhase phase) const;

    // === 模块访问器（Phase 3+ 逐渐替代 extern 全局） ===
    Display&         getDisplay()         { return *pDisplay; }
    Sensor&          getSensor()          { return *pSensor; }
    Encoder&         getEncoder()         { return *pEncoder; }
    NetworkManager&  getNetwork()         { return *pNet; }
    WiFiConfig&      getWiFiConfig()      { return *pWiFiConfig; }
    OTAManager&      getOTA()             { return *pOTA; }
    WeatherManager&  getWeather()         { return *pWeather; }
    AlarmManager&    getAlarm()           { return *pAlarm; }
    TaskScheduler&   getScheduler()       { return scheduler; }

private:
    // 模块指针（在 runInitSequence 中按序赋值）
    Display*        pDisplay       = nullptr;
    Sensor*         pSensor        = nullptr;
    Encoder*        pEncoder       = nullptr;
    NetworkManager* pNet           = nullptr;
    WiFiConfig*     pWiFiConfig    = nullptr;
    OTAManager*     pOTA           = nullptr;
    WeatherManager* pWeather       = nullptr;
    AlarmManager*   pAlarm         = nullptr;
    TaskScheduler   scheduler;

    // 初始化状态
    ModuleStatus status[static_cast<int>(ModuleId::COUNT)] = {};
    InitPhase    currentPhase = InitPhase::PHASE_0_SERIAL_WATCHDOG;

    // 内部初始化步骤
    void mark(ModuleId id, ModuleStatus s);
    void markReady(ModuleId id) { mark(id, ModuleStatus::READY); }
    void markFailed(ModuleId id) { mark(id, ModuleStatus::FAILED); }

    void phase0SerialWatchdog();
    void phase1PersistDisplay();
    void phase2Provisioning();
    void phase3Boot();
    void phase4Lvgl();
    void phase5Network();
    void phase6Applications();
    void bindMqttCallbacks();
};

// 全局上下文（在 app.cpp 中定义）
extern AppContext ctx;
