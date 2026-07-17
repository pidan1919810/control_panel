#pragma once

#include "page.h"
#include "lv_ui.h"

// ============================================================
// DashboardPage — 仪表盘页面（设备列表）
// 当前委托给 lv_ui_show_dashboard()。
// ============================================================
class DashboardPage : public Page {
public:
    DashboardPage() : Page(PageId::DASHBOARD) {}
    virtual ~DashboardPage() {}

    const char* getName() const override { return "Dashboard"; }

    void onActivate() override {
        lv_ui_show_dashboard();
    }

    void onEncoderStep(int diff) override {
        // LVGL 的编码器组会自动处理列表导航
        (void)diff;
    }

    void onEncoderClick() override {
        // 单击进入设备详情/灯光调节
    }

    void onEncoderLongPress() override {
        // 长按返回屏保
    }
};
