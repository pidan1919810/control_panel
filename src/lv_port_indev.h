#pragma once

#include <Arduino.h>
#include "encoder.h"

/**
 * LVGL 编码器输入端口适配
 * 
 * 将 EC11 编码器桥接到 LVGL 的 LV_INDEV_TYPE_ENCODER。
 * 在 encoder.init() 之后调用 lv_port_indev_init()。
 */
void lv_port_indev_init(Encoder* enc);
