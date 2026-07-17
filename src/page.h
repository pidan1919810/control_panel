#pragma once

#include <Arduino.h>
#include <cstdint>

// 页面标识
enum class PageId : uint8_t {
    SCREENSAVER = 0,
    DASHBOARD,
    LIGHT_ADJUST,
    SETTINGS,

    COUNT
};

// ============================================================
// Page — 页面纯虚基类
// 每个页面封装自己的 LVGL 生命周期：
//   - onActivate()：进入页面时创建/显示控件
//   - onDeactivate()：离开页面时清理
//   - onEncoderStep(diff)：编码器旋转事件
//   - onEncoderClick()：编码器单击
//   - onEncoderLongPress()：编码器长按
//   - onTick(now)：周期性更新
// ============================================================
class Page {
public:
    Page(PageId id) : pageId(id) {}
    virtual ~Page() {}

    PageId getId() const { return pageId; }

    /// 页面名称（调试用）
    virtual const char* getName() const = 0;

    /// 页面激活：创建/显示控件
    virtual void onActivate() = 0;

    /// 页面失活：清理资源
    virtual void onDeactivate() {}

    /// 编码器旋转（每次调用表示一步）
    virtual void onEncoderStep(int diff) { (void)diff; }

    /// 编码器单击
    virtual void onEncoderClick() {}

    /// 编码器长按
    virtual void onEncoderLongPress() {}

    /// 每帧更新（由 PageManager::tick() 调度）
    virtual void onTick(unsigned long now) { (void)now; }

    /// 页面是否需要全屏刷新
    virtual bool needsRedraw() const { return false; }

protected:
    PageId pageId;
};
