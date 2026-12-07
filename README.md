# MT Laser printer

基于 **STM32F407VGT6**（ARM Cortex-M4 @ 168 MHz，1024 KB Flash / 192 KB RAM）的 **CoreXY + Z 轴丝杆三电机闭环运动控制固件**，面向激光打印平台运动控制系统设计。

系统通过 4 路全双工硬件串口 DMA 独立驱动三台张大头闭环步进电机（Emm42 / X42）并与 ESP32-B 无线桥接板通信，支持精简本地 6 路实体按键、常闭断线安全限位开关、RDK X5 触控上位机 / 无线 PS2 手柄协同控制，以及内置 **48 KB STM32 Bootloader** 支持通过 ESP32 串口进行远程 OTA 固件升级。

---

## 核心特性

- **主控与 Flash 分区（支持远程 OTA）**：`STM32F407VGT6`（LQFP100，168 MHz，硬件浮点 `fpv4-sp-d16`，`1024 KB Flash` / `128 KB SRAM` + `64 KB CCMRAM`，4 KB 主栈）。
  - `0x08000000`（Sector 0~2, **48 KB**）：独立 Bootloader（支持二进制分片写片、按需扇区擦除、全镜像 CRC32 校验、断电防砖与 `KEY1` 物理救援）。
  - `0x0800C000`（Sector 3, **16 KB**）：OTA 元数据区（记录版本、长度、CRC32 与升级状态）。
  - `0x08010000`（Sector 4~11, **960 KB**）：App 主固件槽，顶部 64 B SRAM (`0x2001FFC0`) 作为跨软复位信箱。
- **4 路全双工硬件串口 + 8 路 DMA 总线**：
  - `USART1`（M1 CoreXY A）、`USART3`（M2 CoreXY B）、`UART5`（M3 Z 轴丝杆）、`USART2`（ESP32-B 无线遥测、远控与 OTA）全部采用 **Circular RX DMA + IDLE 中断** 与 **软件环形队列链式 TX DMA**。
  - 支持急停命令高优先级插队（`BspUart_SendUrgent` 清空待发队列立即触发 DMA）、TX DMA 失败原样重试、以及串口 ORE/FE/NE 硬件错误后的主循环安全重装。
- **双模式 ESP32 ↔ STM32 通信协议**：
  - 正常运行期采用规范文本协议（`$CMD/<seq>`、`$ACK`、`$NAK`、`$TEL`、`$EVT` + XOR 校验）；下发 `OTA_ENTER` 后安全急停软复位切入 Bootloader 二进制分片协议（`0xAA 0x55` + CRC16-CCITT + 全镜像 CRC32）。详见 [docs/esp32_stm32_protocol.md](docs/esp32_stm32_protocol.md)。
- **三层解耦架构与精简本地按键**：
  - 清晰划分为 `Shared`（分区/CRC/OTA 协议定义）、`Bootloader`（独立引导固件）、`BSP`（板级驱动）、`Components`（电机器件协议）、`App`（运动状态机、轨迹插补、通信遥测、精简本地按键与调度器）。
  - 已移除 0.96 寸 OLED 驱动与菜单，`PB8`/`PB9` 释放为备用 IO；保留 6 路实体按键快捷控制（`KEY1` 急停/锁轴切换，`KEY2/4/5/6` 八向长按微调，`KEY3` 触发/中止 XY 回零）。
