#include "components/bottombar.h"

BottomBar::BottomBar(Display& display) : disp(display) {}

void BottomBar::draw(float temp, float humid, int deviceCount,
                     bool (*getDeviceState)(int idx)) {
    auto& s = disp.getSprite();
    int by = SCR_H - BAR_H;
    s.fillRect(0, by, SCR_W, BAR_H, CLR_PANEL);
    s.setTextFont(1);
    s.setTextColor(CLR_MUTED, CLR_PANEL);

    char b[24];
    snprintf(b, sizeof(b), "%.1fC %.0f%%", temp, humid);
    s.drawString(b, PAD_X, by + 2);

    int n = min(deviceCount, 4);
    for (int i = 0; i < n; i++)
        s.fillCircle(120 + i * 10, by + 6, 2,
                     getDeviceState(i) ? CLR_STATUS_ON : CLR_STATUS_OFF);
}

void BottomBar::drawToast(const char* msg, uint16_t color) {
    auto& s = disp.getSprite();
    int by = SCR_H - BAR_H;
    s.fillRect(0, by, SCR_W, BAR_H, CLR_PANEL);
    s.setTextFont(1);
    s.setTextColor(color, CLR_PANEL);
    s.drawString(msg, PAD_X, by + 2);
}
