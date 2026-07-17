#include "components/scrollbar.h"

void ScrollBar::draw(TFT_eSprite& s, int x, int y, int height,
                     int totalItems, int visibleItems, int scrollOffset,
                     uint16_t trackColor, uint16_t thumbColor) {
    if (totalItems <= visibleItems) return;  // 无需滚动

    int thumbH = max(6, height * visibleItems / totalItems);
    int maxOff = totalItems - visibleItems;
    int thumbY = y + (maxOff > 0 ? scrollOffset * (height - thumbH) / maxOff : 0);

    // 轨道
    s.fillRect(x, y, 2, height, trackColor);
    // 滑块
    s.fillRoundRect(x, thumbY, 2, thumbH, 1, thumbColor);
}
