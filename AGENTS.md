# Control Panel — ESP32 桌面控制摆件

## Project
基于 ESP32 + ST7735 128x160 TFT 的桌面智能设备控制面板。
- **栈**: PlatformIO (espressif32), Arduino 框架
- **入口**: `src/main.cpp` — `setup()` 和 `loop()` 委托给 App 类
- **用户密钥**: `include/config.h`（.gitignore 排除），模板在 `include/config.h.example`

## Commands
- **编译+烧录**: `pio run -t upload`
- **串口监视**: `pio device monitor`
- **单纯编译**: `pio run`
- **清理**: `pio run -t clean`

## Architecture（重构后）
模块均在 `src/`，头文件声明类或 C 函数：

### 入口层
| 文件 | 职责 |
|------|------|
| `main.cpp` | 入口委托：`setup()` → `app.setup()`, `loop()` → `app.loop()` |
| `app.h/cpp` | `App` 类：封装 setup/loop，注册调度任务，状态恢复 |
| `app_context.h/cpp` | `AppContext` 类：依赖注入容器，6 阶段初始化序列，模块状态追踪 |
| `task_scheduler.h/cpp` | `TaskScheduler` 类：统一周期性任务调度，替代散落定时器 |

### 硬件抽象层
| 文件 | 职责 |
|------|------|
| `display.h/cpp` | TFT_eSPI + TFT_eSprite 离屏缓冲，提供 beginFrame/endFrame 双缓冲 |
| `encoder.h/cpp` | EC11 旋转编码器封装：方向读取 + 按钮（单击/长按） |
| `sensor.h/cpp` | AHT10 温湿度传感器（I2C） |

### 网络层
| 文件 | 职责 |
|------|------|
| `network.h/cpp` | `NetworkManager`：WiFi + MQTT + HA REST API 设备控制，设备列表管理 |
| `ha_api.h/cpp` | 纯 C 风格的 HA REST API 客户端：实体发现、状态查询、服务调用 |
| `wificonfig.h/cpp` | `WiFiConfig` 类：WiFiManager 配网，Web Portal 配置 |
| `ota.h/cpp` | `OTAManager` 类：ArduinoOTA 无线更新 |

### 应用层
| 文件 | 职责 |
|------|------|
| `weather.h/cpp` | `WeatherManager` 类：通过 HA REST API 获取天气 |
| `alarm.h/cpp` | `AlarmManager` 类：NTP 时间触发闹钟（视觉提醒） |
| `persistence.h/cpp` | NVS 持久化：亮度/颜色/编码器方向/设备状态/网络凭据 |
| `image_mgr.h/cpp` | `ImageManager` 类：LittleFS 屏保图片管理 + Web 上传 |

### UI 层（分层架构）
| 文件 | 职责 |
|------|------|
| `page.h` | `Page` 纯虚基类：页面生命周期（onActivate/onDeactivate/onEncoderStep/onTick） |
| `page_manager.h/cpp` | `PageManager` 类：页面注册、切换、事件分发，封装 lv_ui_show_xxx() |
| `ui_controller.h/cpp` | `UiController` 类：事件路由 + 数据绑定，连接外部数据和页面 |
| `lv_ui.h/cpp` | LVGL UI 实现（~19K 行）：4 页面控件创建和交互逻辑 |
| `lv_port_disp.h/cpp` | LVGL 显示端口：ST7735 桥接 |
| `lv_port_indev.h/cpp` | LVGL 编码器输入端口 |

### 工具层
| 文件 | 职责 |
|------|------|
| `result.h` | 简单的 `Result` 类型，替代裸 bool 返回值 |
| `constants.h` | 系统常量文档和调度任务名约定 |

## 数据流
```
main.cpp → App::loop() [每 ~20ms]
  ├─ lv_tick_inc(now)           // LVGL 内部时钟
  ├─ net.loop()                 // WiFi/MQTT 重连 + HA 实体解析
  ├─ otaMgr.loop()              // OTA 检查
  ├─ scheduler.run(now)         // 调度 5 个周期性任务
  │   ├─ "sensor"     (2s)      // AHT10 读取 + HA 状态轮询
  │   ├─ "mqtt"       (30s)     // MQTT 温湿度+亮度上报
  │   ├─ "time"       (1s)      // NTP 时间更新 + 闹钟检查
  │   ├─ "weather"    (10min)   // 天气数据刷新
  │   └─ "debug_log"  (3s)      // 循环诊断日志
  ├─ restoreDeviceStates()      // 首次 entity 就绪后恢复
  ├─ lv_ui_set_alarm()          // 闹钟闪烁
  ├─ lv_ui_auto_screensaver_check() // 屏保超时
  ├─ lv_timer_handler()         // LVGL 渲染
  └─ esp_task_wdt_reset()       // 喂狗
```

## 初始化序列（AppContext 6 阶段）
```
PHASE_0: Serial + Watchdog
PHASE_1: Persistence + Display（启动画面）
PHASE_2: Provisioning（WiFiManager 配网，可选）
PHASE_3: Boot（传感器、编码器、引导画面）
PHASE_4: LVGL（显示端口、输入端口、UI 初始化）
PHASE_5: Network（WiFi/MQTT/HA + OTA）
PHASE_6: Applications（NTP、持久化值应用、MQTT 回调绑定、天气、闹钟）
```

## Conventions
- `#pragma once` 头文件保护，`#include <Arduino.h>` 始终在最前
- 类名 CamelCase，方法 camelBack，文件名 snake_case
- 全局模块实例在对应 `.cpp` 中定义，`extern` 声明在 `.h`
- 回调用 `std::function`（重构后），兼容函数指针
- 所有配置宏定义在 `config.h`，引脚在 `pins.h`，TFT 参数在 `platformio.ini` build_flags
- 串口日志用 `Serial.print/printf`，波特率 115200
- 乐观更新 + 失败回滚（`toggleDevice()`）
- 4 空格缩进，`// ====` 分节注释

## Deprecated / 待迁移
- `lv_ui.cpp` 中的 `extern NetworkManager net` → 改为 `ctx.getNetwork()` 访问
- `main.cpp` 中的辅助函数 `showBootScreen()` / `showProvisionScreen()` → 考虑移入 AppContext

## Notes
- `test/` 目录为 PlatformIO 单元测试占位，目前无实际测试
- 自动发现模式由 `config.h` 中 `HA_AUTO_DISCOVER` 宏控制（1=自动发现，0=使用 INITIAL_DEVICES 列表）
- `include/config.h` 不在版本控制中；新建 clone 后需从 `.example` 复制
- LVGL UI 层（lv_ui.cpp ~19K 行）逐步按 `Page` 子类拆分是下一阶段工作
