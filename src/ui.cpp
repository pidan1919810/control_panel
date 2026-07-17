#include "ui.h"
#include "network.h"
#include "config.h"

static const uint16_t COLORS[] = {TFT_BLACK,0x001F,0xF800,0x07E0,0x07FF,0xF81F,0xFFE0,0xFFFF};
static const char* CNAMES[] = {"Black","Navy","Red","Green","Yellow","Magenta","Cyan","White"};

PageManager::PageManager(Display& d) : disp(d), topBar(d), bottomBar(d), view(VIEW_SCREENSAVER) {
    timeStr[0] = '\0'; animSelY = 0; animSetY = 0; colorIndex = 0;
}

void PageManager::init() {
    disp.clear();
    disp.drawCenteredText("Control Panel", 10, 2, accentColor);
    disp.drawCenteredText("Starting...", 56, 2, CLR_DIM);
    disp.endFrame();
    delay(800);
}

void PageManager::setTime(const char* t) { strncpy(timeStr, t, 5); timeStr[5] = '\0'; }

void PageManager::setScreensaverBgColor(uint16_t c) {
    screensaverBgColor = c;
    for (int i = 0; i < 8; i++) { if (COLORS[i] == c) { colorIndex = i; break; } }
}

void PageManager::setAccentColor(uint16_t c) {
    accentColor = c;
    forceRender();
}

void PageManager::setBrightness(uint8_t v) { brightness = v; disp.setBrightness(v); }
void PageManager::setEncoderReversed(bool v) { encoderReversed = v; }
void PageManager::showToast(const char* msg, uint16_t color, uint32_t durationMs) {
    strncpy(toastMsg, msg, sizeof(toastMsg) - 1);
    toastMsg[sizeof(toastMsg) - 1] = '\0';
    toastColor = color;
    toastEnd = millis() + durationMs;
    forceRender();
}

void PageManager::goToScreensaver() { view = VIEW_SCREENSAVER; adjMode = false; lightDevIdx = -1; forceRender(); }
void PageManager::forceRender() { lastRender = 0; }
bool PageManager::shouldAutoScreensaver(uint32_t now, uint32_t timeoutMs) const {
    return !isScreensaver() && (now - lastActivity >= timeoutMs);
}

int PageManager::dashboardItemCount() const { return net.deviceCount() + 1; }
int PageManager::visibleStart() {
    int total = dashboardItemCount();
    int maxOff = (total > 4) ? total - 4 : 0;
    if (scrollOffset < 0) scrollOffset = 0;
    if (scrollOffset > maxOff) scrollOffset = maxOff;
    return scrollOffset;
}

