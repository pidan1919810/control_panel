#include "lv_port_indev.h"
#include <lvgl.h>
#include "pins.h"
#include "lv_ui.h"

static Encoder* encPtr = nullptr;
static int32_t lastEncoderValue = 0;
static bool lastBtnState = false;  // true = pressed (LOW)

// ============================================================
// LVGL 编码器读取回调
// ============================================================
static void encoderRead(lv_indev_drv_t* drv, lv_indev_data_t* data) {
    if (!encPtr) return;

    // ---- 读取旋转 ----
    // encPtr->getCounter() 返回累积计数值
    int32_t currentVal = encPtr->getCounter();
    int32_t diff = currentVal - lastEncoderValue;
    lastEncoderValue = currentVal;

    // 编码器反转
    int dir = lv_ui_get_encoder_reversed() ? -1 : 1;

    // 调节模式下，旋转事件由 lv_ui_encoder_step 消费，不传给 LVGL
    if (lv_ui_is_adjusting()) {
        if (diff != 0) lv_ui_encoder_step(diff * dir);
        data->enc_diff = 0;
    } else {
        // LVGL 期望 enc_diff = +1（顺时针一步）或 -1（逆时针一步）
        data->enc_diff = (diff > 0) ? dir : (diff < 0) ? -dir : 0;
    }

    // ---- 读取按钮 ----
    // EC11 按钮是 LOW 有效（按下=LOW，释放=HIGH）
    bool btnPressing = (digitalRead(ENC_SW) == LOW);
    data->state = btnPressing ? LV_INDEV_STATE_PR : LV_INDEV_STATE_REL;

    // 如果按钮状态变化且刚按下，记录
    if (btnPressing && !lastBtnState) {
        // 按下瞬间，已通过 state=PR 告知 LVGL
    }
    lastBtnState = btnPressing;
}

// ============================================================
// 初始化
// ============================================================
void lv_port_indev_init(Encoder* enc) {
    encPtr = enc;
    lastEncoderValue = encPtr->getCounter();
    lastBtnState = (digitalRead(ENC_SW) == LOW);

    // 配置输入设备驱动
    static lv_indev_drv_t indevDrv;
    lv_indev_drv_init(&indevDrv);
    indevDrv.type = LV_INDEV_TYPE_ENCODER;
    indevDrv.read_cb = encoderRead;

    // 注册输入设备
    lv_indev_t* indev = lv_indev_drv_register(&indevDrv);

    // 创建默认组并关联编码器
    lv_group_t* group = lv_group_create();
    lv_group_set_default(group);
    lv_indev_set_group(indev, group);

    Serial.println("[LVGL] Encoder input driver initialized");
}
