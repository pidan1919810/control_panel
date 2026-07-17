#include "page_manager.h"
#include "lv_ui.h"

PageManager::PageManager() {}

bool PageManager::registerPage(Page* page) {
    if (!page) return false;
    int id = static_cast<int>(page->getId());
    if (id >= MAX_PAGES || id >= static_cast<int>(PageId::COUNT)) return false;
    if (pages[id]) return false;  // 已注册
    pages[id] = page;
    pageCount++;
    return true;
}

void PageManager::switchTo(PageId id, bool animate) {
    if (id == currentId) return;
    if (id >= PageId::COUNT) return;

    // 失活当前页面
    Page* cur = pages[static_cast<int>(currentId)];
    if (cur) cur->onDeactivate();

    prevId = currentId;
    currentId = id;

    // 激活新页面 — 委托给 LVGL UI
    switch (id) {
        case PageId::SCREENSAVER:
            lv_ui_show_screensaver();
            break;
        case PageId::DASHBOARD:
            lv_ui_show_dashboard();
            break;
        case PageId::LIGHT_ADJUST:
            lv_ui_show_light_adjust(0);
            break;
        case PageId::SETTINGS:
            lv_ui_show_settings();
            break;
        default:
            break;
    }

    Page* next = pages[static_cast<int>(id)];
    if (next) next->onActivate();
}

void PageManager::goBack() {
    switchTo(prevId);
}

void PageManager::tick(unsigned long now) {
    Page* cur = pages[static_cast<int>(currentId)];
    if (cur) cur->onTick(now);
}

void PageManager::encoderStep(int diff) {
    // 如果 LVGL 的调节模式激活，由 lv_ui 处理
    if (lv_ui_is_adjusting()) {
        lv_ui_encoder_step(diff);
        return;
    }

    Page* cur = pages[static_cast<int>(currentId)];
    if (cur) cur->onEncoderStep(diff);
}

void PageManager::encoderClick() {
    Page* cur = pages[static_cast<int>(currentId)];
    if (cur) cur->onEncoderClick();
}

void PageManager::encoderLongPress() {
    Page* cur = pages[static_cast<int>(currentId)];
    if (cur) cur->onEncoderLongPress();
}

bool PageManager::isAdjusting() const {
    return lv_ui_is_adjusting();
}
