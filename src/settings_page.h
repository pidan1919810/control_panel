#pragma once

#include "page.h"
#include "lv_ui.h"

// ============================================================
// SettingsPage — 设置页面
// 当前委托给 lv_ui_show_settings()。
// ============================================================
class SettingsPage : public Page {
public:
    SettingsPage() : Page(PageId::SETTINGS) {}
    virtual ~SettingsPage() {}

    const char* getName() const override { return "Settings"; }

    void onActivate() override {
        lv_ui_show_settings();
    }

    void onEncoderStep(int diff) override {
        (void)diff;
    }

    void onEncoderClick() override {}
    void onEncoderLongPress() override {}
};
