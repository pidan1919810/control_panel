#ifndef LV_CONF_H
#define LV_CONF_H

#include <stdint.h>

/* ===================
   颜色设置
 * =================== */
#define LV_COLOR_DEPTH     16     /* ST7735 是 RGB565 */
#define LV_COLOR_16_SWAP   1      /* TFT_eSPI 需要字节交换 */

/* ===================
   内存设置（ESP32）
 * =================== */
#define LV_MEM_CUSTOM      0
#define LV_MEM_SIZE        (48UL * 1024UL)   /* LVGL 堆 48KB */
#define LV_MEM_BUF_MAX_NUM 16

/* ===================
   显示 & 帧缓冲
 * =================== */
#define LV_HOR_RES_MAX     160
#define LV_VER_RES_MAX     128

/* ===================
   输入设备
 * =================== */
#define LV_INDEV_USE_ENC   1
#define LV_INDEV_USE_BUTTON   0
#define LV_INDEV_USE_KEYPAD   0
#define LV_INDEV_USE_TOUCH   0

/* ===================
   启用控件
 * =================== */
#define LV_USE_BTN         1
#define LV_USE_LABEL       1
#define LV_USE_IMG         1
#define LV_USE_LIST        1
#define LV_USE_SLIDER      1
#define LV_USE_ROLLER      1
#define LV_USE_DROPDOWN    1
#define LV_USE_SWITCH      0
#define LV_USE_CHART       0
#define LV_USE_BAR         1
#define LV_USE_LINE        0
#define LV_USE_ARC         0
#define LV_USE_TABLE       0
#define LV_USE_TEXTAREA    0
#define LV_USE_KEYBOARD    0
#define LV_USE_SPINNER     0
#define LV_USE_CALENDAR    0
#define LV_USE_SPINBOX     0
#define LV_USE_METER       0

// 图片解码器
#define LV_USE_BMP         1
#define LV_USE_GIF         0
#define LV_USE_PNG         0
#define LV_USE_QRCODE      0

/* ===================
   主题
 * =================== */
#define LV_USE_THEME_DEFAULT   1
#define LV_THEME_DEFAULT_DARK  0
#define LV_THEME_DEFAULT_GROW  0

/* ===================
   字体
 * =================== */
#define LV_FONT_MONTSERRAT_12  1
#define LV_FONT_MONTSERRAT_14  1
#define LV_FONT_MONTSERRAT_16  1
#define LV_FONT_MONTSERRAT_24  0
#define LV_FONT_MONTSERRAT_48  0
// #define LV_FONT_DEFAULT        &lv_font_montserrat_14

/* ===================
   日志
 * =================== */
#define LV_USE_LOG      1
#define LV_LOG_LEVEL    LV_LOG_LEVEL_WARN

/* ===================
   其他
 * =================== */
#define LV_USE_TICK_CUSTOM  0
#define LV_TICK_CUSTOM_INCLUDE "Arduino.h"
#define LV_TICK_CUSTOM_SYS_TIME_EXPR (millis())

// 文件系统 — 不使用 LVGL FS 接口（自行加载图片到内存）
#define LV_USE_FS_IF        0

// 图片缓存
#define LV_IMG_CACHE_DEF_SIZE 0

#define LV_GCROOT
#define LV_BUILD_EXAMPLES  0

#endif /* LV_CONF_H */
