#include "lv_ui.h"
#include "lv_port_indev.h"
#include "lv_port_disp.h"
#include "config.h"
#include "network.h"
#include "display.h"
#include "persistence.h"
#include "weather.h"
#include "image_mgr.h"
#include <lvgl.h>
#include <Preferences.h>

extern Display display;

// ==================== 页面对象 ====================
static lv_obj_t* screensaver_scr = nullptr;
static lv_obj_t* dashboard_scr = nullptr;
static lv_obj_t* light_scr = nullptr;
static lv_obj_t* settings_scr = nullptr;

// ==================== 屏保控件 ====================
static lv_obj_t* clock_label = nullptr;
static lv_obj_t* screensaver_img = nullptr;
static bool screensaver_has_img = false;
static lv_img_dsc_t* screensaver_img_dsc = nullptr;
static uint8_t* screensaver_img_buf = nullptr;
static uint16_t g_bgColor = DEFAULT_BG_COLOR;

// ==================== 仪表盘控件 ====================
static lv_obj_t* device_list = nullptr;
static lv_obj_t* bottom_bar = nullptr;
static char bottom_str[40] = "";

// ==================== 灯光调节控件 ====================
static lv_obj_t* brightness_slider = nullptr;
static lv_obj_t* temp_slider = nullptr;
static lv_obj_t* rgb_label = nullptr;
static lv_obj_t* back_btn_light = nullptr;
static int light_device_idx = -1;
static int rgb_channel = 0;

// ==================== 设置页控件 ====================
#define SETTINGS_COUNT 8
static lv_obj_t* settings_btns[SETTINGS_COUNT] = {nullptr};
static lv_obj_t* settings_vals[SETTINGS_COUNT] = {nullptr};

// ==================== 状态变量 ====================
static bool isScreensaver = true;
static uint32_t g_lastActivity = 0;
static FactoryResetCallback g_factoryResetCb = nullptr;
static uint8_t g_brightness = DEFAULT_BRIGHTNESS;
static uint16_t g_accentColor = DEFAULT_ACCENT_COLOR;
static bool g_encoderReversed = ENC_REVERSED_DEFAULT;
static AdjustTarget g_adjTarget = ADJUST_NONE;
static uint32_t g_factoryConfirmUntil = 0;

// ==================== Toast ====================
static uint32_t g_toastEnd = 0;
static char g_toastMsg[32] = "";

// ==================== Accent 颜色表 ====================
static const uint16_t COLOR_VALS[] = {TFT_BLACK,0x001F,0xF800,0x07E0,0xFFE0,0xF81F,0x07FF,0xFFFF};
static const char* COLOR_NAMES[] = {"Black","Navy","Red","Green","Yellow","Magenta","Cyan","White"};
static int g_colorIndex = 0;

// ==================== BMP 加载 ====================
static bool load_screensaver_image() {
    if (!imgMgr.hasImage()) return false;
    File f = LittleFS.open(imgMgr.getCurrentImagePath(), "r");
    if (!f) return false;
    size_t fsize = f.size();
    if (fsize < 54 || fsize > 70000) { f.close(); return false; }
    if (screensaver_img_buf) { free(screensaver_img_buf); screensaver_img_buf = nullptr; }
    if (screensaver_img_dsc) { free(screensaver_img_dsc); screensaver_img_dsc = nullptr; }
    screensaver_img_buf = (uint8_t*)malloc(fsize);
    if (!screensaver_img_buf) { f.close(); return false; }
    f.read(screensaver_img_buf, fsize); f.close();
    screensaver_img_dsc = (lv_img_dsc_t*)malloc(sizeof(lv_img_dsc_t));
    if (!screensaver_img_dsc) { free(screensaver_img_buf); screensaver_img_buf = nullptr; return false; }
    screensaver_img_dsc->header.always_zero = 0;
    screensaver_img_dsc->header.w = 160; screensaver_img_dsc->header.h = 128;
    screensaver_img_dsc->header.cf = LV_IMG_CF_RAW;
    screensaver_img_dsc->data_size = fsize;
    screensaver_img_dsc->data = screensaver_img_buf;
    return true;
}

