#pragma once

#include <Arduino.h>
#include <lvgl.h>
#include "network.h"

// 初始化所有 LVGL 页面
void lv_ui_init();

// 屏幕切换
void lv_ui_show_screensaver();
void lv_ui_show_dashboard();
void lv_ui_show_light_adjust(int deviceIdx);
void lv_ui_show_settings();

// 更新数据
void lv_ui_update_time(const char* timeStr);
void lv_ui_update_status();
void lv_ui_rebuild_device_list();

// 状态查询
bool lv_ui_is_screensaver();
