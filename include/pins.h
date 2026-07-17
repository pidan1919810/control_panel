#pragma once

// ============================================================
// 引脚定义 — AHT10 传感器 + EC11 编码器 + 额外按钮
// TFT 引脚通过 platformio.ini build_flags 配置（-DTFT_CS=15 ...）
// ============================================================

// --- AHT10 温湿度传感器 (I2C) ---
#define AHT_SDA     21
#define AHT_SCL     22

// --- EC11 旋转编码器 ---
// 注意：不要用 GPIO 34/35，它们是输入专用无上拉脚
#define ENC_CLK     33
#define ENC_DT      26
#define ENC_SW      25

// --- 额外按钮（下拉接法，配合 INPUT_PULLUP）---
#define BTN_D14     14
#define BTN_D27     27
