#pragma once

#include <Arduino.h>
#include "page.h"

// 最大页面数
constexpr size_t MAX_PAGES = 8;

// ============================================================
// PageManager — 页面导航管理器
// 管理页面注册、切换和生命周期。
// 封装 lv_ui_show_xxx() 调用，为 UI 提供分层导航抽象。
// ============================================================
class PageManager {
public:
    PageManager();

    /// 注册一个页面（由 App::setup 或 UiController 调用）
    bool registerPage(Page* page);

    /// 切换到指定页面
    /// @param animate 是否允许切换动画
    void switchTo(PageId id, bool animate = true);

    /// 获取当前页面 ID
    PageId current() const { return currentId; }

    /// 获取前一个页面 ID
    PageId previous() const { return prevId; }

    /// 返回上一页
    void goBack();

    /// 每帧调用：驱动当前页面的 onTick
    void tick(unsigned long now);

    /// 编码器事件分发
    void encoderStep(int diff);
    void encoderClick();
    void encoderLongPress();

    /// 页面是否在屏保模式
    bool isScreensaver() const { return currentId == PageId::SCREENSAVER; }

    /// 是否为调节模式（灯光/亮度调节）
    bool isAdjusting() const;

private:
    Page* pages[static_cast<int>(PageId::COUNT)] = {};
    int pageCount = 0;
    PageId currentId = PageId::SCREENSAVER;
    PageId prevId = PageId::SCREENSAVER;
};
