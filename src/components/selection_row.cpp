#include "components/selection_row.h"
#include "display.h"

void SelectionRow::draw(TFT_eSprite& s,
                        int y, int rowWidth,
                        const char* label, const char* value,
                        bool selected, bool isAdjMode,
                        uint16_t accentColor,
                        uint16_t textColor, uint16_t bgColor,
                        uint16_t selectedBg, uint16_t mutedColor,
                        int valueX) {
    // 行背景
    bool highlighted = selected && !isAdjMode;
    uint16_t rowBg = highlighted ? selectedBg : bgColor;
    s.fillRect(0, y, rowWidth, 18, rowBg);

    // 左边框 accent 竖线
    if (highlighted) {
        s.fillRect(0, y + 1, 3, 16, accentColor);
    }

    // 标签
    uint16_t tc = highlighted ? accentColor : textColor;
    s.setTextFont(1);
    s.setTextColor(tc, rowBg);
    s.drawString(label, PAD_X + 2, y + 3);

    // 值
    if (value && value[0]) {
        uint16_t vc = highlighted ? accentColor : mutedColor;
        s.setTextColor(vc, rowBg);
        s.drawString(value, valueX, y + 3);
    }
}
