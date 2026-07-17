# Control Panel — ESP32 桌面控制摆件

基于 ESP32 + ST7735 128x160 TFT 的桌面智能设备控制面板。

## 功能

- **NTP 时钟屏保** — 大字体显示时间，自动同步
- **AHT10 温湿度监测** — 2 秒采样，MQTT 上报 HA
- **HA 设备控制** — 自动发现 HA 中 light/switch/fan/climate/cover/lock/media_player 等可控实体，编码器浏览和开关
- **灯光调节** — 亮度、色温、RGB 调节
- **WiFi 配网** — 首次启动自动进入 AP 配网模式（WiFiManager + Web Portal），手机配置 WiFi/MQTT/HA
- **OTA 更新** — PlatformIO 直接无线烧录
- **HA 自动发现** — MQTT 自动发现温湿度、亮度、颜色实体
- **持久化** — 亮度/颜色/编码器反转方向/设备状态掉电保存
- **8 秒无操作自动回屏保**

## 硬件

| 组件 | 型号 | 接口 |
|------|------|------|
| 主控 | ESP32 Dev Module | — |
| 屏幕 | ST7735 128x160 TFT | SPI |
| 传感器 | AHT10 温湿度 | I2C |
| 编码器 | EC11 旋转编码器 | GPIO + 中断 |

## 引脚接线

```
TFT (SPI)
  TFT_CS   → GPIO 15
  TFT_DC   → GPIO 2
  TFT_RST  → GPIO 4
  TFT_MOSI → GPIO 23
  TFT_MISO → GPIO 19
  TFT_SCLK → GPIO 18
  TFT_BL   → GPIO 32

AHT10 (I2C)
  SDA → GPIO 21
  SCL → GPIO 22

EC11 编码器
  A (CLK) → GPIO 33
  B (DT)  → GPIO 26
  C (SW)  → GPIO 25
```

## 环境配置

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
monitor_speed = 115200
board_build.flash_mode = qio

lib_deps =
    bodmer/TFT_eSPI @ ^2.5.43
    igorantolic/Ai Esp32 Rotary Encoder @ ^1.7.0
    adafruit/Adafruit AHTX0 @ ^2.0.4
    adafruit/Adafruit Unified Sensor @ ^1.1.14
    adafruit/Adafruit BusIO @ ^1.16.1
    knolleary/PubSubClient @ ^2.8
    tzapu/WiFiManager @ ^2.0.17

build_flags =
    -DCORE_DEBUG_LEVEL=1
    -DUSER_SETUP_LOADED=1
    -DST7735_DRIVER=1
    -DTFT_WIDTH=128
    -DTFT_HEIGHT=160
    -DTFT_CS=15 -DTFT_DC=2 -DTFT_RST=4
    -DTFT_MOSI=23 -DTFT_MISO=19 -DTFT_SCLK=18
    -DTFT_BL=32 -DTFT_BACKLIGHT_ON=1
    -DLOAD_GLCD=1 -DLOAD_FONT2=1 -DLOAD_FONT4=1 -DLOAD_FONT7=1 -DLOAD_FONT8=1
```

## 快速开始

1. **安装 PlatformIO**（VSCode 扩展或 CLI）
2. **克隆项目**
   ```bash
   git clone <repo-url>
   cd control_panel
   ```
3. **配置凭据**（两种方式）：
   - **方式 A（传统模式）**：复制 `include/config.h.example` 为 `include/config.h`，填真实凭据，设 `USE_WEB_PORTAL 0`
   - **方式 B（Web 配网）**：设 `USE_WEB_PORTAL 1`，保留 `config.h` 凭据为空。首次启动后 ESP32 会创建 `ControlPanel-Setup` 热点，手机连接后打开配置页面填写
4. **编译烧录**
   ```bash
   pio run -t upload
   ```
5. **串口监视**
   ```bash
   pio device monitor
   ```

## 操作指南

| 操作 | 效果 |
|------|------|
| 短按编码器 | 屏保 → 设备列表；设备列表 → 开关设备 |
| 长按编码器 | 进入设置页（亮度/WiFi/MQTT/强调色/反转/返回） |
| 旋转编码器 | 屏保下无操作；设备列表切换设备；设置页调值 |

## 文件结构

```
├── include/
│   ├── config.h           # 凭据 + 全量配置宏（.gitignore）
│   ├── config.h.example   # 配置模板
│   └── pins.h             # 引脚定义
├── src/
│   ├── main.cpp           # 入口 + loop
│   ├── display.h/cpp      # TFT 显示驱动（Sprite 离屏缓冲）
│   ├── ui.h/cpp           # 页面管理（屏保/仪表盘/灯光/设置）
│   ├── encoder.h/cpp      # EC11 编码器封装
│   ├── sensor.h/cpp       # AHT10 温湿度传感器
│   ├── network.h/cpp      # WiFi + MQTT + HA REST API 控制
│   ├── ha_api.h/cpp       # HA REST API 客户端
│   ├── persistence.h/cpp  # NVS 持久化
│   ├── wificonfig.h/cpp   # WiFiManager 配网
│   └── ota.h/cpp          # ArduinoOTA 无线更新
├── platformio.ini
└── README.md
```

## 命令

| 命令 | 说明 |
|------|------|
| `pio run` | 编译 |
| `pio run -t upload` | 编译 + 烧录 |
| `pio device monitor` | 串口监视 (115200) |
| `pio run -t clean` | 清理构建 |

> **`include/config.h` 不在版本控制中**。新建 clone 后从 `config.h.example` 复制。
