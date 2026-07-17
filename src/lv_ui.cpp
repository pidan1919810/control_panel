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

// 从 LittleFS 加载 BMP 到内存，创建 lv_img_dsc_t
static bool load_screensaver_image() {
    if (!imgMgr.hasImage()) return false;

    File f = LittleFS.open(imgMgr.getCurrentImagePath(), "r");
    if (!f) return false;

    size_t fsize = f.size();
    if (fsize < 54 || fsize > 70000) { f.close(); return false; }  // BMP header min + size check

    // 释放旧缓冲
    if (screensaver_img_buf) { free(screensaver_img_buf); screensaver_img_buf = nullptr; }
    if (screensaver_img_dsc) { free(screensaver_img_dsc); screensaver_img_dsc = nullptr; }

    screensaver_img_buf = (uint8_t*)malloc(fsize);
    if (!screensaver_img_buf) { f.close(); return false; }

    f.read(screensaver_img_buf, fsize);
    f.close();

    screensaver_img_dsc = (lv_img_dsc_t*)malloc(sizeof(lv_img_dsc_t));
    if (!screensaver_img_dsc) { free(screensaver_img_buf); screensaver_img_buf = nullptr; return false; }

    screensaver_img_dsc->header.always_zero = 0;
    screensaver_img_dsc->header.w = 160;
    screensaver_img_dsc->header.h = 128;
    screensaver_img_dsc->header.cf = LV_IMG_CF_RAW;
    screensaver_img_dsc->data_size = fsize;
    screensaver_img_dsc->data = screensaver_img_buf;

    return true;
}

// ==================== 仪表盘控件 ====================
static lv_obj_t* device_list = nullptr;
static lv_obj_t* status_bar = nullptr;

// ==================== 灯光调节控件 ====================
static lv_obj_t* brightness_slider = nullptr;
static lv_obj_t* temp_slider = nullptr;
static lv_obj_t* rgb_label = nullptr;
static lv_obj_t* back_btn_light = nullptr;
static int light_device_idx = -1;
static int rgb_channel = 0;  // 0=R, 1=G, 2=B

// ==================== 设置页控件 ====================
#define SETTINGS_COUNT 8
static lv_obj_t* settings_btns[SETTINGS_COUNT] = {nullptr};
static lv_obj_t* settings_vals[SETTINGS_COUNT] = {nullptr};

// ==================== 状态标志 ====================
static bool isScreensaver = true;
static uint32_t lastActivityTime = 0;

// ============================================================
// 屏保页
// ============================================================
static void create_screensaver() {
    screensaver_scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(screensaver_scr, lv_color_hex(0x18E3), 0);

    // 背景图片（从 LittleFS 加载到内存）
    screensaver_img = lv_img_create(screensaver_scr);
    screensaver_has_img = load_screensaver_image();
    if (screensaver_has_img && screensaver_img_dsc) {
        lv_img_set_src(screensaver_img, screensaver_img_dsc);
    }
    lv_obj_center(screensaver_img);

    // 时钟标签（叠加在图片上层，默认字体）
    clock_label = lv_label_create(screensaver_scr);
    lv_label_set_text(clock_label, "--:--");
    lv_obj_set_style_text_color(clock_label, lv_color_hex(0xE73C), 0);
    lv_obj_set_style_text_color(clock_label, lv_color_hex(0xE73C), 0);
    lv_obj_set_style_text_opa(clock_label, LV_OPA_80, 0);
    lv_obj_align(clock_label, LV_ALIGN_CENTER, 0, -10);

    // 提示
    lv_obj_t* hint = lv_label_create(screensaver_scr);
    lv_label_set_text(hint, "Rotate or click");
    lv_obj_set_style_text_color(hint, lv_color_hex(0x8410), 0);
    lv_obj_align(hint, LV_ALIGN_BOTTOM_MID, 0, -8);
}

// ============================================================
// 仪表盘页
// ============================================================
static void create_dashboard() {
    dashboard_scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(dashboard_scr, lv_color_hex(0x18E3), 0);

    // 顶栏标题 + 天气
    lv_obj_t* title = lv_label_create(dashboard_scr);
    lv_label_set_text(title, "Devices");
    lv_obj_set_style_text_color(title, lv_color_hex(0xE73C), 0);
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, 8, 4);

    // 天气简况（右侧）
    lv_obj_t* weather_lbl = lv_label_create(dashboard_scr);
    if (weather.isReady()) {
        char wbuf[24];
        snprintf(wbuf, sizeof(wbuf), "%s %.0fC", weather.getIconChar(), weather.getData().temperature);
        lv_label_set_text(weather_lbl, wbuf);
    } else {
        lv_label_set_text(weather_lbl, "");
    }
    lv_obj_set_style_text_color(weather_lbl, lv_color_hex(0xFD20), 0);
    lv_obj_align(weather_lbl, LV_ALIGN_TOP_RIGHT, -4, 4);

    // 设备列表
    device_list = lv_list_create(dashboard_scr);
    lv_obj_set_size(device_list, 152, 96);
    lv_obj_align(device_list, LV_ALIGN_TOP_MID, 0, 22);
    lv_obj_set_style_border_width(device_list, 0, 0);
    lv_obj_set_style_bg_color(device_list, lv_color_hex(0x2104), 0);
    lv_obj_set_style_pad_all(device_list, 0, 0);

    // 占位
    lv_obj_t* ph = lv_list_add_btn(device_list, NULL, "Connecting...");
    lv_obj_set_style_text_color(ph, lv_color_hex(0x8410), 0);

    // 底栏状态
    status_bar = lv_label_create(dashboard_scr);
    lv_label_set_text(status_bar, "W-- M-- H--");
    lv_obj_set_style_text_color(status_bar, lv_color_hex(0x8410), 0);
    lv_obj_align(status_bar, LV_ALIGN_BOTTOM_LEFT, 4, -2);
}