// ==================== 交互 ====================
void PageManager::onRotate(bool cw) {
    lastActivity = millis();
    if (encoderReversed) cw = !cw;
    if (view == VIEW_SCREENSAVER) {
        view = VIEW_DASHBOARD;
        selDev = 0;
        scrollOffset = 0;
        // 不 return，继续走下方的仪表盘旋转逻辑
    }

    if (view == VIEW_DASHBOARD) {
        int total = dashboardItemCount();
        if (cw) selDev = (selDev + 1) % total;
        else selDev = (selDev - 1 + total) % total;
        int vis = visibleStart();
        if (selDev < vis) scrollOffset = selDev;
        else if (selDev >= vis + 4) scrollOffset = selDev - 3;
        forceRender(); return;
    }

    if (view == VIEW_LIGHT_ADJUST) {
        if (adjMode) {
            int idx = lightDevIdx;
            if (idx < 0) return;
            if (setSel == LIGHT_BRIGHTNESS) {
                uint8_t cur = net.deviceBrightness(idx);
                int step = 8;
                int nv = cw ? min(255, cur + step) : (cur < step ? 0 : cur - step);
                net.setLightBrightness(idx, (uint8_t)nv);
            } else if (setSel == LIGHT_COLOR_TEMP) {
                uint16_t cur = net.deviceColorTemp(idx);
                int step = 15;
                uint16_t nv = cw ? min(500, cur + step) : (cur < step + 153 ? 153 : cur - step);
                net.setLightColorTemp(idx, nv);
            } else if (setSel == LIGHT_RGB) {
                const uint8_t* rgb = net.deviceRGB(idx);
                uint8_t r = rgb[0], g = rgb[1], bb = rgb[2];
                int step = 8;
                if (colorIndex == 0) {
                    int nv = cw ? min(255, r + step) : (r < step ? 0 : r - step);
                    net.setLightRGB(idx, (uint8_t)nv, g, bb);
                } else if (colorIndex == 1) {
                    int nv = cw ? min(255, g + step) : (g < step ? 0 : g - step);
                    net.setLightRGB(idx, r, (uint8_t)nv, bb);
                } else {
                    int nv = cw ? min(255, bb + step) : (bb < step ? 0 : bb - step);
                    net.setLightRGB(idx, r, g, (uint8_t)nv);
                }
            }
        } else {
            if (cw) setSel = (setSel + 1) % LIGHT_COUNT;
            else setSel = (setSel - 1 + LIGHT_COUNT) % LIGHT_COUNT;
        }
        forceRender(); return;
    }

    if (view == VIEW_SETTINGS) {
        if (adjMode) {
            if (setSel == SET_FACTORY) {
                adjMode = false;
                forceRender(); return;
            }
            if (setSel == SET_BRIGHTNESS) {
                if (cw) brightness = min(100, brightness + BRIGHTNESS_STEP);
                else brightness = (brightness < BRIGHTNESS_STEP) ? 0 : brightness - BRIGHTNESS_STEP;
                disp.setBrightness(brightness);
            } else if (setSel == SET_ACCENT) {
                if (cw) colorIndex = (colorIndex + 1) % 8;
                else colorIndex = (colorIndex - 1 + 8) % 8;
                accentColor = COLORS[colorIndex];
            }
        } else {
            if (cw) setSel = (setSel + 1) % SET_COUNT;
            else setSel = (setSel - 1 + SET_COUNT) % SET_COUNT;
            // 自动滚动使选中项保持在可见窗口内
            if (setSel < setScrollOffset) {
                setScrollOffset = setSel;
            } else if (setSel >= setScrollOffset + SET_VISIBLE) {
                setScrollOffset = setSel - SET_VISIBLE + 1;
            }
        }
        forceRender(); return;
    }
}

void PageManager::onClick() {
    lastActivity = millis();
    if (view == VIEW_SCREENSAVER) { view = VIEW_DASHBOARD; selDev = 0; scrollOffset = 0; forceRender(); return; }
    if (view == VIEW_DASHBOARD) {
        int total = dashboardItemCount();
        if (selDev >= total - 1) { view = VIEW_SCREENSAVER; forceRender(); return; }
        // 如果是灯则进入调节页，否则直接开关
        if (net.deviceType(selDev) == DEVICE_LIGHT) {
            lightDevIdx = selDev;
            view = VIEW_LIGHT_ADJUST;
            setSel = LIGHT_BRIGHTNESS;
            adjMode = false;
            colorIndex = 0;
            forceRender(); return;
        }
        net.toggleDevice(selDev);
        pulseCounter = 8; pulseDevice = selDev;
        showToast(net.deviceState(selDev) ? "ON" : "OFF", net.deviceState(selDev) ? CLR_STATUS_ON : TFT_YELLOW, 1500);
        forceRender(); return;
    }
    if (view == VIEW_LIGHT_ADJUST) {
        if (adjMode) {
            adjMode = false;
            forceRender(); return;
        }
        if (setSel == LIGHT_BACK) {
            view = VIEW_DASHBOARD;
            lightDevIdx = -1;
            forceRender(); return;
        }
        if (setSel == LIGHT_RGB) {
            adjMode = true;
            colorIndex = 0;
            forceRender(); return;
        }
        adjMode = true;
        forceRender(); return;
    }
    if (view == VIEW_SETTINGS) {
        if (adjMode) {
            // 在 Factory Reset 确认模式中再次单击才执行
            if (setSel == SET_FACTORY) {
                if (factoryResetCb) factoryResetCb();
                return;
            }
            adjMode = false; forceRender(); return;
        }
        if (setSel == SET_BACK) { view = VIEW_SCREENSAVER; forceRender(); return; }
        if (setSel == SET_ACCENT || setSel == SET_BRIGHTNESS) { adjMode = true; forceRender(); return; }
        if (setSel == SET_FACTORY) { adjMode = true; forceRender(); return; }
        if (setSel == SET_REVERSE) { encoderReversed = !encoderReversed; if (encRevCb) encRevCb(encoderReversed); forceRender(); return; }
    }
}

