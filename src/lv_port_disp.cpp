#include "lv_port_disp.h"
#include <lvgl.h>

static TFT_eSPI* tftPtr = nullptr;

// LVGL 渲染缓冲
// 单缓冲区（160×20 像素 = 6.4KB），节省 DRAM
#define DISP_BUF_SIZE (LV_HOR_RES_MAX * 20)

static lv_disp_draw_buf_t dispBuf;
static lv_color_t buf[DISP_BUF_SIZE];

// ============================================================
// LVGL → TFT 刷新回调
// ============================================================
static void dispFlush(lv_disp_drv_t* disp, const lv_area_t* area, lv_color_t* color_p) {
    if (!tftPtr) {
        lv_disp_flush_ready(disp);
        return;
    }

    // 计算目标区域
    int32_t x = area->x1;
    int32_t y = area->y1;
    int32_t w = area->x2 - x + 1;
    int32_t h = area->y2 - y + 1;

    // TFT_eSPI 会将像素以 RGB565 格式写入
    // 使用 setAddrWindow + pushColors 批量写入
    tftPtr->startWrite();
    tftPtr->setAddrWindow(x, y, w, h);
    tftPtr->pushColors((uint16_t*)color_p, w * h, true);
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