// ============================================================
// 灯光调节页
// ============================================================
static void create_light_adjust() {
    light_scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(light_scr, lv_color_hex(0x18E3), 0);

    // Brightness slider
    lv_obj_t* lbl_bright = lv_label_create(light_scr);
    lv_label_set_text(lbl_bright, "Bright");
    lv_obj_set_style_text_color(lbl_bright, lv_color_hex(0xE73C), 0);
    lv_obj_align(lbl_bright, LV_ALIGN_TOP_LEFT, 4, 4);

    brightness_slider = lv_slider_create(light_scr);
    lv_obj_set_size(brightness_slider, 100, 12);
    lv_slider_set_range(brightness_slider, 0, 255);
    lv_slider_set_value(brightness_slider, 255, LV_ANIM_OFF);
    lv_obj_align(brightness_slider, LV_ALIGN_TOP_LEFT, 4, 22);

    // Color Temp slider
    lv_obj_t* lbl_temp = lv_label_create(light_scr);
    lv_label_set_text(lbl_temp, "Temp");
    lv_obj_set_style_text_color(lbl_temp, lv_color_hex(0xE73C), 0);
    lv_obj_align(lbl_temp, LV_ALIGN_TOP_LEFT, 4, 44);

    temp_slider = lv_slider_create(light_scr);
    lv_obj_set_size(temp_slider, 100, 12);
    lv_slider_set_range(temp_slider, 153, 500);
    lv_slider_set_value(temp_slider, 366, LV_ANIM_OFF);
    lv_obj_align(temp_slider, LV_ALIGN_TOP_LEFT, 4, 62);

    // RGB label (click to cycle R/G/B)
    lv_obj_t* lbl_rgb = lv_label_create(light_scr);
    lv_label_set_text(lbl_rgb, "RGB");
    lv_obj_set_style_text_color(lbl_rgb, lv_color_hex(0xE73C), 0);
    lv_obj_align(lbl_rgb, LV_ALIGN_TOP_LEFT, 4, 84);

    rgb_label = lv_label_create(light_scr);
    lv_label_set_text(rgb_label, "R:255 G:255 B:255");
    lv_obj_set_style_text_color(rgb_label, lv_color_hex(0x8410), 0);
    lv_obj_align(rgb_label, LV_ALIGN_TOP_LEFT, 44, 84);

    // Back button
    back_btn_light = lv_btn_create(light_scr);
    lv_obj_set_size(back_btn_light, 60, 20);
    lv_obj_align(back_btn_light, LV_ALIGN_BOTTOM_MID, 0, -4);
    lv_obj_t* back_lbl = lv_label_create(back_btn_light);
    lv_label_set_text(back_lbl, "< Back");
    lv_obj_center(back_lbl);

    // 全部加入默认 group
    lv_group_t* g = lv_group_get_default();
    if (!g) { g = lv_group_create(); lv_group_set_default(g); }
    lv_group_add_obj(g, brightness_slider);
    lv_group_add_obj(g, temp_slider);
    lv_group_add_obj(g, rgb_label);
    lv_group_add_obj(g, back_btn_light);
}