// ==================== 屏保页 ====================
static void create_screensaver() {
    screensaver_scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(screensaver_scr, lv_color_black(), 0);

    screensaver_img = lv_img_create(screensaver_scr);
    screensaver_has_img = load_screensaver_image();
    if (screensaver_has_img && screensaver_img_dsc)
        lv_img_set_src(screensaver_img, screensaver_img_dsc);
    lv_obj_center(screensaver_img);

    clock_label = lv_label_create(screensaver_scr);
    lv_label_set_text(clock_label, "--:--");
    lv_obj_set_style_text_color(clock_label, lv_color_white(), 0);
    lv_obj_set_style_text_opa(clock_label, LV_OPA_90, 0);
    lv_obj_align(clock_label, LV_ALIGN_CENTER, 0, 0);

    lv_obj_add_flag(clock_label, LV_OBJ_FLAG_CLICKABLE);
    lv_group_t* g = lv_group_get_default();
    if (!g) { g = lv_group_create(); lv_group_set_default(g); }
    lv_group_add_obj(g, clock_label);
    lv_group_focus_obj(clock_label);
    lv_obj_add_event_cb(clock_label, [](lv_event_t*){ lv_ui_show_dashboard(); }, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(clock_label, [](lv_event_t*){ lv_ui_show_dashboard(); }, LV_EVENT_FOCUSED, NULL);
}

// ==================== 仪表盘页 ====================
static void on_device_btn_click(lv_event_t* e) {
    lv_obj_t* btn = lv_event_get_target(e);
    int idx = (int)(intptr_t)lv_obj_get_user_data(btn);
    if (idx < 0) return;
    if (idx >= net.deviceCount()) { lv_ui_show_screensaver(); return; }
    if (net.deviceType(idx) == DEVICE_LIGHT) { lv_ui_show_light_adjust(idx); }
    else {
        net.toggleDevice(idx);
        lv_ui_show_toast(net.deviceState(idx) ? "ON" : "OFF", 1500);
        lv_ui_rebuild_device_list();
    }
}
static void on_device_btn_longpress(lv_event_t* e) { lv_ui_show_settings(); }

static void create_dashboard() {
    dashboard_scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(dashboard_scr, lv_color_black(), 0);
    lv_obj_t* title = lv_label_create(dashboard_scr);
    lv_label_set_text(title, "Devices");
    lv_obj_set_style_text_color(title, lv_color_hex(0xFD20), 0);
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, 8, 4);
    device_list = lv_list_create(dashboard_scr);
    lv_obj_set_size(device_list, 152, 96);
    lv_obj_align(device_list, LV_ALIGN_TOP_MID, 0, 20);
    lv_obj_set_style_border_width(device_list, 0, 0);
    lv_obj_set_style_bg_color(device_list, lv_color_black(), 0);
    lv_obj_set_style_pad_all(device_list, 0, 0);
    lv_obj_t* ph = lv_list_add_btn(device_list, NULL, "Connecting...");
    lv_obj_set_style_text_color(ph, lv_color_hex(0x888888), 0);
    bottom_bar = lv_label_create(dashboard_scr);
    lv_label_set_text(bottom_bar, "");
    lv_obj_set_style_text_color(bottom_bar, lv_color_hex(0x888888), 0);
    lv_obj_align(bottom_bar, LV_ALIGN_BOTTOM_LEFT, 4, -2);
}

// ==================== 灯光调节页 ====================
static void on_brightness_change(lv_event_t* e) {
    int val = (int)lv_slider_get_value(lv_event_get_target(e));
    if (light_device_idx >= 0) net.setLightBrightness(light_device_idx, (uint8_t)val);
}
static void on_temp_change(lv_event_t* e) {
    int val = (int)lv_slider_get_value(lv_event_get_target(e));
    if (light_device_idx >= 0) net.setLightColorTemp(light_device_idx, (uint16_t)val);
}
static void on_rgb_click(lv_event_t*) {
    rgb_channel = (rgb_channel + 1) % 3;
    lv_ui_show_toast(rgb_channel == 0 ? "R" : rgb_channel == 1 ? "G" : "B", 1000);
}