void PageManager::onLongPress() {
    lastActivity = millis();
    if (view == VIEW_LIGHT_ADJUST) {
        view = VIEW_DASHBOARD;
        adjMode = false;
        lightDevIdx = -1;
    } else if (view == VIEW_SETTINGS) {
        adjMode = false;
        view = VIEW_SCREENSAVER;
    } else if (view == VIEW_SCREENSAVER) {
        // 屏保长按 → 唤醒到仪表盘
        view = VIEW_DASHBOARD;
        selDev = 0;
        scrollOffset = 0;
        adjMode = false;
    } else {
        // VIEW_DASHBOARD → 设置（设置的唯一入口）
        view = VIEW_SETTINGS;
        setSel = 0;
        setScrollOffset = 0;
        adjMode = false;
    }
    forceRender();
}

// ==================== 主渲染 ====================
void PageManager::render(float temp, float humid) {
    uint32_t now = millis();
    if (now - lastRender < FRAME_MIN_INTERVAL_MS && lastRender != 0) return;
    lastRender = now;

    if (view == VIEW_DASHBOARD) {
        static int prv = -1;
        int cv = visibleStart();
        float ty = (selDev - cv) * 22.0f;
        if (prv == -1) { animSelY = ty; prv = cv; }
        else if (cv != prv) { animSelY += (prv - cv) * 22.0f; prv = cv; }
        float d = ty - animSelY;
        if (fabs(d) > ANIM_SNAP_THRESHOLD) animSelY += d * ANIM_EASING; else animSelY = ty;
        if (pulseCounter > 0) pulseCounter--;
    }
    if (view == VIEW_SETTINGS) {
        float ty = (setSel - setScrollOffset) * 20.0f;
        float d = ty - animSetY;
        if (fabs(d) > ANIM_SNAP_THRESHOLD) animSetY += d * ANIM_EASING; else animSetY = ty;
    }

    disp.beginFrame();
    if (view == VIEW_SCREENSAVER) renderScreensaver(temp, humid);
    else if (view == VIEW_DASHBOARD) renderDashboard(temp, humid);
    else if (view == VIEW_LIGHT_ADJUST) renderLightAdjust(temp, humid);
    else renderSettings();
    disp.endFrame();
}

// ==================== 屏保 ====================
void PageManager::renderScreensaver(float temp, float humid) {
    (void)temp; (void)humid;
    uint16_t bg = CLR_SURFACE;

    // 闹钟闪烁：交替切换亮色/暗色背景
    if (alarmActive) {
        unsigned long phase = (millis() / 300) % 2;  // 300ms 切换一次
        bg = (phase == 0) ? CLR_ALERT : TFT_BLACK;
    }

    disp.fill(bg);
    auto& s = disp.getSprite();

    // 大时间 — 垂直居中
    if (timeStr[0]) {
        s.setTextFont(7);
        s.setTextColor(CLR_TEXT, bg);
        int16_t tw = s.textWidth(timeStr);
        s.drawString(timeStr, (SCR_W - tw) / 2, 36);
    } else {
        s.setTextFont(2);
        s.setTextColor(CLR_DIM, bg);
        s.drawString("Syncing...", 48, 56);
    }
}

