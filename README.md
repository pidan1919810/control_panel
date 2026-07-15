# Control Panel — ESP32 桌面控制摆件

基于 ESP32 + ST7735 128x160 TFT 的桌面智能设备控制面板。

## 功能

- **桌面时钟** — NTP 自动同步，Font 7 大号时间显示
- **温湿度监测** — AHT10 传感器实时读数
- **HA 自动发现** — 温度、湿度传感器自动注册到 Home Assistant
- **MQTT 可调背景色** — 发送 RGB565 数值改变屏保背景
- **亮度调节** — 旋钮调亮度，单击开关背光

## 硬件

| 组件 | 型号 |
|------|------|
| 主控 | ESP32 Dev Module |
| 屏幕 | ST7735 128x160 RGB TFT (SPI) |
| 传感器 | AHT10 温湿度 (I2C) |
| 编码器 | EC11 旋转编码器（带按钮） |

## 接线

```
ST7735 TFT           ESP32
  VCC    →           3.3V
  GND    →           GND
  BL     →           GPIO 32
  SCK    →           GPIO 18
  SDA/MOSI →         GPIO 23
  SDO/MISO →         GPIO 19
  RES    →           GPIO 4
  DC     →           GPIO 2
  CS     →           GPIO 15

AHT10
  VCC    →           3.3V
  GND    →           GND
  SDA    →           GPIO 21
  SCL    →           GPIO 22

EC11 编码器
  VCC    →           3.3V
  GND    →           GND
  A(CLK) →           GPIO 33
  B(DT)  →           GPIO 26
  C(SW)  →           GPIO 25
```

## 快速开始

1. 复制 `include/config.h.example` 为 `include/config.h`
2. 填入你的 WiFi 和 MQTT 信息
3. 编译烧录：
   ```
   pio run -t upload
   ```
4. 查看串口日志：
   ```
   pio device monitor
   ```

## MQTT 主题

| 主题 | 说明 |
|------|------|
| `<prefix>/temperature` | 温度值（float） |
| `<prefix>/humidity`   | 湿度值（整数） |
| `homeassistant/ctrl_panel/bgcolor/set` | 设置背景色（RGB565 hex） |

默认 `MQTT_TOPIC_PREFIX` = `homeassistant`，可在 `config.h` 中修改。

## 操作

| 操作 | 效果 |
|------|------|
| 旋钮旋转 | 调节屏幕亮度 0-100% |
| 单击按钮 | 开关背光 |

## 构建

- PlatformIO + Arduino 框架
- 依赖库：TFT_eSPI、AiEsp32RotaryEncoder、Adafruit AHTX0、PubSubClient
