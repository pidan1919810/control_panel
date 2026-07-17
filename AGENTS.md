# Control Panel — ESP32 桌面控制摆件

## Project
基于 ESP32 + ST7735 128x160 TFT 的桌面智能设备控制面板。
- **栈**: PlatformIO (espressif32), Arduino 框架
- **入口**: `src/main.cpp` — `setup()` 和 `loop()`
- **用户密钥**: `include/config.h`（.gitignore 排除），模板在 `include/config.h.example`

## Commands
- **编译+烧录**: `pio run -t upload`
- **串口监视**: `pio device monitor`
- **单纯编译**: `pio run`
- **清理**: `pio run -t clean`

## Architecture
模块均在 `src/`，头文件声明类或 C 函数：

| 文件 | 职责 |
|------|------|
| `main.cpp` | 入口：初始化各模块，loop 中驱动编码器→页面→网络→传感器→渲染 |
| `display.h/cpp` | TFT_eSPI + TFT_eSprite 离屏缓冲，提供 beginFrame/endFrame 双缓冲 |
| `ui.h/cpp` | `PageManager`：屏保/仪表盘/设置/灯光调节四个 ViewMode 切换与渲染 |
| `network.h/cpp` | `NetworkManager`：WiFi + MQTT（面板设置）+ HA REST API 设备控制，设备列表管理 |
| `ha_api.h/cpp` | 纯 C 风格的 HA REST API 客户端：实体发现、状态查询、服务调用 |
| `encoder.h/cpp` | EC11 旋转编码器封装：方向读取 + 按钮（单击/长按） |
| `sensor.h/cpp` | AHT10 温湿度传感器（I2C） |
| `persistence.h/cpp` | ESP32 Preferences (NVS) 持久化：亮度/颜色/编码器方向/设备状态 |

**数据流**:
- `loop()` 读取 `Encoder` → 驱动 `PageManager` 交互
- `NetworkManager::loop()` 维护 WiFi/MQTT 重连 + 解析 HA entity
- `NetworkManager` 通过 callback 向 `PageManager` 推送面板设置（颜色/亮度）
- `PageManager` 通过 `NetworkManager` API 控制 HA 设备（toggle/亮度/色温/RGB）
- 设备控制走 HA REST API（ha_api），传感器上报走 MQTT

**页面 (ViewMode)**: VIEW_SCREENSAVER → VIEW_DASHBOARD（设备列表）→ VIEW_SETTINGS → VIEW_LIGHT_ADJUST（灯光调节）

## Conventions
- `#pragma once` 头文件保护，`#include <Arduino.h>` 始终在最前
- 类名 CamelCase，方法 camelBack，文件名 snake_case
- 全局模块实例在对应 `.cpp` 中定义，`extern` 声明在 `.h`（如 `extern NetworkManager net;`）
- 回调用函数指针（`using XxxCallback = void (*)(...)`），在 `setup()` 中绑定
- 所有配置宏定义在 `config.h`，引脚在 `pins.h`，TFT 参数在 `platformio.ini` build_flags
- 串口日志用 `Serial.print/printf`，波特率 115200
- 乐观更新 + 失败回滚（`toggleDevice()`）
- 无自动格式化配置（无 .clang-format），4 空格缩进，`// ====` 分节注释

## Notes
- `test/` 目录为 PlatformIO 单元测试占位，目前无实际测试
- 自动发现模式由 `config.h` 中 `HA_AUTO_DISCOVER` 宏控制（1=自动发现，0=使用 INITIAL_DEVICES 列表）
- `include/config.h` 不在版本控制中；新建 clone 后需从 `.example` 复制
