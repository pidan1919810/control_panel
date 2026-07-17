#pragma once

#include <Arduino.h>
#include "persistence.h"
#include "config.h"

// 闹钟状态
enum AlarmState {
    ALARM_IDLE = 0,        // 待机
    ALARM_RINGING,         // 正在响铃
    ALARM_SNOOZED,         // 已贪睡
    ALARM_DISMISSED,       // 已关闭
};

// 闹钟数据结构
struct AlarmData {
    bool enabled = false;     // 闹钟是否启用
    uint8_t hour = 7;        // 小时 0-23
    uint8_t minute = 0;      // 分钟 0-59
    bool repeat = false;     // 是否每日重复
};

/**
 * AlarmManager — 闹钟/定时器管理
 * 
 * 使用 NTP 时间精确触发闹钟。
 * 无蜂鸣器时用屏幕闪烁做视觉提醒。
 */
class AlarmManager {
public:
    void init();
    void loop(unsigned long now, int currentHour, int currentMinute);

    // 闹钟设置
    void setAlarm(uint8_t hour, uint8_t minute, bool enabled, bool repeat);
    const AlarmData& getAlarm() const { return alarm; }

    // 操作
    void dismiss();     // 关闭闹钟
    void snooze();      // 贪睡

    // 状态
    AlarmState getState() const { return state; }
    bool isRinging() const { return state == ALARM_RINGING; }

    // 当前闹钟触发剩余秒数（用于 UI 显示）
    int getRemainingSec() const;

private:
    AlarmData alarm;
    AlarmState state = ALARM_IDLE;
    unsigned long ringStart = 0;
    unsigned long snoozeUntil = 0;
    bool lastTriggered = false;  // 防止同一分钟重复触发

    // NVS 存取
    void loadFromNVS();
    void saveToNVS();
};

extern AlarmManager alarmMgr;
