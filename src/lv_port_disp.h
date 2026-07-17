#pragma once

#include <Arduino.h>
#include <TFT_eSPI.h>

/**
 * LVGL 显示端口适配
 * 
 * 将 LVGL 的渲染输出桥接到 ST7735 屏幕。
 * 在 display.init() 之后调用 lv_port_disp_init()。
 */
void lv_port_disp_init(TFT_eSPI* tft);
