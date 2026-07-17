#pragma once

// ============================================================
// constants.h — 系统常量参考
// 主要配置在 config.h 中定义，此文件提供基于默认值的摘要。
// ============================================================

// --- 时序 (ms) ---
// 这些值在 config.h 中定义，这里是推荐的默认值：
// #define LOOP_DELAY_MS            20
// #define SENSOR_READ_INTERVAL     2000
// #define MQTT_REPORT_INTERVAL     30000
// #define TIME_UPDATE_INTERVAL     1000
// #define AUTO_SCREENSAVER_MS      8000
// #define WIFI_RECONNECT_MS        10000
// #define MQTT_RECONNECT_MS        5000

// --- 调度任务 ID 约定 ---
// TaskScheduler 中使用的任务名（调试用途）：
// "sensor"     → 传感器读取 + HA 状态轮询 (2s)
// "mqtt"       → MQTT 温湿度上报 (30s)
// "time"       → NTP 时间更新 + 闹钟检查 (1s)
// "weather"    → 天气数据刷新 (10min)
// "debug_log"  → 循环诊断日志 (3s)
