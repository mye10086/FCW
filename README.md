[中文](README.md) | [English](README_EN.md)

# FCW 前向碰撞预警系统

FCW（Forward Collision Warning，前向碰撞预警）模拟与嵌入式演示项目。

系统根据雷达距离、目标接近速度和摄像头置信度评估碰撞风险，输出安全、注意、警报和传感器故障状态。核心算法与硬件解耦，可在 PC 上独立构建、测试和回放，也可部署到 Cortex-M 微控制器进行演示。

## 演示视频

[![FCW 系统演示](docs/media/fcw_demo_cover.png)](docs/media/fcw_demo.mp4)

- [完整系统演示，50 秒](docs/media/fcw_demo.mp4)
- 独立测试片段：[连续接近](docs/media/clips/approaching.mp4)、[传感器丢失与恢复](docs/media/clips/loss_recovery.mp4)、[置信度变化](docs/media/clips/confidence_change.mp4)。

## 系统设计

[![FCW 系统架构](docs/images/fcw_architecture_zh.png)](docs/images/fcw_architecture_zh.png)

- [系统架构图](docs/images/fcw_architecture_zh.png)
- [通信协议说明](docs/protocol.md)：UART、I²C、字节格式、CRC-8、超时和错误恢复。

## 已实现功能

- TTC（Time To Collision，碰撞时间）计算；
- 雷达距离五点滑动平均；
- 摄像头低置信度目标抑制；
- 雷达与摄像头数据健康监测；
- FCW 有限状态机（FSM，Finite State Machine）和报警等级决策；
- 雷达、摄像头报文解析及 CRC-8 校验；
- 10 ms 时间触发任务调度；
- LED 和蜂鸣器输出映射；
- 四个 PC 仿真场景；
- CSV 历史数据导出；
- 距离、TTC、置信度和报警状态曲线生成；
- Windows PowerShell 雷达 UART 模拟器；
- 12 项 PC 单元测试。

## 报警规则

在两个传感器均正常且摄像头目标有效时：

| 条件 | 系统输出 |
|---|---|
| TTC > 4.0 s | 安全，绿色 LED |
| 2.0 s < TTC ≤ 4.0 s | 注意，黄色 LED 常亮 |
| TTC ≤ 2.0 s | 警报，红色 LED，蜂鸣器持续响 |
| 任一传感器超过 200 ms 没有有效数据 | 传感器故障，黄色 LED 快速闪烁 |
| 摄像头置信度低于 30 | 目标不参与正常报警 |

其他约束：

- 雷达帧周期为 50 ms；
- FCW 任务每 10 ms 执行一次；
- 摄像头不提供距离，因此不进行雷达距离与摄像头距离的加权；
- 任一传感器超时都进入系统故障，不进行单传感器降级运行；
- 嵌入式缓冲区采用定长静态分配，不使用动态内存；
- 核心算法不依赖 STM32 HAL、GPIO、`printf` 或 PC 专用头文件。

## 仓库结构

```text
fcw/
├── app/
│   ├── main.c                 # 交互式 PC 场景仿真
│   └── export_csv.c           # 非交互式 CSV 导出
├── core/                      # 与硬件无关的 FCW 核心模块
├── embedded/                  # 两块 NUCLEO 开发板的 CubeIDE 工程及运行说明
├── docs/                      # 架构图、协议说明和演示媒体
├── protocol/                  # 雷达、摄像头协议和 CRC-8
├── tests/unit/                # 单元测试
├── tools/
│   ├── plot_results.py        # CSV 曲线绘制
│   └── radar_simulator.ps1    # Windows 雷达 UART 模拟器
├── results/                   # 四个场景的 CSV 和 PNG 证据
├── CMakeLists.txt
├── README.md                  # 中文说明
└── README_EN.md               # 英文说明
```

## PC 构建与测试

### 环境要求

- CMake 3.16 或更高版本；
- 支持 C11 的 C 编译器；
- Ninja；
- Python 3；
- Matplotlib，仅绘图时需要。

### 构建

```bash
cmake -S . -B build -G Ninja
cmake --build build
```

### 运行单元测试

```bash
ctest --test-dir build --output-on-failure
```

当前回归结果：

```text
100% tests passed, 0 tests failed out of 12
```

## 交互式 PC 仿真

运行：

```bash
./build/fcw_demo
```

