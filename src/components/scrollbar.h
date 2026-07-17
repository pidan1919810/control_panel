#pragma once

#include <Arduino.h>
#include <TFT_eSPI.h>

// 滚动条指示器 — 2px 宽，右侧竖条 + 滑块
// 纯静态工具，不需要实例化
class ScrollBar {
public:
    // 在 sprite 上绘制滚动条
    // x, y: 位置（通常 SCR_W-3, TOP_BAR_H+4）
    // height: 轨道高度
    // totalItems: 总项数
    // visibleItems: 一屏可见项数
    // scrollOffset: 当前滚动偏移
    static void draw(TFT_eSprite& s, int x, int y, int height,
                     int totalItems, int visibleItems, int scrollOffset,
                     uint16_t trackColor, uint16_t thumbColor);
};