static void create_light_adjust() {
    light_scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(light_scr, lv_color_black(), 0);
    lv_obj_t* dev_name = lv_label_create(light_scr);
    lv_label_set_text(dev_name, "Light");
    lv_obj_set_style_text_color(dev_name, lv_color_white(), 0);
    lv_obj_align(dev_name, LV_ALIGN_TOP_LEFT, 8, 6);

    lv_obj_t* lbl_b = lv_label_create(light_scr);
    lv_label_set_text(lbl_b, "Brightness");
    lv_obj_set_style_text_color(lbl_b, lv_color_hex(0x888888), 0);
    lv_obj_align(lbl_b, LV_ALIGN_TOP_LEFT, 8, 26);
    brightness_slider = lv_slider_create(light_scr);
    lv_obj_set_size(brightness_slider, 140, 10);
    lv_slider_set_range(brightness_slider, 0, 255);
    lv_obj_align(brightness_slider, LV_ALIGN_TOP_MID, 0, 42);
    lv_obj_add_event_cb(brightness_slider, on_brightness_change, LV_EVENT_VALUE_CHANGED, NULL);

    lv_obj_t* lbl_c = lv_label_create(light_scr);
    lv_label_set_text(lbl_c, "Color Temp");
    lv_obj_set_style_text_color(lbl_c, lv_color_hex(0x888888), 0);
    lv_obj_align(lbl_c, LV_ALIGN_TOP_LEFT, 8, 58);
    temp_slider = lv_slider_create(light_scr);
    lv_obj_set_size(temp_slider, 140, 10);
    lv_slider_set_range(temp_slider, 153, 500);
    lv_obj_align(temp_slider, LV_ALIGN_TOP_MID, 0, 74);
    lv_obj_add_event_cb(temp_slider, on_temp_change, LV_EVENT_VALUE_CHANGED, NULL);

    lv_obj_t* lbl_r = lv_label_create(light_scr);
    lv_label_set_text(lbl_r, "RGB");
    lv_obj_set_style_text_color(lbl_r, lv_color_hex(0x888888), 0);
    lv_obj_align(lbl_r, LV_ALIGN_TOP_LEFT, 8, 90);
    rgb_label = lv_label_create(light_scr);
    lv_label_set_text(rgb_label, "R:255 G:255 B:255");
    lv_obj_set_style_text_color(rgb_label, lv_color_white(), 0);
    lv_obj_align(rgb_label, LV_ALIGN_TOP_RIGHT, -8, 90);
    lv_obj_add_flag(rgb_label, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(rgb_label, on_rgb_click, LV_EVENT_CLICKED, NULL);

    back_btn_light = lv_btn_create(light_scr);
    lv_obj_set_size(back_btn_light, 80, 22);
    lv_obj_align(back_btn_light, LV_ALIGN_BOTTOM_MID, 0, -4);
    lv_obj_set_style_bg_color(back_btn_light, lv_color_hex(0x222222), 0);
    lv_obj_t* bl = lv_label_create(back_btn_light);
    lv_label_set_text(bl, "Back");
    lv_obj_set_style_text_color(bl, lv_color_hex(0x888888), 0);
    lv_obj_center(bl);
    lv_obj_add_event_cb(back_btn_light, [](lv_event_t*){ lv_ui_show_dashboard(); }, LV_EVENT_CLICKED, NULL);
    lv_group_t* g = lv_group_get_default();
    if (!g) { g = lv_group_create(); lv_group_set_default(g); }
    lv_group_add_obj(g, brightness_slider);
    lv_group_add_obj(g, temp_slider);
    lv_group_add_obj(g, back_btn_light);
}

// ==================== 设置页 ====================
static void on_settings_click(lv_event_t* e) {
    lv_obj_t* row = lv_event_get_target(e);
    int idx = -1;
    for (int i = 0; i < SETTINGS_COUNT; i++) if (settings_btns[i] == row) { idx = i; break; }
    if (idx < 0) return;
    g_lastActivity = millis();

    // 任何非 Factory 点击都清除确认状态
    if (idx != 6) g_factoryConfirmUntil = 0;

    if (idx == 0) {
        bool entering = (g_adjTarget != ADJUST_BRIGHTNESS);
        g_adjTarget = entering ? ADJUST_BRIGHTNESS : ADJUST_NONE;
        if (!entering) { persistenceSaveBrightness(g_brightness); display.setBrightness(g_brightness); }
    } else if (idx == 3) {
        bool entering = (g_adjTarget != ADJUST_ACCENT);
        g_adjTarget = entering ? ADJUST_ACCENT : ADJUST_NONE;
        if (!entering) persistenceSaveAccentColor(g_accentColor);
    } else {
        g_adjTarget = ADJUST_NONE;  // 其他项退出调节
        if (idx == 4) { g_encoderReversed = !g_encoderReversed; persistenceSaveEncoderReversed(g_encoderReversed); }
        else if (idx == 5) { imgMgr.startWebUpload(); lv_ui_show_toast(imgMgr.getIPString(), 3000); }
        else if (idx == 6) {
            // Factory Reset — 双击确认
            if (g_factoryConfirmUntil > 0 && millis() < g_factoryConfirmUntil) {
                g_factoryConfirmUntil = 0;
                lv_ui_show_toast("Resetting...", 3000);
                if (g_factoryResetCb) g_factoryResetCb();
            } else {
                g_factoryConfirmUntil = millis() + 3000;
                lv_ui_show_toast("Press again", 2000);
            }
        } else if (idx == 7) lv_ui_show_screensaver();
    }
    lv_ui_update_status();
}

static void create_settings() {
    settings_scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(settings_scr, lv_color_black(), 0);
    const char* labels[SETTINGS_COUNT] = {"Brightness","WiFi","MQTT","Accent","Reverse","Upload Img","Factory","< Back"};
    for (int i = 0; i < SETTINGS_COUNT; i++) {
        lv_obj_t* row = lv_obj_create(settings_scr);
        lv_obj_set_size(row, 152, 18);
        lv_obj_set_pos(row, 4, 4 + i * 20);
        lv_obj_set_style_bg_color(row, lv_color_black(), 0);
        lv_obj_set_style_border_width(row, 0, 0);
        lv_obj_t* lbl = lv_label_create(row);
        lv_label_set_text(lbl, labels[i]);
        lv_obj_set_style_text_color(lbl, lv_color_hex(0xBBBBBB), 0);
        lv_obj_align(lbl, LV_ALIGN_LEFT_MID, 4, 0);
        lv_obj_t* val = lv_label_create(row);
        lv_label_set_text(val, "");
        lv_obj_set_style_text_color(val, lv_color_hex(0x888888), 0);
        lv_obj_align(val, LV_ALIGN_RIGHT_MID, -4, 0);
        settings_btns[i] = row; settings_vals[i] = val;
        lv_obj_add_event_cb(row, on_settings_click, LV_EVENT_CLICKED, NULL);
        lv_group_t* g = lv_group_get_default();
        if (!g) { g = lv_group_create(); lv_group_set_default(g); }
        lv_group_add_obj(g, row);
    }
}

// ==================== 初始化 ====================
void lv_ui_init() { create_screensaver(); create_dashboard(); create_light_adjust(); create_settings(); lv_ui_show_screensaver(); Serial.println("[UI] All pages created, screensaver loaded"); }

// ==================== 屏幕切换 ====================
void lv_ui_show_screensaver() { if (screensaver_scr) { lv_scr_load(screensaver_scr); if (clock_label) lv_group_focus_obj(clock_label); } isScreensaver = true; g_lastActivity = millis(); }
void lv_ui_show_dashboard() { if (dashboard_scr) lv_scr_load(dashboard_scr); isScreensaver = false; g_lastActivity = millis(); }
void lv_ui_show_light_adjust(int deviceIdx) {
    if (!light_scr) return;
    if (deviceIdx < 0 || deviceIdx >= net.deviceCount()) { lv_ui_show_toast("Invalid device", 2000); return; }
    light_device_idx = deviceIdx; rgb_channel = 0;
    lv_slider_set_value(brightness_slider, net.deviceBrightness(deviceIdx), LV_ANIM_OFF);
    lv_slider_set_value(temp_slider, net.deviceColorTemp(deviceIdx), LV_ANIM_OFF);
    const uint8_t* rgb = net.deviceRGB(deviceIdx);
    char s[24]; snprintf(s, sizeof(s), "R:%d G:%d B:%d", rgb[0], rgb[1], rgb[2]); lv_label_set_text(rgb_label, s);
    lv_scr_load(light_scr); isScreensaver = false; g_lastActivity = millis();
}
void lv_ui_show_settings() {
    if (settings_scr) lv_scr_load(settings_scr); isScreensaver = false;
    g_adjTarget = ADJUST_NONE; g_lastActivity = millis();
}

// ==================== 数据更新 ====================
void lv_ui_update_time(const char* t) { if (clock_label) lv_label_set_text(clock_label, t); }
void lv_ui_update_sensor(float temp, float humid) {
    snprintf(bottom_str, sizeof(bottom_str), "%.1fC %.0f%%", temp, humid);
    int n = min(net.deviceCount(), 4);
    for (int i = 0; i < n; i++) { strncat(bottom_str, net.deviceState(i) ? " *" : " o", sizeof(bottom_str)-strlen(bottom_str)-1); }
    if (bottom_bar && !g_toastMsg[0]) lv_label_set_text(bottom_bar, bottom_str);
}
void lv_ui_update_status() {
    for (int i = 0; i < SETTINGS_COUNT; i++) {
        if (!settings_vals[i]) continue;
        char v[24] = "";
        if (i == 0) snprintf(v, sizeof(v), (g_adjTarget == ADJUST_BRIGHTNESS) ? ">>%d%%<<" : "%d%%", g_brightness);
        else if (i == 1) snprintf(v, sizeof(v), net.isWiFiConnected() ? "OK" : "--");
        else if (i == 2) snprintf(v, sizeof(v), net.isMqttConnected() ? "OK" : "--");
        else if (i == 3) snprintf(v, sizeof(v), (g_adjTarget == ADJUST_ACCENT) ? ">>%s<<" : "%s", COLOR_NAMES[g_colorIndex]);
        else if (i == 4) snprintf(v, sizeof(v), g_encoderReversed ? "YES" : "no");
        else if (i == 6 && g_factoryConfirmUntil > 0 && millis() < g_factoryConfirmUntil) snprintf(v, sizeof(v), "Confirm");
        lv_label_set_text(settings_vals[i], v);
    }

    // Factory 确认超时清理
    if (g_factoryConfirmUntil > 0 && millis() >= g_factoryConfirmUntil) {
        g_factoryConfirmUntil = 0;
        lv_label_set_text(settings_vals[6], "");
    }
    if (g_toastMsg[0] && millis() >= g_toastEnd) { g_toastMsg[0] = '\0'; if (bottom_bar) lv_label_set_text(bottom_bar, bottom_str); }
}
void lv_ui_rebuild_device_list() {
    lv_obj_clean(device_list); lv_obj_set_style_border_width(device_list, 0, 0); lv_obj_set_style_bg_color(device_list, lv_color_black(), 0);
    int count = net.deviceCount();
    for (int i = 0; i < count; i++) {
        lv_obj_t* btn = lv_list_add_btn(device_list, NULL, net.deviceName(i));
        lv_obj_set_style_text_color(btn, net.deviceState(i) ? lv_color_white() : lv_color_hex(0x666666), 0);
        lv_obj_set_user_data(btn, (void*)(intptr_t)i);
        lv_obj_add_event_cb(btn, on_device_btn_click, LV_EVENT_CLICKED, NULL);
        lv_obj_add_event_cb(btn, on_device_btn_longpress, LV_EVENT_LONG_PRESSED, NULL);
        lv_group_t* g = lv_group_get_default(); if (g) lv_group_add_obj(g, btn);
    }
    lv_obj_t* exit_btn = lv_list_add_btn(device_list, NULL, "< Exit");
    lv_obj_set_style_text_color(exit_btn, lv_color_hex(0x888888), 0);
    lv_obj_set_user_data(exit_btn, (void*)(intptr_t)(-1));
    lv_obj_add_event_cb(exit_btn, on_device_btn_click, LV_EVENT_CLICKED, NULL);
    lv_group_t* g = lv_group_get_default(); if (g) lv_group_add_obj(g, exit_btn);
}

// ==================== 外部状态接口 ====================
void lv_ui_set_brightness(uint8_t v) { g_brightness = v; display.setBrightness(v); }
uint8_t lv_ui_get_brightness() { return g_brightness; }
void lv_ui_set_screensaver_bg_color(uint16_t c) { g_bgColor = c; }
void lv_ui_set_accent_color(uint16_t c) {
    g_accentColor = c;
    for (int i = 0; i < 8; i++) {
        if (COLOR_VALS[i] == c) { g_colorIndex = i; return; }
    }
    g_colorIndex = 0;
}
uint16_t lv_ui_get_accent_color() { return g_accentColor; }
void lv_ui_set_encoder_reversed(bool v) { g_encoderReversed = v; }
bool lv_ui_get_encoder_reversed() { return g_encoderReversed; }
void lv_ui_set_factory_reset_callback(FactoryResetCallback cb) { g_factoryResetCb = cb; }

void lv_ui_set_alarm(bool active) {
    if (!screensaver_scr) return;
    if (!active || !isScreensaver) {
        lv_obj_set_style_bg_color(screensaver_scr, lv_color_black(), 0);
        return;
    }
    unsigned long phase = (millis() / 300) % 2;
    lv_obj_set_style_bg_color(screensaver_scr, phase ? lv_color_hex(0xF800) : lv_color_black(), 0);
}

void lv_ui_show_toast(const char* msg, uint32_t durationMs) {
    strncpy(g_toastMsg, msg, sizeof(g_toastMsg)-1); g_toastMsg[sizeof(g_toastMsg)-1] = '\0';
    g_toastEnd = millis() + durationMs;
    if (bottom_bar) lv_label_set_text(bottom_bar, g_toastMsg);
}

void lv_ui_auto_screensaver_check(uint32_t now, uint32_t timeoutMs) {
    if (!isScreensaver && (now - g_lastActivity >= timeoutMs)) lv_ui_show_screensaver();
}

bool lv_ui_is_screensaver() { return isScreensaver; }

// ==================== 编码器调节模式 ====================
bool lv_ui_is_adjusting() { return g_adjTarget != ADJUST_NONE; }

void lv_ui_encoder_step(int diff) {
    if (g_adjTarget == ADJUST_BRIGHTNESS) {
        int v = (int)g_brightness + diff * 5;
        if (v < 0) v = 0; if (v > 100) v = 100;
        g_brightness = (uint8_t)v;
        display.setBrightness(g_brightness);
    } else if (g_adjTarget == ADJUST_ACCENT) {
        g_colorIndex = (g_colorIndex + diff + 8) % 8;
        g_accentColor = COLOR_VALS[g_colorIndex];
    }
    lv_ui_update_status();
}

// ==================== 屏保图片刷新 ====================
void lv_ui_refresh_screensaver_image() {
    if (!screensaver_img) return;
    screensaver_has_img = load_screensaver_image();
    if (screensaver_has_img && screensaver_img_dsc)
        lv_img_set_src(screensaver_img, screensaver_img_dsc);
}
