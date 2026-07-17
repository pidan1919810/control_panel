#include "alarm.h"
#include "config.h"
#include <Preferences.h>

AlarmManager alarmMgr;

static Preferences alarmPrefs;

// ============================================================
void AlarmManager::init() {
    alarmPrefs.begin("alarm", false);
    loadFromNVS();
    Serial.printf("[Alarm] Init: %s at %02d:%02d%s\n",
        alarm.enabled ? "ENABLED" : "DISABLED",
        alarm.hour, alarm.minute,
        alarm.repeat ? " (repeat)" : "");
}

// ============================================================
// 主循环：每秒检查一次
// ============================================================
void AlarmManager::loop(unsigned long now, int currentHour, int currentMinute) {
    (void)now;  // 未使用

    // 如果正在响铃，检查是否超时
    if (state == ALARM_RINGING) {
        if (millis() - ringStart >= ALARM_DURATION_MS) {
            Serial.println("[Alarm] Auto-dismiss (timeout)");
            dismiss();
        }
        return;
    }

    // 如果处于贪睡状态，检查贪睡是否结束
    if (state == ALARM_SNOOZED) {
        if (millis() >= snoozeUntil) {
            state = ALARM_IDLE;
            lastTriggered = false;  // 允许重新触发
            Serial.println("[Alarm] Snooze ended, re-arming");
        }
        return;
    }

    // 闹钟未启用或不是待机状态
    if (!alarm.enabled || state != ALARM_IDLE) return;

    // 检查时间匹配
    if (currentHour == alarm.hour && currentMinute == alarm.minute) {
        if (!lastTriggered) {
            // 触发闹钟
            state = ALARM_RINGING;
            ringStart = millis();
            lastTriggered = true;
            Serial.printf("[Alarm] RINGING! %02d:%02d\n", alarm.hour, alarm.minute);
        }
    } else {
        lastTriggered = false;  // 时间不同，重置触发标志
    }
}

// ============================================================
void AlarmManager::setAlarm(uint8_t hour, uint8_t minute, bool enabled, bool repeat) {
    alarm.hour = hour;
    alarm.minute = minute;
    alarm.enabled = enabled;
    alarm.repeat = repeat;
    saveToNVS();
    // 重置状态
    state = ALARM_IDLE;
    lastTriggered = false;
    Serial.printf("[Alarm] Set: %s at %02d:%02d\n", enabled ? "ON" : "OFF", hour, minute);
}

void AlarmManager::dismiss() {
    state = ALARM_DISMISSED;
    if (!alarm.repeat) {
        alarm.enabled = false;  // 一次性闹钟，关闭
        saveToNVS();
    }
    Serial.println("[Alarm] Dismissed");
}

void AlarmManager::snooze() {
    if (state == ALARM_RINGING) {
        state = ALARM_SNOOZED;
        snoozeUntil = millis() + ALARM_SNOOZE_MS;
        Serial.printf("[Alarm] Snoozed for %d min\n", ALARM_SNOOZE_MS / 60000);
    }
}

int AlarmManager::getRemainingSec() const {
    if (state != ALARM_RINGING) return 0;
    unsigned long elapsed = millis() - ringStart;
    int remain = (ALARM_DURATION_MS - elapsed) / 1000;
    return (remain > 0) ? remain : 0;
}

// ============================================================
void AlarmManager::loadFromNVS() {
    alarm.enabled = alarmPrefs.getBool("enabled", false);
    alarm.hour    = alarmPrefs.getUChar("hour", 7);
    alarm.minute  = alarmPrefs.getUChar("minute", 0);
    alarm.repeat  = alarmPrefs.getBool("repeat", false);
}

void AlarmManager::saveToNVS() {
    alarmPrefs.putBool("enabled", alarm.enabled);
    alarmPrefs.putUChar("hour", alarm.hour);
    alarmPrefs.putUChar("minute", alarm.minute);
    alarmPrefs.putBool("repeat", alarm.repeat);
}
