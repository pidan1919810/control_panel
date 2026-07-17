# Control Panel — 用户手册

> 版本：v1.0 | 适用固件：FW_VERSION "1.0.0"

---

## 一、快速上手

### 首次使用

1. 给面板插入 USB 供电
2. 等待屏幕显示 **"Welcome! Connect to AP: ControlPanel-Setup"**
3. 用手机搜索 WiFi 热点 `ControlPanel-Setup` 并连接
4. 自动弹出配网页，填写以下信息：
   - **WiFi SSID / 密码** — 你家里的 WiFi
   - **MQTT Broker / Port** — Home Assistant 的 MQTT 服务器地址
   - **HA Host / Port / Token** — Home Assistant 地址和令牌
5. 点击保存 → 面板自动重启 → 进入正常模式

> 💡 如果配网页未自动弹出，打开浏览器访问 `192.168.4.1`

### 恢复出厂设置

长按编码器按钮 **8 秒** → 屏幕显示 "Factory Reset" → 自动重启进入配网模式。

---

## 二、界面导航

### 屏保页 (默认视图)

```
┌──────────────────────┐
│      12:34           │  ← 大号数字时钟 (NTP 同步)
│       ──────         │
│     26.5 C           │  ← 当前温度
│      72 %            │  ← 当前湿度
│                      │
│ ●W  ●M  ●H  ●TH     │  ← 状态指示灯
│   Click>Hold>        │  ← 操作提示
└──────────────────────┘
```

**状态指示灯：**
- ●W (WiFi) — 绿色=已连接，红色=断开
- ●M (MQTT) — 绿色=已连接，红色=断开
- ●H (HA API) — 绿色=可达，黄色=不可达
- ●TH (传感器) — 绿色=正常，红色=故障

**操作：**
- **单击按钮** → 进入仪表盘
- **长按按钮** → 进入设置页

---

### 仪表盘

```
┌──────────────────────┐
│ 12:34  ●W ●M        │  ← 时间 + 状态
│ ┌──────────────────┐ │
│ │ Living Room Light │ON│  ← 选中项高亮+强调色边框
│ │   Bedroom Light   │ON│
│ │   Desk Lamp       │ON│
│ │   Kitchen Light   │OFF│
│ │ < Exit            │  │
│ └──────────────────┘ │
│ 26.5C 72% ● ● ● ○   │  ← 温湿度 + 设备状态
└──────────────────────┘
```

**操作：**
- **旋转旋钮** → 上下选择设备（有滚动动画）
- **单击按钮** → 选中灯 → 进入灯光调节页；选中开关 → 切换开/关
- **长按按钮** → 进入设置页

---

### 灯光调节页

```
┌──────────────────────┐
│ Living Room LIGHT  ●W│  ← 设备名 + 类型
│ Brightness    75%    │  ← 选中项可调节
│ Color Temp   Warm    │
│ RGB        R:255...  │  ■  ← RGB 颜色预览
│ < Back               │
│                      │
│ 26.5C 72% ● ● ● ○   │
└──────────────────────┘
```

**操作：**
- **单击** → 进入/退出调节模式
- **旋转** → 非调节模式切换选项；调节模式调节数值
- **长按** → 返回仪表盘

---

### 设置页

```
┌──────────────────────┐
│ Settings             │
│ Brightness     80%   │  ← 屏幕亮度
│ WiFi            OK   │  ← 连接状态
│ MQTT            OK   │
│ Accent       set     │  ← 强调色
│ Reverse        YES   │  ← 编码器方向
│ < Back               │
└──────────────────────┘
```

**操作：**
- **单击** → 进入/退出调节模式  
- **旋转** → 切换选项或调节数值
- **长按** → 返回屏保

---

## 三、Home Assistant 集成

### 自动发现 (推荐)

在 `config.h` 中设置 `HA_AUTO_DISCOVER=1`，面板启动后自动从 HA 获取所有可控实体（light/switch/fan/cover/media_player）。

### 手动配置

在 `config.h` 中填写设备列表：

```cpp
#define INITIAL_DEVICE_COUNT     2
#define INITIAL_DEVICES \
    {"Living Room Light", DEVICE_LIGHT}, \
    {"Kitchen Switch", DEVICE_SWITCH}
```

设备名称需与 HA 中的 `friendly_name` 一致。

### MQTT 传感器

面板自动通过 MQTT 上报温湿度（每 30 秒）：
- `homeassistant/temperature` — 温度值 (float)
- `homeassistant/humidity` — 湿度值 (整数)

### 远程面板设置

通过 MQTT 可远程修改面板参数：
- `homeassistant/bgcolor/set` — 设置屏保背景色 (例如 `Navy`, `Cyan`, `0x001F`)
- `homeassistant/brightness/set` — 设置亮度 0-100
- `homeassistant/accent/set` — 设置强调色

---

## 四、OTA 固件更新

### PlatformIO 方式（推荐）

```bash
# 确保电脑和面板在同一 WiFi 网络
pio run -t upload --upload-port 192.168.x.x
```

### Arduino IDE 方式

1. 工具 → 端口 → 网络端口 → 选择 `control-panel`
2. 项目 → 上传

### 检查版本

当前固件版本显示在开机启动画面中。
