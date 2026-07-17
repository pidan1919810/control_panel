#pragma once

#include <Arduino.h>
#include "page_manager.h"

// ============================================================
// UiController — UI 事件路由与数据绑定层
// 连接外部事件（编码器、传感器、网络）到 PageManager，
// 封装 lv_ui_update_xxx() 数据推送逻辑。
// ============================================================
class UiController {
public:
    UiController(PageManager& pm);

    /// 初始化（注册页面、绑定初始状态）
    void init();

    /// 每帧调用（由 App::loop() 驱动）
    void tick(unsigned long now);

    /// 编码器事件
    void onEncoderStep(int diff);
    void onEncoderClick();
    void onEncoderLongPress();

    // === 数据更新（由调度任务调用） ===
    void updateSensor(float temp, float humid);
    void updateTime(const char* timeStr);
    void updateStatus();
    void rebuildDeviceList();
    void setBrightness(uint8_t v);
    void setAlarm(bool active);

    /// 获取 PageManager 引用
    PageManager& getPageManager() { return pageManager; }

private:
    PageManager& pageManager;
};