场景编号：

| 编号 | 场景 |
|---:|---|
| 1 | 目标连续接近 |
| 2 | 雷达丢失与恢复 |
| 3 | 摄像头丢失与恢复 |
| 4 | 摄像头置信度变化 |

## 导出 CSV 历史数据

在仓库根目录执行：

```bash
mkdir -p results

./build/fcw_export 1 results/approaching.csv
./build/fcw_export 2 results/radar_loss.csv
./build/fcw_export 3 results/camera_loss.csv
./build/fcw_export 4 results/confidence_change.csv
```

每个 CSV 包含 500 条 FCW 周期记录，主要字段包括：

- `time_ms`：仿真时间；
- `filtered_distance_m`：滑动平均后的距离；
- `ttc_s`：TTC，无效时为空；
- `camera_confidence`：摄像头置信度；
- `camera_weight`：摄像头置信度权重；
- `radar_health`、`camera_health`：传感器健康状态；
- `alarm_level`、`system_state`：报警等级和系统状态；
- `red_on`、`yellow_on`、`green_on`、`buzzer_on`：外部输出。

## 生成曲线

如果 Ubuntu WSL 中尚未安装 Matplotlib：

```bash
sudo apt update
sudo apt install -y python3-matplotlib
```

生成四张图：

```bash
python3 tools/plot_results.py
```

输出文件：

- [目标连续接近](results/approaching.png)
- [雷达丢失与恢复](results/radar_loss.png)
- [摄像头丢失与恢复](results/camera_loss.png)
- [摄像头置信度变化](results/confidence_change.png)

每张图包含距离、TTC、摄像头置信度和报警状态四个子图。

## PowerShell 雷达模拟器

该脚本通过 USB 转 UART 设备向嵌入式控制器发送雷达报文，需要在 **Windows PowerShell** 中运行，不能直接在 WSL Bash 中运行。

在 Windows PowerShell 中进入仓库根目录后执行：

```powershell
powershell -ExecutionPolicy Bypass -File ".\tools\radar_simulator.ps1" -Scenario approach
```

默认串口为 `COM9`。如果串口不同：

```powershell
powershell -ExecutionPolicy Bypass -File ".\tools\radar_simulator.ps1" -PortName COM10 -Scenario approach
```

可选场景：

| 参数 | 行为 |
|---|---|
| `safe` | 保持安全目标 |
| `caution` | 保持注意状态目标 |
| `critical` | 保持红色警报目标 |
| `approach` | 目标从 60 m 持续接近到 5 m |
| `loss` | 正常发送、停止发送、恢复发送 |

`-ExecutionPolicy Bypass` 只对本次 PowerShell 进程生效，不永久修改系统执行策略。

## 嵌入式演示状态

硬件演示使用：

- NUCLEO-F446RE：FCW 主控制器；
- NUCLEO-F103RB：摄像头报文模拟器；
- CP2102N：PC 雷达模拟器与主控制器之间的 USB 转 UART 接口。

[![FCW 硬件接线俯视图](docs/images/fcw_hardware_setup.jpg)](docs/images/fcw_hardware_setup.jpg)

图中左侧为 F446RE 主控制器，右侧为 F103RB 摄像头模拟器，左上方为 CP2102N，下方为 LED、蜂鸣器和 I²C 上拉接线。

嵌入式版本采用 SysTick 和主循环时间触发调度，不使用 RTOS。UART 使用 RXNE 中断和 64 字节静态环形缓冲区接收字节，协议解析和 FCW 运算在主循环中完成。I²C 主机包含有界等待、错误清理和外设复位恢复流程。

两个嵌入式工程已纳入 `embedded/`，并已在全新 CubeIDE 工作区中完成导入验证，均为 0 errors、0 warnings。

完整的导入、烧录、接线和场景复现步骤见[嵌入式构建与运行说明](embedded/README.md)。

## 项目管理与收尾

- [最终项目报告](docs/final_report.md)：需求、设计、实现、测试、硬件验证、调试案例、风险和结论。
- [失效模式与影响分析（FMEA）](docs/fmea.md)：失效模式、风险评分、现有措施、证据边界和工程调试案例。
- [项目横道图](docs/project_schedule.md)：项目里程碑、完成状态和交付清单。

项目已于 **2026-12-09** 完成既定范围并收尾。