- **高精度闭环运动与多重安全保护**：
  - **磁编码器绝对脉冲环**：支持 `Emm_V5 (0xFD)` / `X42_V2 (0xFB)` 协议自动适配与上电 `0x42` 真实细分读取（2 的幂次白名单校验）。
  - **二段式限位精校回零**：40 RPM 快找限位 → 回退 3.2 mm 释放微动开关 → 8 RPM 慢速精触 → 编码器清零置 `(0.0, 0.0)`；支持“先上单片机 USB、后开 24V 动力电”自动重连。
  - **丰富的运动模式**：100 Hz 八向长按与 360° 摇杆向量移动（距边界 6 mm 自动缓触降速）、50 Hz 余弦 S 曲线定点 `GOTO` / 相对 `STEP`、7 种 2 圈内轨迹图形演示（自动边界检查与居中）、Z 轴 100 Hz 丝杆控制。
  - **安全联锁**：X/Y 常闭（NC）断线安全型限位（`TIM6` 1 ms 采样 / 2 ms 滤波 + 1 ms 高频防撞守护）、远程长按 450 ms 看门狗超时防飞车、冷启动异常自动复位保护。

---

## 目录结构

```text
MT-Laser-printer/
├── Shared/                     # Bootloader 与 App 共享层
│   ├── boot_shared.h / .c      # Flash 分区表、跨复位 RAM 信箱与 AppMeta 校验
│   ├── crc_util.h / .c         # CRC16-CCITT(FALSE) 与 IEEE CRC32 工具
│   └── ota_proto.h             # 二进制分片 OTA 协议帧与结构体定义
├── Bootloader/                 # 48 KB 独立引导固件 (0x08000000)
│   ├── STM32F407xx_BOOT.ld     # Bootloader 链接脚本 (48 KB Flash / 顶部 64B 信箱保留)
│   └── Src/                    # boot_main / boot_it / boot_uart / boot_flash / boot_ota
├── App/                        # App 主控应用层 (0x08010000, 960 KB)
│   ├── app_config.h            # 机械标定、串口 DMA 缓冲、版本与定时参数集中配置中心
│   ├── app_types.h             # 跨模块共享枚举、统一运动命令与只读状态快照
│   ├── app_main.c / .h         # 应用顶层装配、依赖注入与 6 路周期任务注册
│   ├── local_keys.c / .h       # 无 OLED 精简 6 路实体按键事件路由
│   ├── scheduler.c / .h        # 非阻塞协作式时间片调度器（含 DWT 微秒耗时观测）
│   ├── motion/                 # 运动控制引擎 (motion_manager/corexy_kinematics/homing/traj/z_axis)
│   └── comm/                   # ESP32 文本协议收发、ACK/NAK/EVT、OTA 入口与遥测上报
├── BSP/                        # 板级硬件抽象层 (bsp_uart_bus / bsp_input / bsp_led)
├── Components/                 # 张大头 Emm_V5 / X42_V2 闭环电机协议与对象驱动
├── Core/                       # STM32CubeMX 生成的时钟、外设初始化与中断入口
├── Drivers/                    # STM32F4xx HAL 库与 CMSIS
├── cmake/                      # ARM GCC 工具链脚本、CubeMX 子模块与合并镜像脚本
├── docs/                       # 协议规范文档
│   └── esp32_stm32_protocol.md # ESP32 <-> STM32 文本通信与二进制 OTA 完整协议规范
├── STM32F407xx_FLASH.ld        # App 链接脚本 (0x08010000, 960 KB Flash / 4 KB Stack)
├── CMakeLists.txt              # 双目标构建脚本（一次生成 Boot + App + Full 合并镜像）
└── 项目信号线引脚IO总表.txt      # 完整硬件引脚接线、电源规范与空闲备用 IO 清单
```

---

## 硬件引脚与外设速查

详细接线、共地规范及 ESP32-B 对接定义见 [项目信号线引脚IO总表.txt](项目信号线引脚IO总表.txt)。

