#include "ui.h"
#include "network.h"

static const uint16_t COLORS[] = {TFT_BLACK,0x001F,0xF800,0x07E0,0xFFE0,0xF81F,0x07FF,0xFFFF};
static const char* CNAMES[] = {"Black","Navy","Red","Green","Yellow","Magenta","Cyan","White"};

PageManager::PageManager(Display& d) : disp(d), view(VIEW_SCREENSAVER) {
    timeStr[0] = '\0'; animSelY = 0; animSetY = 0; colorIndex = 0;
}

void PageManager::init() {
    disp.clear();
    disp.drawCenteredText("Control Panel", 10, 2, accentColor);
    disp.drawCenteredText("Starting...", 56, 2, TFT_DARKGREY);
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
void PageManager::goToScreensaver() { view = VIEW_SCREENSAVER; adjMode = false; forceRender(); }
void PageManager::forceRender() { lastRender = 0; }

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
    if (view == VIEW_SCREENSAVER) return;

    if (view == VIEW_DASHBOARD) {
        int total = dashboardItemCount();
        if (cw) selDev = (selDev + 1) % total;
        else selDev = (selDev - 1 + total) % total;
        int vis = visibleStart();
        if (selDev < vis) scrollOffset = selDev;
        else if (selDev >= vis + 4) scrollOffset = selDev - 3;
        forceRender(); return;
    }

    if (view == VIEW_SETTINGS) {
        if (adjMode) {
            if (setSel == SET_BRIGHTNESS) {
                if (cw) brightness = min(100, brightness + 5);
                else brightness = (brightness < 5) ? 0 : brightness - 5;
                disp.setBrightness(brightness);
            } else if (setSel == SET_ACCENT) {
                if (cw) colorIndex = (colorIndex + 1) % 8;
                else colorIndex = (colorIndex - 1 + 8) % 8;
                accentColor = COLORS[colorIndex];
            }
        } else {
            if (cw) setSel = (setSel + 1) % SET_COUNT;
            else setSel = (setSel - 1 + SET_COUNT) % SET_COUNT;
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
        net.toggleDevice(selDev);
        pulseCounter = 8; pulseDevice = selDev;
        forceRender(); return;
    }
    if (view == VIEW_SETTINGS) {
        if (adjMode) { adjMode = false; forceRender(); return; }
        if (setSel == SET_BACK) { view = VIEW_SCREENSAVER; forceRender(); return; }
        if (setSel == SET_ACCENT || setSel == SET_BRIGHTNESS) { adjMode = true; forceRender(); return; }
        if (setSel == SET_REVERSE) { encoderReversed = !encoderReversed; forceRender(); return; }
    }
}

void PageManager::onLongPress() {
    lastActivity = millis();
    if (view == VIEW_SETTINGS) { adjMode = false; view = VIEW_SCREENSAVER; }
    else { view = VIEW_SETTINGS; setSel = 0; adjMode = false; }
    forceRender();
}

// ==================== 主渲染 ====================
void PageManager::render(float temp, float humid) {
    uint32_t now = millis();
    if (now - lastRender < 80 && lastRender != 0) return;
    lastRender = now;

    if (view == VIEW_DASHBOARD) {
        static int prv = -1;
        int cv = visibleStart();
        float ty = (selDev - cv) * 24.0f;
        if (prv == -1) { animSelY = ty; prv = cv; }
        else if (cv != prv) { animSelY += (prv - cv) * 24.0f; prv = cv; }
        float d = ty - animSelY;
        if (fabs(d) > 0.3f) animSelY += d * 0.45f; else animSelY = ty;
        if (pulseCounter > 0) pulseCounter--;
    }
    if (view == VIEW_SETTINGS) {
        float ty = setSel * 22.0f;
        float d = ty - animSetY;
        if (fabs(d) > 0.3f) animSetY += d * 0.45f; else animSetY = ty;
    }

    disp.beginFrame();
    if (view == VIEW_SCREENSAVER) renderScreensaver(temp, humid);
    else if (view == VIEW_DASHBOARD) renderDashboard(temp, humid);
    else renderSettings();
    disp.endFrame();
}

// ==================== 屏保 ====================
void PageManager::renderScreensaver(float temp, float humid) {
    uint16_t bg = screensaverBgColor;
    disp.fill(bg);
    if (timeStr[0]) {
        disp.getSprite().setTextFont(7);
        disp.getSprite().setTextColor(TFT_WHITE, bg);
        int16_t tw = disp.getSprite().textWidth(timeStr);
        disp.getSprite().drawString(timeStr, (SCR_W - tw) / 2, 8);
    } else {
        disp.getSprite().setTextFont(2);
        disp.getSprite().setTextColor(TFT_DARKGREY, bg);
        disp.getSprite().drawString("Syncing...", 4, 24);
    }
    disp.getSprite().drawFastHLine(20, 56, SCR_W - 40, TFT_DARKGREY);
    char b[32];
    disp.getSprite().setTextFont(4);
    snprintf(b, sizeof(b), "%.1f C", temp);
    disp.getSprite().setTextColor(TFT_WHITE, bg);
    int16_t tw = disp.getSprite().textWidth(b);
    disp.getSprite().drawString(b, (SCR_W - tw) / 2, 62);
    disp.getSprite().setTextFont(2);
    snprintf(b, sizeof(b), "%.0f %%", humid);
    disp.getSprite().setTextColor(TFT_LIGHTGREY, bg);
    tw = disp.getSprite().textWidth(b);
    disp.getSprite().drawString(b, (SCR_W - tw) / 2, 88);
    uint16_t bar = (bg == TFT_BLACK) ? 0x2104 : (bg >> 1) & 0xF7BE;
    disp.getSprite().fillRect(0, SCR_H - 14, SCR_W, 14, bar);
    disp.getSprite().setTextFont(1);
    disp.getSprite().fillCircle(8, SCR_H - 7, 3, net.isWiFiConnected() ? TFT_GREEN : TFT_RED);
    disp.getSprite().drawString("WiFi", 14, SCR_H - 12);
    disp.getSprite().fillCircle(58, SCR_H - 7, 3, net.isMqttConnected() ? TFT_GREEN : TFT_RED);
    disp.getSprite().drawString("MQTT", 64, SCR_H - 12);
    disp.getSprite().drawString("Click>dev Hold>set", 90, SCR_H - 12);
}

// ==================== 仪表盘 ====================
void PageManager::renderDashboard(float temp, float humid) {
    auto& s = disp.getSprite();
    s.fillRect(0, 0, SCR_W, 14, TFT_NAVY);
    s.setTextFont(1); s.setTextColor(TFT_WHITE, TFT_NAVY);
    if (timeStr[0]) s.drawString(timeStr, 4, 2);
    s.fillCircle(132, 7, 3, net.isWiFiConnected() ? TFT_GREEN : TFT_RED);
    s.drawString("W", 138, 2);
    s.fillCircle(150, 7, 3, net.isMqttConnected() ? TFT_GREEN : TFT_RED);
    s.drawString("M", 154, 2);

    int total = dashboardItemCount();
    int start = visibleStart();
    int vc = min(4, total - start);

    for (int ri = 0; ri < vc; ri++) {
        int idx = start + ri, ry = 16 + ri * 24;
        bool sel = (idx == selDev), exit = (idx == total - 1);

        if (sel) {
            int ay = 16 + (int)animSelY;
            s.fillRoundRect(2, ay, SCR_W - 4, 22, 4, TFT_NAVY);
            s.drawRoundRect(2, ay, SCR_W - 4, 22, 4, accentColor);
        }
        uint16_t txtC = sel ? accentColor : TFT_WHITE;
        uint16_t bgC  = sel ? TFT_NAVY : screensaverBgColor;
        s.setTextFont(1); s.setTextColor(txtC, bgC);
        if (exit) s.drawString("< Exit", sel ? 10 : 8, ry + 4);
        else {
            s.drawString(net.deviceName(idx), sel ? 10 : 8, ry + 4);
            bool st = net.deviceState(idx);
            bool pp = (pulseCounter > 0 && pulseDevice == idx && (pulseCounter % 2));
            s.setTextColor(st ? (pp ? TFT_WHITE : TFT_GREEN) : TFT_DARKGREY, bgC);
            s.drawString(st ? "ON" : "OFF", 122, ry + 4);
        }
    }
    drawBottomBar(temp, humid);
}

// ==================== 设置页 ====================
void PageManager::renderSettings() {
    auto& s = disp.getSprite();
    disp.fill(screensaverBgColor);
    s.fillRect(0, 0, SCR_W, 14, TFT_NAVY);
    s.setTextFont(1); s.setTextColor(TFT_WHITE, TFT_NAVY);
    s.drawString(adjMode ? "Adjust (click=ok)" : "Settings", 4, 2);

    const char* labels[SET_COUNT] = {"Brightness","WiFi","MQTT","Accent","Reverse","< Back"};

    for (int i = 0; i < SET_COUNT; i++) {
        int y = 18 + i * 22;
        bool sel = (i == setSel);
        if (sel && !adjMode) {
            int ay = 18 + (int)animSetY;
            s.fillRoundRect(2, ay, SCR_W - 4, 20, 4, TFT_NAVY);
            s.drawRoundRect(2, ay, SCR_W - 4, 20, 4, accentColor);
        }
        uint16_t tc = (sel && !adjMode) ? accentColor : TFT_WHITE;
        uint16_t bc = (sel && !adjMode) ? TFT_NAVY : screensaverBgColor;
        s.setTextFont(1); s.setTextColor(tc, bc);
        s.drawString(labels[i], (sel && !adjMode) ? 10 : 8, y + 3);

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
        }
        if (val[0]) {
            s.setTextColor((sel && !adjMode) ? accentColor : TFT_LIGHTGREY, bc);
            s.drawString(val, 96, y + 3);
        }
    }

    // 颜色预览
    if (adjMode && setSel == SET_ACCENT) {
        s.fillRoundRect(SCR_W - 30, SCR_H - 18, 24, 12, 3, COLORS[colorIndex]);
        s.drawRoundRect(SCR_W - 30, SCR_H - 18, 24, 12, 3, TFT_WHITE);
    }
}

// ==================== 辅助 ====================
void PageManager::drawBottomBar(float temp, float humid) {
    auto& s = disp.getSprite();
    int by = SCR_H - 16;
    s.fillRect(0, by, SCR_W, 16, 0x2104);
    s.setTextFont(1); s.setTextColor(TFT_LIGHTGREY, 0x2104);
    char b[24];
    snprintf(b, sizeof(b), "%.1fC %.0f%%", temp, humid);
    s.drawString(b, 4, by + 3);
    int n = min(net.deviceCount(), 4);
    for (int i = 0; i < n; i++)
        s.fillCircle(120 + i * 10, by + 8, 3, net.deviceState(i) ? TFT_GREEN : 0x3186);
}
