# LVGL 迁移策划

> 从 TFT_eSPI 手绘 UI 迁移到 LVGL 专业 GUI 框架。
> 目标版本：LVGL 8.3.x（稳定，文档成熟，PlatformIO 原生支持）

---

## 一、分步实施

```
Step 1 ── 平台配置 ── 添加 LVGL 依赖 + lv_conf.h + 显示驱动
Step 2 ── 编码器输入 ── LVGL indev 适配 EC11
Step 3 ── 屏保页 ── lv_label 时钟 + 闹钟闪烁
Step 4 ── 仪表盘 ── lv_list 设备列表 + 顶栏天气 + 底栏
Step 5 ── 灯光调节 ── lv_slider 亮度/色温/RGB
Step 6 ── 设置页 ── lv_list 亮度/WiFi/MQTT/强调色/恢复出厂
Step 7 ── 集成 ── 对接 network/ha_api/weather/alarm 数据
```

---

## 二、架构变化

| 项目 | 当前 | 迁移后 |
|------|------|--------|
| UI 文件 | src/ui.cpp, components/* | src/ui/*.cpp + src/lv_port_*.cpp |
| 渲染 | TFT_eSprite 离屏 → pushImage | lv_timer_handler → lv_port_disp flush |
| 页面切换 | ViewMode enum + switch | lv_scr_load_anim() |
| 编码器 | Encoder类 → onRotate/onClick | lv_group + indev encoder |
| 动画 | 手动 easing | lv_anim 内置 |
| 主题 | 手绘颜色常量 | lv_theme / lv_style |

---

## 三、显存与性能评估

| 项目 | 计算 | 值 |
|------|------|-----|
| 帧缓冲 | 160×128×2 (RGB565) | 40KB |
| LVGL 额外堆 | 控件 + 样式 + 动画 | ≈ 15-30KB |
| 总 RAM | 40KB + 30KB + 现有 ≈ 87KB | ESP32 有 320KB ✅ |
| 总 Flash | LVGL 库 ≈ 120-180KB | 当前 73.2% + LVGL ≈ 85-90% ✅ |

---

## 四、拆除计划

迁移完成后可删除的文件：
- `src/ui.cpp/h` → 全量替换为 `src/ui/`
- `src/components/` → 全部删除
- `src/display.cpp/h` → 替换为 `src/lv_port_disp.cpp/h`

**保留不变的文件：**
- `main.cpp`（logic only, remove UI code）
- `network.cpp/h`, `ha_api.cpp/h`, `persistence.cpp/h`
- `wificonfig.cpp/h`, `ota.cpp/h`
- `sensor.cpp/h`, `encoder.cpp/h`（但 encoder 会多一个 LVGL 桥接层）
- `weather.cpp/h`, `alarm.cpp/h`