| 功能模块 | MCU 引脚 | 硬件外设 | DMA / 关键配置 |
| :--- | :--- | :--- | :--- |
| **电机 1（CoreXY A）** | `PB6` (TX), `PB7` (RX) | `USART1` (AF7) | 115200 8N1；RX `DMA2_S2_C4` (Circ 128B) / TX `DMA2_S7_C4` (Norm 128B 队列) |
| **电机 2（CoreXY B）** | `PB10` (TX), `PC11` (RX) | `USART3` (AF7) | 115200 8N1；RX `DMA1_S1_C4` (Circ 128B) / TX `DMA1_S3_C4` (Norm 128B 队列) |
| **电机 3（Z 轴丝杆）** | `PC12` (TX), `PD2` (RX) | `UART5` (AF8) | 115200 8N1；RX `DMA1_S0_C4` (Circ 128B) / TX `DMA1_S7_C4` (Norm 128B 队列) |
| **ESP32-B 无线桥接 / OTA** | `PD5` (TX), `PD6` (RX) | `USART2` (AF7) | 115200 8N1（OTA 可提速至 921600）；RX `DMA1_S5_C4` (Circ 512B) / TX `DMA1_S6_C4` (Norm 512B) |
| **X / Y 限位开关** | `PC4` (`LIMIT_X`), `PE2` (`LIMIT_Y`) | GPIO 上拉输入 + `TIM6` | **常闭 (NC) 断线安全型**：低电平正常，高电平（撞开或断线）立即急停 |
| **6 路实体按键** | `PA6`(K1), `PA5`(K2), `PB1`(K3), `PB0`(K4), `PA7`(K5), `PC5`(K6) | GPIO 上拉输入 + `TIM6` | 低电平有效，12 ms 积分消抖（K1 急停/锁轴兼 Bootloader 救援键） |
| **状态灯 & 调试口** | `PA15` (`LED_G`), `PA13` (`SWDIO`), `PA14` (`SWCLK`), `PH0/PH1` (8MHz HSE) | GPIO / SWD / RCC | App 上电双闪；Bootloader 待机 5 Hz / 写片 12.5 Hz 闪烁 |
| **空闲备用 IO** | `PD0~PD1`, `PD3~PD4`, `PB3~PB5`, `PB8~PB9`, `PB11~PB13`, `PC6~PC7` | 未占用（共 14 根） | 预留用于激光 PWM 调功、安全门锁、Z 轴上下限位等扩展 |

---

## 快速开始：编译、烧录与调试

### 1. 环境准备

推荐使用 **VS Code + STM32Cube for VS Code 扩展包**（工具链 bundle 自动由 `.settings/bundles.store.json` 管理）：

- `gnu-tools-for-stm32` (`15.3.1+st.1`)
- `cmake` (`4.4.3+st.1`) + `ninja` (`1.13.2+st.1`)
- `programmer` (`STM32_Programmer_CLI 2.24.0+st.1`)
- `stlink-gdbserver` (`7.14.0+st.2`) + `gnu-gdb-for-stm32` (`15.3.1+st.1`)

> **命名说明**：本仓库文件夹名称为 `MT Laser printer`；为兼容 CMake 目标命名规则与 STM32CubeMX，CMake 可执行目标名与 `.ioc` 文件名统一使用无空格标识符 **`MT_Laser_printer`**。

### 2. 命令行构建

```powershell
# 配置并编译 Debug 固件
cube-cmake --preset Debug
cube-cmake --build --preset Debug

# 或编译 Release 固件
cube-cmake --preset Release
cube-cmake --build --preset Release
```

构建完成后将在 `build/Debug/`（或 `build/Release/`）下自动生成双目标与合并产物：

- `MT-Laser-printer_full.hex` / `_full.bin`：**Bootloader + App 完整出厂合并镜像**（首次通过 ST-Link 烧录此文件）
- `MT-Laser-printer.bin`：**App 纯二进制镜像 (`0x08010000`)**（后续通过 ESP32 远程 OTA 升级直接推送此文件）
- `MT-Laser-printer.elf` / `.hex` / `.list` / `.map`：App 调试符号与映像文件
- `bootloader/MT-Laser-printer_boot.elf` / `.hex` / `.bin`：Bootloader 独立镜像 (`0x08000000`)

当前资源占用参考（Release `-Os` / Debug `-O0`）：

