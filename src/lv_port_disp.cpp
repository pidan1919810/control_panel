#include "lv_port_disp.h"
#include <lvgl.h>
#include <Arduino.h>

static TFT_eSPI* tftPtr = nullptr;

// LVGL 渲染缓冲
// 单缓冲区（160×5 像素 = 0.8KB），极致节约 DRAM
#define DISP_BUF_SIZE (LV_HOR_RES_MAX * 5)

static lv_disp_draw_buf_t dispBuf;
static lv_color_t buf[DISP_BUF_SIZE];

// ============================================================
// LVGL → TFT 刷新回调
// ============================================================
static void dispFlush(lv_disp_drv_t* disp, const lv_area_t* area, lv_color_t* color_p) {
    // 调试：追踪前 5 次 flush
    static int flushCount = 0;
    if (flushCount < 5) {
        int32_t w = area->x2 - area->x1 + 1;
        int32_t h = area->y2 - area->y1 + 1;
        Serial.printf("[DISP] flush #%d: (%d,%d)-(%d,%d) %dx%d, ptr=%p\n",
            flushCount, area->x1, area->y1, area->x2, area->y2, w, h, (void*)color_p);
        flushCount++;
    }

    if (!tftPtr) {
        Serial.println("[DISP] ERROR: tftPtr is NULL!");
        lv_disp_flush_ready(disp);
        return;
    }

    // 计算目标区域
    int32_t x = area->x1;
    int32_t y = area->y1;
    int32_t w = area->x2 - x + 1;
    int32_t h = area->y2 - y + 1;

    // 防止越界
    if (x < 0 || y < 0 || w <= 0 || h <= 0 || x + w > 160 || y + h > 128) {
        Serial.printf("[DISP] ERROR: Invalid area: (%d,%d) %dx%d\n", x, y, w, h);
        lv_disp_flush_ready(disp);
        return;
    }

    // TFT_eSPI 会将像素以 RGB565 格式写入
    // LV_COLOR_16_SWAP=1 时，LVGL 已经交换了字节序，所以 pushColors 第三个参数应为 false
    tftPtr->startWrite();
    tftPtr->setAddrWindow(x, y, w, h);
    tftPtr->pushColors((uint16_t*)color_p, w * h, false);  // 改为 false
    tftPtr->endWrite();

    lv_disp_flush_ready(disp);
}

// ============================================================
// 初始化
// ============================================================
void lv_port_disp_init(TFT_eSPI* tft) {
    tftPtr = tft;

    // 初始化 LVGL（如果尚未初始化）
    lv_init();

    // 配置渲染缓冲（单缓冲模式）
    lv_disp_draw_buf_init(&dispBuf, buf, NULL, DISP_BUF_SIZE);

    // 配置显示驱动
    static lv_disp_drv_t dispDrv;
    lv_disp_drv_init(&dispDrv);
    dispDrv.hor_res = LV_HOR_RES_MAX;  // 160
    dispDrv.ver_res = LV_VER_RES_MAX;  // 128
    dispDrv.flush_cb = dispFlush;
    dispDrv.draw_buf = &dispBuf;

    // 注册显示驱动
    lv_disp_drv_register(&dispDrv);

    Serial.println("[LVGL] Display driver initialized");
}