// ==================== 仪表盘 ====================
void PageManager::renderDashboard(float temp, float humid) {
    auto& s = disp.getSprite();

    // 顶栏
    if (timeStr[0]) {
        topBar.drawWithStatus(timeStr, net.isWiFiConnected(), net.isMqttConnected());
    } else {
        topBar.drawWithStatus("Dashboard", net.isWiFiConnected(), net.isMqttConnected());
    }

    int total = dashboardItemCount();
    int start = visibleStart();
    int vc = min(4, total - start);

    for (int ri = 0; ri < vc; ri++) {
        int idx = start + ri, ry = 14 + ri * ROW_H;
        bool sel = (idx == selDev), exit = (idx == total - 1);

        // 行间分隔线
        if (ri > 0) s.drawFastHLine(PAD_X, ry, SCR_W - PAD_X * 2, CLR_DIVIDER);

        if (exit) {
            SelectionRow::draw(s, ry, SCR_W, "< Exit", "",
                               sel, false, accentColor,
                               CLR_TEXT, CLR_SURFACE, CLR_CARD, CLR_MUTED, 126);
        } else {
            char val[8];
            bool st = net.deviceState(idx);
            bool pp = (pulseCounter > 0 && pulseDevice == idx && (pulseCounter % 2));
            snprintf(val, sizeof(val), st ? "ON" : "OFF");
            uint16_t valColor = st ? (pp ? CLR_TEXT : CLR_STATUS_ON) : CLR_STATUS_OFF;

            val[0] = '\0';  // 临时清空，自行绘制状态值
            SelectionRow::draw(s, ry, SCR_W, net.deviceName(idx), "",
                               sel, false, accentColor,
                               CLR_TEXT, CLR_SURFACE, CLR_CARD, CLR_MUTED, 126);

            // 单独绘制 ON/OFF 状态（颜色动态变化）
            snprintf(val, sizeof(val), st ? "ON" : "OFF");
            uint16_t rowBg = sel ? CLR_CARD : CLR_SURFACE;
            s.setTextFont(1);
            s.setTextColor(valColor, rowBg);
            s.drawString(val, 126, ry + 4);
        }
    }

    // 底栏
    drawAppBottom(temp, humid);
}

// ==================== 灯光调节页 ====================
void PageManager::renderLightAdjust(float temp, float humid) {
    auto& s = disp.getSprite();
    int idx = lightDevIdx;
    if (idx < 0) { renderDashboard(0, 0); return; }

    uint16_t bg = CLR_SURFACE;
    disp.fill(bg);

    // 顶栏
    topBar.drawFull(net.deviceName(idx), "LIGHT", TFT_YELLOW, net.isWiFiConnected());

    const char* labels[LIGHT_COUNT] = {"Brightness","Color Temp","RGB","< Back"};
    uint8_t vals[3] = {0};
    vals[0] = net.deviceBrightness(idx);
    vals[1] = net.deviceColorTemp(idx) / 2;
    const uint8_t* rgb = net.deviceRGB(idx);

    for (int i = 0; i < LIGHT_COUNT; i++) {
        int y = 16 + i * 22;
        bool sel = (i == setSel);

        char val[28] = "";
        if (i == LIGHT_BRIGHTNESS) {
            int pct = vals[0] * 100 / 255;
            if (adjMode && sel) snprintf(val, sizeof(val), ">> %d%% <<", pct);
            else snprintf(val, sizeof(val), "%d%%", pct);
            // 迷你进度条
            disp.drawMiniProgressBar(68, y + 4, 40, pct, accentColor, CLR_DIVIDER);
        } else if (i == LIGHT_COLOR_TEMP) {
            uint16_t ct = net.deviceColorTemp(idx);
            const char* label;
            if (ct < 250) label = "Cool";
            else if (ct < 400) label = "Neutral";
            else label = "Warm";
            if (adjMode && sel) snprintf(val, sizeof(val), ">> %s <<", label);
            else snprintf(val, sizeof(val), "%s", label);
        } else if (i == LIGHT_RGB) {
            if (adjMode && sel) {
                const char* ch = (colorIndex == 0) ? "R" : (colorIndex == 1) ? "G" : "B";
                uint8_t cv = (colorIndex == 0) ? rgb[0] : (colorIndex == 1) ? rgb[1] : rgb[2];
                snprintf(val, sizeof(val), ">> %s:%d <<", ch, cv);
            } else {
                snprintf(val, sizeof(val), "R:%d G:%d B:%d", rgb[0], rgb[1], rgb[2]);
            }
        }

        // 使用 SelectionRow 绘制行背景和标签
        SelectionRow::draw(s, y, SCR_W, labels[i], val,
                           sel, adjMode, accentColor,
                           CLR_TEXT, bg, CLR_CARD, CLR_MUTED, 110);
    }

    // RGB 颜色预览块（缩小到 12x12）
    int py = 16 + LIGHT_RGB * 22;
    if (setSel == LIGHT_RGB && !adjMode) {
        uint16_t col = s.color565(rgb[0], rgb[1], rgb[2]);
        s.fillRoundRect(SCR_W - 16, py + 4, 12, 12, 2, col);
        s.drawRoundRect(SCR_W - 16, py + 4, 12, 12, 2, CLR_TEXT);
    } else if (adjMode && setSel == LIGHT_RGB) {
        uint16_t col;
        if (colorIndex == 0) col = s.color565(rgb[0], 0, 0);
        else if (colorIndex == 1) col = s.color565(0, rgb[1], 0);
        else col = s.color565(0, 0, rgb[2]);
        s.fillRoundRect(SCR_W - 16, py + 4, 12, 12, 2, col);
        s.drawRoundRect(SCR_W - 16, py + 4, 12, 12, 2, CLR_TEXT);
    }

    drawAppBottom(temp, humid);
}