// ============================================================
// 设置页
// ============================================================
static void create_settings() {
    settings_scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(settings_scr, lv_color_hex(0x18E3), 0);

    const char* labels[SETTINGS_COUNT] = {
        "Brightness", "WiFi", "MQTT", "Accent", "Reverse", "Upload Img", "Factory", "< Back"
    };

    for (int i = 0; i < SETTINGS_COUNT; i++) {
        lv_obj_t* row = lv_obj_create(settings_scr);
        lv_obj_set_size(row, 152, 16);
        lv_obj_set_pos(row, 4, 4 + i * 17);
        lv_obj_set_style_border_width(row, 1, 0);
        lv_obj_set_style_border_color(row, lv_color_hex(0x3186), 0);
        lv_obj_set_style_bg_color(row, lv_color_hex(0x2104), 0);
        lv_obj_set_style_pad_all(row, 2, 0);
        lv_obj_set_style_radius(row, 2, 0);

        // Label
        lv_obj_t* lbl = lv_label_create(row);
        lv_label_set_text(lbl, labels[i]);
        lv_obj_set_style_text_color(lbl, lv_color_hex(0xE73C), 0);
        lv_obj_align(lbl, LV_ALIGN_LEFT_MID, 4, 0);

        // Value
        lv_obj_t* val = lv_label_create(row);
        lv_label_set_text(val, "");
        lv_obj_set_style_text_color(val, lv_color_hex(0x8410), 0);
        lv_obj_align(val, LV_ALIGN_RIGHT_MID, -4, 0);

        settings_btns[i] = row;
        settings_vals[i] = val;

        // Add to group
        lv_group_t* g = lv_group_get_default();
        if (!g) { g = lv_group_create(); lv_group_set_default(g); }
        lv_group_add_obj(g, row);
    }
}

// ============================================================
// 创建所有页面
// ============================================================
void lv_ui_init() {
    create_screensaver();
    create_dashboard();
    create_light_adjust();
    create_settings();
    lv_ui_show_screensaver();
    Serial.println("[LVGL] All screens created");
}

// ============================================================
// 屏幕切换
// ============================================================
void lv_ui_show_screensaver() {
    if (screensaver_scr) {
        lv_scr_load(screensaver_scr);
        isScreensaver = true;
    }
}

void lv_ui_show_dashboard() {
    if (dashboard_scr) {
        lv_scr_load(dashboard_scr);
        isScreensaver = false;
        lastActivityTime = millis();
    }
}

void lv_ui_show_light_adjust(int deviceIdx) {
    if (!light_scr) return;
    light_device_idx = deviceIdx;
    rgb_channel = 0;

    // 从 network 拉取当前值
    if (deviceIdx >= 0 && deviceIdx < net.deviceCount()) {
        lv_slider_set_value(brightness_slider, net.deviceBrightness(deviceIdx), LV_ANIM_OFF);
        lv_slider_set_value(temp_slider, net.deviceColorTemp(deviceIdx), LV_ANIM_OFF);
        const uint8_t* rgb = net.deviceRGB(deviceIdx);
        char rgb_str[24];
        snprintf(rgb_str, sizeof(rgb_str), "R:%d G:%d B:%d", rgb[0], rgb[1], rgb[2]);
        lv_label_set_text(rgb_label, rgb_str);
    }

    lv_scr_load(light_scr);
    isScreensaver = false;
}

void lv_ui_show_settings() {
    if (settings_scr) {
        lv_scr_load(settings_scr);
        isScreensaver = false;
        lastActivityTime = millis();
    }
}

// ============================================================
// 数据更新
// ============================================================
void lv_ui_update_time(const char* timeStr) {
    if (clock_label) {
        lv_label_set_text(clock_label, timeStr);
    }
}

void lv_ui_update_status() {
    if (status_bar) {
        char buf[24];
        snprintf(buf, sizeof(buf), "W%s M%s H%s",
            net.isWiFiConnected() ? "OK" : "--",
            net.isMqttConnected() ? "OK" : "--",
            net.isHAConnected() ? "OK" : "--");
        lv_label_set_text(status_bar, buf);
    }

    // 更新仪表盘天气
    lv_obj_t* child = lv_obj_get_child(dashboard_scr, 1);
    if (child && weather.isReady()) {
        char wbuf[24];
        snprintf(wbuf, sizeof(wbuf), "%s %.0fC", weather.getIconChar(), weather.getData().temperature);
        lv_label_set_text(child, wbuf);
    }

    // 更新设置页值
    if (settings_vals[0]) {
        // Brightness %
        char buf[8];
        snprintf(buf, sizeof(buf), "%d%%", /* TODO: get from PM */ 80);
        lv_label_set_text(settings_vals[0], buf);
    }
    if (settings_vals[1]) lv_label_set_text(settings_vals[1], net.isWiFiConnected() ? "OK" : "--");
    if (settings_vals[2]) lv_label_set_text(settings_vals[2], net.isMqttConnected() ? "OK" : "--");
}

void lv_ui_rebuild_device_list() {
    // 清空旧列表
    lv_obj_clean(device_list);
    lv_obj_set_style_border_width(device_list, 0, 0);

    // 添加设备
    int count = net.deviceCount();
    for (int i = 0; i < count; i++) {
        lv_obj_t* btn = lv_list_add_btn(device_list, NULL, net.deviceName(i));
        lv_obj_set_style_text_color(btn, lv_color_hex(0xE73C), 0);
        lv_obj_set_user_data(btn, (void*)(intptr_t)i);
    }

    // 添加 Exit
    lv_obj_t* exit_btn = lv_list_add_btn(device_list, NULL, "< Exit");
    lv_obj_set_style_text_color(exit_btn, lv_color_hex(0x8410), 0);
}

bool lv_ui_is_screensaver() {
    return isScreensaver;
}
