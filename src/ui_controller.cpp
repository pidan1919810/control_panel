#include "ui_controller.h"
#include "lv_ui.h"

UiController::UiController(PageManager& pm) : pageManager(pm) {}

void UiController::init() {
    // 注册默认页面（未来将从 lv_ui.cpp 拆分出 Page 子类）
    // 目前页面由 lv_ui 管理，PageManager 作为导航壳
}

void UiController::tick(unsigned long now) {
    pageManager.tick(now);
}

void UiController::onEncoderStep(int diff) {
    pageManager.encoderStep(diff);
}

void UiController::onEncoderClick() {
    pageManager.encoderClick();
}

void UiController::onEncoderLongPress() {
    pageManager.encoderLongPress();
}

// ============================================================
// 数据更新 — 委托给 LVGL UI
// ============================================================

void UiController::updateSensor(float temp, float humid) {
    lv_ui_update_sensor(temp, humid);
}

void UiController::updateTime(const char* timeStr) {
    lv_ui_update_time(timeStr);
}

void UiController::updateStatus() {
    lv_ui_update_status();
}

void UiController::rebuildDeviceList() {
    lv_ui_rebuild_device_list();
}

void UiController::setBrightness(uint8_t v) {
    lv_ui_set_brightness(v);
}

void UiController::setAlarm(bool active) {
    lv_ui_set_alarm(active);
}