// ==================== 设置页 ====================
void PageManager::renderSettings() {
    auto& s = disp.getSprite();
    uint16_t bg = CLR_SURFACE;
    disp.fill(bg);

    // 顶栏
    topBar.draw(adjMode ? "Adjust (click=ok)" : "Settings");

    const char* labels[SET_COUNT] = {"Brightness","WiFi","MQTT","Accent","Reverse","Factory Reset","< Back"};
    const int rowW = SCR_W - 3;  // 留出滚动条空间

    // 只渲染可见窗口内的项
    int start = setScrollOffset;
    int end   = min(SET_COUNT, start + SET_VISIBLE);

    for (int i = start; i < end; i++) {
        int y = TOP_BAR_H + 4 + (i - start) * SET_ROW_H;
        bool sel = (i == setSel);

        char val[24] = "";
        if (i == SET_BRIGHTNESS) {
            snprintf(val, sizeof(val), adjMode && sel ? ">> %d%% <<" : "%d%%", brightness);
        } else if (i == SET_WIFI) {
            snprintf(val, sizeof(val), net.isWiFiConnected() ? "OK" : "--");
        } else if (i == SET_MQTT) {
            snprintf(val, sizeof(val), net.isMqttConnected() ? "OK" : "--");
        } else if (i == SET_ACCENT) {
            if (adjMode && sel) snprintf(val, sizeof(val), "%s", CNAMES[colorIndex]);
            else snprintf(val, sizeof(val), "set");
        } else if (i == SET_REVERSE) {
            snprintf(val, sizeof(val), encoderReversed ? "YES" : "no");
        } else if (i == SET_FACTORY) {
            if (adjMode && sel) snprintf(val, sizeof(val), ">> Confirm? <<");
            else snprintf(val, sizeof(val), "reset");
        }

        SelectionRow::draw(s, y, rowW, labels[i], val,
                           sel, adjMode, accentColor,
                           CLR_TEXT, bg, CLR_CARD, CLR_MUTED, 93);
    }

    // 颜色预览（只在选中 Accent 项且在可见窗口内时）
    if (adjMode && setSel == SET_ACCENT &&
        setSel >= start && setSel < end) {
        int py = TOP_BAR_H + 4 + (setSel - start) * SET_ROW_H;
        s.fillRoundRect(SCR_W - 30, py + 1, 24, 12, 3, COLORS[colorIndex]);
        s.drawRoundRect(SCR_W - 30, py + 1, 24, 12, 3, CLR_TEXT);
    }

    // ==== 滚动条 ====
    ScrollBar::draw(s, SCR_W - 3, TOP_BAR_H + 4,
                    SET_VISIBLE * SET_ROW_H - 4,
                    SET_COUNT, SET_VISIBLE, setScrollOffset,
                    CLR_DIVIDER, accentColor);
}

// ==================== 底栏 ====================

// 应用页底栏：温湿度 + 设备状态灯（带 Toast 支持）
void PageManager::drawAppBottom(float temp, float humid) {
    if (millis() < toastEnd && toastMsg[0]) {
        bottomBar.drawToast(toastMsg, toastColor);
    } else {
        bottomBar.draw(temp, humid, net.deviceCount(),
                       [](int i) { return net.deviceState(i); });
    }
}
