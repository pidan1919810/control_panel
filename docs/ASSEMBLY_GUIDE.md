# Control Panel — 组装指南

> 从零开始组装你自己的 ESP32 桌面控制面板。
> 预计耗时：**30-60 分钟**（不含 3D 打印时间）

---

## 一、硬件清单

| # | 组件 | 型号/规格 | 数量 | 参考价格 |
|---|------|----------|------|---------|
| 1 | 主控板 | ESP32 Dev Module (CH340) | 1 | ¥16 |
| 2 | 屏幕 | ST7735 128×160 SPI TFT (1.8寸) | 1 | ¥12 |
| 3 | 温湿度传感器 | AHT10 模块 (I2C) | 1 | ¥3 |
| 4 | 旋转编码器 | EC11 (带按钮 + 旋钮帽) | 1 | ¥3 |
| 5 | 蜂鸣器 (可选) | 无源蜂鸣器 5V | 1 | ¥1 |
| 6 | 导线 | 杜邦线 公对母 / 母对母 | 若干 | ¥2 |
| 7 | 面包板 (原型阶段) | 400 孔面包板 | 1 | ¥3 |
| 8 | PCB (可选) | 立创打样 50×50mm | 1 | ¥5 |
| 9 | 外壳 (可选) | 3D 打印 PLA | 1 | ¥5-10 |
| 10 | USB 线 | Micro-USB 数据线 | 1 | ¥5 |
| **合计** | | | | **≈ ¥41-50** |

---

## 二、3D 打印外壳

### 文件
- `hardware/case_top.stl` — 上壳
- `hardware/case_bottom.stl` — 下壳

### 打印参数

| 参数 | 推荐值 |
|------|--------|
| 材料 | PLA (哑光黑 / 白色) |
| 层高 | 0.2mm |
| 填充 | 15% |
| 支撑 | 仅下壳底部需要 |
| 壁厚 | 1.2mm (3层) |

### 安装说明

1. 将 ESP32 插入下壳固定槽
2. 屏幕排针穿过前面板开窗
3. EC11 编码器从顶部旋钮孔穿出
4. 扣合上壳，用 4 颗 M2×6 自攻螺丝固定

---

## 三、接线图

### 屏幕 (ST7735 → ESP32)

| TFT 引脚 | ESP32 GPIO |
|----------|-----------|
| VCC | 3.3V |
| GND | GND |
| BL | GPIO 32 (PWM) |
| SCK | GPIO 18 |
| MOSI/SDA | GPIO 23 |
| MISO/SDO | GPIO 19 |
| RES | GPIO 4 |
| DC | GPIO 2 |
| CS | GPIO 15 |

### 温湿度传感器 (AHT10 → ESP32)

| AHT10 | ESP32 |
|-------|-------|
| VCC | 3.3V |
| GND | GND |
| SDA | GPIO 21 |
| SCL | GPIO 22 |

### 编码器 (EC11 → ESP32)

| EC11 | ESP32 |
|------|-------|
| VCC | 3.3V |
| GND | GND |
| A(CLK) | GPIO 33 |
| B(DT) | GPIO 26 |
| C(SW) | GPIO 25 |

---

## 四、软件准备

### 安装 PlatformIO

```bash
# 安装 Python 3.8+
pip install platformio

# 或使用 VS Code 扩展
# 搜索 "PlatformIO IDE" 并安装
```

### 克隆项目并编译

```bash
git clone https://github.com/yourname/control_panel
cd control_panel
pio run -t upload
```

### 首次配网

1. 编译烧录出厂固件（`USE_WEB_PORTAL=1`）
2. 开发板启动后自动创建 `ControlPanel-Setup` 热点
3. 手机连接该热点 → 自动弹出配网页
4. 填写 WiFi / MQTT / HA 信息 → 保存 → 自动重启

---

## 五、常见组装问题

| 问题 | 原因 | 解决 |
|------|------|------|
| 屏幕不亮 | BL 引脚未接或 PWM 未初始化 | 检查 BL → GPIO 32 接线 |
| 屏幕花屏 | SPI 速率过高或接线过长 | 降低 SPI_FREQUENCY 到 26MHz |
| 编码器无反应 | CLK/DT 接反 | 在设置页开启 Reverse，或交换 CLK/DT |
| AHT10 读数为 0 | I2C 地址冲突或接线松动 | 检查 SDA/SCL 接线，使用 `i2c_scanner` 示例 |
