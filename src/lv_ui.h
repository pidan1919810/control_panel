#pragma once

#include <Arduino.h>
#include <lvgl.h>
#include "network.h"
#include "weather.h"

// ==================== 初始化 ====================
void lv_ui_init();

// ==================== 屏幕切换 ====================
void lv_ui_show_screensaver();
void lv_ui_show_dashboard();
void lv_ui_show_light_adjust(int deviceIdx);
void lv_ui_show_settings();

// ==================== 数据更新 ====================
void lv_ui_update_time(const char* timeStr);
void lv_ui_update_status();
void lv_ui_update_sensor(float temp, float humid);
void lv_ui_rebuild_device_list();

// ==================== 外部状态设置（替代旧 PageManager）====================
void lv_ui_set_brightness(uint8_t v);
uint8_t lv_ui_get_brightness();
void lv_ui_set_screensaver_bg_color(uint16_t c);
void lv_ui_set_accent_color(uint16_t c);
uint16_t lv_ui_get_accent_color();
void lv_ui_set_encoder_reversed(bool v);
bool lv_ui_get_encoder_reversed();
void lv_ui_set_alarm(bool active);

// ==================== Factory Reset 回调 ====================
using FactoryResetCallback = void (*)();
void lv_ui_set_factory_reset_callback(FactoryResetCallback cb);

// ==================== Toast ====================
void lv_ui_show_toast(const char* msg, uint32_t durationMs);

// ==================== 调节模式（编码器分流）====================
enum AdjustTarget { ADJUST_NONE = 0, ADJUST_BRIGHTNESS, ADJUST_ACCENT };
bool lv_ui_is_adjusting();
void lv_ui_encoder_step(int diff);

// ==================== 屏保图片刷新 ====================
void lv_ui_refresh_screensaver_image();

// ==================== 自动屏保 ====================
bool lv_ui_is_screensaver();
void lv_ui_auto_screensaver_check(uint32_t now, uint32_t timeoutMs);
