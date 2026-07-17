#pragma once

#include "page.h"
#include "lv_ui.h"

// ============================================================
// ScreenSaverPage — 屏保页面
// 当前委托给 lv_ui_show_screensaver()，未来将直接创建 LVGL 控件。
// ============================================================
class ScreenSaverPage : public Page {
public:
    ScreenSaverPage() : Page(PageId::SCREENSAVER) {}
    virtual ~ScreenSaverPage() {}

    const char* getName() const override { return "Screensaver"; }

    void onActivate() override {
        lv_ui_show_screensaver();
    }

    void onEncoderStep(int diff) override {
        (void)diff;
    }

    void onEncoderClick() override {}
    void onEncoderLongPress() override {}
};