| 目标镜像 | Flash 占用（Release / Debug） | 分区上限 | RAM 占用 |
| :--- | :--- | ---: | ---: |
| **Bootloader** (`0x08000000`) | **9,912 B (20.17%)** / 17,228 B (35.05%) | 48 KB | 7,472 B (5.70%) |
| **App 主固件** (`0x08010000`) | **43,812 B (4.46%)** / 68,256 B (6.94%) | 960 KB | 10,984 B (8.38%) |

### 3. VS Code 一键烧录与单步调试

在 VS Code 中打开本项目根目录：

- **`Ctrl+Shift+B`**：执行默认构建任务 **`Build & Flash Full (Boot+App, ST-Link)`**（增量编译 Bootloader + App 并烧录合并镜像 `*_full.hex`）。
- **`F5`**：启动 **`STM32Cube: Launch ST-Link GDB Server`** 单步调试 App（已开启 `4 Hz Live Watch`）。
- **其他任务**（`Terminal → Run Task`）：`CMake: Build`、`Flash Full Only (Boot+App, ST-Link)`、`Flash App Only (ST-Link)`、`Reset MCU (ST-Link)`。

---

## 操作与通信协议速览

### 1. 本地精简 6 路实体按键（无 OLED）

| 按键 | 引脚 | 功能说明 |
| :--- | :--- | :--- |
| **KEY1** | `PA6` | 全局最高优先级：三电机急停并翻转锁轴/松轴；**上电按住 ≥ 20 ms 强制进入 Bootloader 救援模式** |
| **KEY2 / KEY5 / KEY4 / KEY6** | `PA5/PA7/PB0/PC5` | 长按分别控制 `-Y` / `+Y` / `-X` / `+X` 连续移动（支持双键斜向 8 向，松手即停）；`GOTO`/`DEMO` 运行中按 `KEY4` 可中止 |
| **KEY3** | `PB1` | 空闲时触发 XY 双轴二段式回零；回零中短按立即中止 |

### 2. ESP32 ↔ STM32 双模式串口协议（`USART2`, 115200 8N1）

完整协议规范、测试向量、结构体定义与 OTA 升级时序请查阅 **[docs/esp32_stm32_protocol.md](docs/esp32_stm32_protocol.md)**：

- **正常运行期（文本模式 `$PAYLOAD*CS\r\n`）**：
  - 上行遥测：`$TEL,X=140.0,Y=90.0,...,STATE=IDLE,SHAPE=0,KEY=00,...,ZT=0.0,ZS=IDLE*CS\r\n`
  - 命令应答与事件：`$ACK,<seq>,<OP>[,<extra>]*CS` / `$NAK,<seq>,<OP>,<err>,<reason>*CS` / `$EVT,<code>,<detail>*CS`
  - 下行控制：`PING`、`INFO`、`VER`、`TEL=ON|OFF|NOW`、`OTA_ENTER[=baud]`、`ESTOP`、`STOP`、`EN=...`、`HOLD=...`、`Z_HOLD=...`、`GOTO=...`、`STEP=...`、`HOME=...`、`DEMO=...`、`SHAPE=...`
- **固件升级期（Bootloader 二进制分片模式 `0xAA 0x55 ... CRC16`）**：
  - `OTA_CMD_HELLO` → 可选 `OTA_CMD_SET_BAUD` → `OTA_CMD_BEGIN`（按需擦除）→ `OTA_CMD_DATA`（512 B 停等幂等写片）→ `OTA_CMD_VERIFY`（向量表 + 全镜像 CRC32）→ `OTA_CMD_REBOOT`。

---

## 进阶文档

- **ESP32 ↔ STM32 通信与远程 OTA 固件升级完整协议规范（供 ESP32 端直接开发）**：**[docs/esp32_stm32_protocol.md](docs/esp32_stm32_protocol.md)**
- **工程维护指南与硬件架构说明**：**[project_handover_guide.md](project_handover_guide.md)**
- **完整物理接线、供电与丝印核对**：**[项目信号线引脚IO总表.txt](项目信号线引脚IO总表.txt)**
