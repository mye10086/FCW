[中文](README.md) | [English](README_EN.md)

# 嵌入式构建与运行说明

本目录包含 FCW 演示系统的两个 STM32CubeIDE 工程。

| 目录 | 开发板 | 作用 |
|---|---|---|
| `f446re_fcw` | NUCLEO-F446RE | FCW 主控制器，接收雷达和摄像头数据并控制报警输出 |
| `f103rb_camera_simulator` | NUCLEO-F103RB | 摄像头报文模拟器，通过 I²C 发送不同置信度的摄像头帧 |

两个工程均采用寄存器级实现，不依赖 RTOS，也不包含 CubeMX `.ioc` 文件。核心算法不依赖 STM32 HAL。

## 构建验证

已在新的 STM32CubeIDE 工作区中从本目录重新导入并构建：

| 工程 | 结果 |
|---|---|
| `f446re_blink` | 0 errors，0 warnings |
| `f103rb_blink` | 0 errors，0 warnings |

工程内部名称保留为 `f446re_blink` 和 `f103rb_blink`，这是早期冒烟测试留下的工程名，不影响当前功能。

## 环境要求

- STM32CubeIDE；
- NUCLEO-F446RE；
- NUCLEO-F103RB；
- CP2102N USB 转 UART 模块；
- 绿色、黄色、红色 LED；
- 三针蜂鸣器模块；
- 两个 4.7 kΩ 电阻，用于 I²C 上拉；
- 杜邦线和 Windows PowerShell。

## 导入工程

建议先切换到一个新的 CubeIDE 工作区，避免与旧工程重名。

1. 选择 `File → Import → General → Existing Projects into Workspace`。
2. 在 `Select root directory` 中选择仓库里的 `embedded` 目录。
3. 勾选 `f446re_blink` 和 `f103rb_blink`。
4. 不勾选 `Copy projects into workspace`，直接使用仓库中的源码。
5. 点击 `Finish`。
6. 分别右键两个工程，选择 `Build Project`。

如果首页遮住了工程列表，可通过 `Window → Show View → Project Explorer` 打开工程视图。

## 烧录

1. 使用开发板上的 ST-LINK USB 接口连接电脑。
2. 右键目标工程，选择 `Debug As → STM32 C/C++ Application`，或使用已有的调试配置。
3. 等待 CubeIDE 完成烧录并进入调试界面。
4. 点击继续运行，或退出调试后按开发板复位键。
5. 对两块开发板分别完成烧录。

不要把程序复制到 ST-LINK 虚拟 U 盘，也不要格式化该虚拟磁盘。

## 接线

### F446RE 主控制器

| F446RE 引脚 | 功能 | 连接 |
|---|---|---|
| PA10 | USART1_RX，AF7 | CP2102N 的 TXD |
| PB6 | I²C1_SCL | F103RB 的 PB6，并通过 4.7 kΩ 上拉至 3.3 V |
| PB7 | I²C1_SDA | F103RB 的 PB7，并通过 4.7 kΩ 上拉至 3.3 V |
| PB0 / A3 | 绿色 LED | 绿色 LED 信号端 |
| PA6 / D12 | 黄色 LED | 黄色 LED 信号端 |
| PA7 / D11 | 红色 LED | 红色 LED 信号端 |
| PC7 / D9 | 蜂鸣器控制 | 三针蜂鸣器模块信号端 |
| GND | 公共地 | 与 F103RB、CP2102N 和外部模块共地 |

### F103RB 摄像头模拟器

| F103RB 引脚或部件 | 功能 |
|---|---|
| PB6 | I²C1_SCL |
| PB7 | I²C1_SDA |
| B1 USER / PC13 | 切换摄像头置信度 80 和 20 |
| LD2 | 完成 I²C 响应后点亮，用于辅助观察通信 |

### 接线安全

- 先断电接线，检查后再上电。
- 两块开发板、CP2102N 和外部输出模块必须共地。
- I²C 上拉电阻连接到 3.3 V，不要连接到 5 V。
- CP2102N 只需要连接 TXD 和 GND；不要把它的 5 V 或 3.3 V 电源脚与开发板电源脚互连。
- 蜂鸣器模块的电源电压应符合模块自身要求。

## 通信参数

### 雷达 UART

- USART1；
- PA10 接收；
- 115200 bit/s；
- 8 数据位、无校验、1 停止位；
- 雷达帧周期 50 ms；
- RXNE 中断和 64 字节静态环形缓冲区。

### 摄像头 I²C

- F446RE 为主机，F103RB 为从机；
- 7 位从机地址 `0x30`；
- 100 kHz；
- PB6 为 SCL，PB7 为 SDA；
- 主机包含有界等待、错误清理和外设复位恢复流程。

## 运行

1. 完成接线并检查公共地和 I²C 上拉。
2. 分别启动 F103RB 和 F446RE。
3. 在 Windows PowerShell 中进入仓库根目录。
4. 执行雷达模拟器，例如：

```powershell
powershell -ExecutionPolicy Bypass -File ".\tools\radar_simulator.ps1" -PortName COM9 -Scenario approach
```

如果串口号不同，修改 `-PortName`。

## 场景复现

| 场景 | 操作 | 预期结果 |
|---|---|---|
| 安全 | 运行 `safe` | 绿色 LED 亮 |
| 注意 | 运行 `caution` | 黄色 LED 常亮 |
| 红色警报 | 运行 `critical` | 红色 LED 亮，蜂鸣器持续响 |
| 连续接近 | 运行 `approach` | 输出依次从安全转为注意，再转为红色警报 |
| 雷达丢失与恢复 | 运行 `loss` | 中断超过 200 ms 后黄灯快闪，恢复后回到正常报警 |
| 摄像头低置信度 | 按 F103RB 的 B1 | 置信度在 80 和 20 之间切换；20 时目标不参与正常报警 |
| 摄像头丢失与恢复 | 暂时使 F103RB 停止响应，再恢复 | F446RE 进入故障，摄像头恢复后自动回到正常状态 |

系统刚启动、尚未收到两个传感器的有效数据时，黄色故障灯闪烁是预期行为。

## 实现说明

- SysTick 产生 1 ms 时基；
- FCW 任务每 10 ms 调度一次；
- UART 中断只保存接收字节，协议解析和 FCW 运算在主循环中执行；
- 所有通信缓冲区均为定长静态分配；
- 不使用 `malloc`、`free` 或 RTOS；
- PC 与 F446RE 的核心算法和协议模块已逐文件比较，内容一致。
