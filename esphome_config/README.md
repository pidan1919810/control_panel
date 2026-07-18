# ESPHome 配置 — Control Panel

## 前置条件

1. 安装 ESPHome：`pip install esphome`
2. 将 `secrets.yaml.example` 复制为 `secrets.yaml` 并填入真实信息
3. 下载字体文件放入 `fonts/` 目录：
   - `SourceHanSansSC-Normal.otf` — 思源黑体
   - `materialdesignicons-webfont.ttf` — Material Design Icons

## 编译与烧录

```bash
# 验证配置
esphome validate control-panel.yaml

# 编译
esphome compile control-panel.yaml

# 烧录（ESP32 通过 USB 连接）
esphome run control-panel.yaml
```

## 首次启动

1. 设备启动后会创建名为 `ControlPanel-Setup` 的 WiFi AP
2. 连接到该 AP，浏览器打开 `192.168.4.1` 配置 WiFi
3. 设备连接网络后自动出现在 Home Assistant 的 ESPHome 集成中

## 与 PlatformIO 版本的差异

| 特性 | PlatformIO 版 | ESPHome 版 |
|------|--------------|------------|
| HA 集成 | MQTT + REST API | Native API（零配置） |
| 实体发现 | HA_AUTO_DISCOVER / INITIAL_DEVICES | 自动注册到 HA |
| 设备控制 | 乐观更新 + REST 回滚 | template switch + homeassistant.action |
| 图片屏保 | LittleFS + WebUpload | 不支持（可替换为静态图标） |
| 天气 | HA REST 轮询 | HA script 调用 |
| 固件大小 | ~1.2MB | 预计 ~800KB |
| 维护 | C++ 24 文件 ~75K 行 | 1 个 YAML ~800 行 |

## 待完成

- [ ] 配置 HA 中的 `esphome: allows_actions: yes`（在 HA 的 `configuration.yaml` 中）
- [ ] 调整 ST7735 屏幕方向和偏移量（不同批次模块可能不同）
- [ ] 测试编码器长按/短按事件在 LVGL group 中的响应
