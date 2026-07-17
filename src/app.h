#pragma once

#include <Arduino.h>

// ============================================================
// App — 应用程序主入口类
// 封装 setup() 和 loop()，将初始化委托给 AppContext 的阶段序列，
// 将周期性任务委托给 TaskScheduler。
// ============================================================
class App {
public:
    App();
    ~App();

    /// 初始化所有子系统（委托给 AppContext::runInitSequence）
    void setup();

    /// 每帧调度（TaskScheduler + 网络/OTA/LVGL 维护）
    void loop();

    /// 重启设备
    void restart();

private:
    // 调度任务 ID
    int taskSensor     = -1;
    int taskMqttReport = -1;
    int taskTimeUpdate = -1;
    int taskWeather    = -1;
    int taskDebugLog   = -1;

    // 传感器缓存
    float curTemp  = 0.0f;
    float curHumid = 0.0f;

    // 是否等待恢复设备状态
    bool needStateRestore = false;

    // 调度任务回调
    void onSensorTask();
    void onMqttReportTask();
    void onTimeUpdateTask();
    void onWeatherTask();
    void onDebugLogTask();

    // 状态恢复
    void restoreDeviceStates();
};

// 全局单例声明
extern App app;
