#pragma once

#include <Arduino.h>
#include <TFT_eSPI.h>

// 可选中行组件 — 左边框 accent 竖线 + 标签 + 值
// 纯静态工具，不需要实例化
class SelectionRow {
public:
    // 绘制一行
    // y: 行顶 y 坐标
    // rowWidth: 行宽（屏幕宽 - 滚动条宽度等）
    // label: 左侧标签文本
    // value: 右侧值文本（可为空）
    // selected: 是否选中
    // accentColor: 选中时左边框颜色
    // textColor: 标签文字颜色
    // bgColor: 非选中背景色
    // selectedBg: 选中背景色
    // mutedColor: 值文字颜色
    // valueX: 值文本 x 坐标（右侧对齐位置）
    static void draw(TFT_eSprite& s,
                     int y, int rowWidth,
                     const char* label, const char* value,
                     bool selected, bool isAdjMode,
                     uint16_t accentColor,
                     uint16_t textColor, uint16_t bgColor,
                     uint16_t selectedBg, uint16_t mutedColor,
                     int valueX = 96);
};
