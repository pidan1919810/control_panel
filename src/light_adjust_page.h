#pragma once

#include "page.h"
#include "lv_ui.h"

// ============================================================
// LightAdjustPage — 灯光调节页面
// 当前委托给 lv_ui_show_light_adjust()。
// ============================================================
class LightAdjustPage : public Page {
public:
    LightAdjustPage() : Page(PageId::LIGHT_ADJUST) {}
    virtual ~LightAdjustPage() {}

    const char* getName() const override { return "LightAdjust"; }

    void onActivate() override {
        lv_ui_show_light_adjust(0);
    }

    void onEncoderStep(int diff) override {
        // LVGL 调节模式由 lv_ui_encoder_step 处理
        (void)diff;
    }

    void onEncoderClick() override {}
    void onEncoderLongPress() override {}
};
