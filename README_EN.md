[中文](README.md) | [English](README_EN.md)

# FCW Forward Collision Warning System

A PC-simulated and embedded Forward Collision Warning (FCW) demonstration project.

The system evaluates collision risk using radar distance, target closing speed, and camera confidence. It produces safe, caution, critical, and sensor-fault outputs. The hardware-independent core can be built, tested, and replayed on a PC, and can also be deployed on a Cortex-M microcontroller for demonstration.

## Demonstration Video

[![FCW system demonstration](docs/media/fcw_demo_cover.png)](docs/media/fcw_demo.mp4)

- [Complete system demonstration, 50 seconds](docs/media/fcw_demo.mp4)
- Individual test clips: [approaching target](docs/media/clips/approaching.mp4), [sensor loss and recovery](docs/media/clips/loss_recovery.mp4), and [camera confidence change](docs/media/clips/confidence_change.mp4).

## System Design

[![FCW system architecture](docs/images/fcw_architecture.png)](docs/images/fcw_architecture.png)

- [System architecture diagram](docs/images/fcw_architecture.png)
- [Communication protocol specification](docs/protocol_EN.md): UART, I²C, byte formats, CRC-8, timeouts, and error recovery.

## Implemented Features

- Time To Collision (TTC) calculation;
- Five-point moving average for radar distance;
- Low-confidence camera target suppression;
- Radar and camera data health monitoring;
- FCW Finite State Machine (FSM) and alarm-level decision;
- Radar and camera frame parsing with CRC-8 validation;
- Time-triggered task scheduling every 10 ms;
- LED and buzzer output mapping;
- Four PC simulation scenarios;
- CSV history export;
- Distance, TTC, confidence, and alarm-state plotting;
- Windows PowerShell radar UART simulator;
- Twelve PC unit tests.

## Warning Rules

When both sensors are healthy and the camera target is valid:

| Condition | System output |
|---|---|
| TTC > 4.0 s | Safe; green LED |
| 2.0 s < TTC ≤ 4.0 s | Caution; yellow LED steady on |
| TTC ≤ 2.0 s | Critical; red LED and continuous buzzer |
| Either sensor has no valid data for over 200 ms | Sensor fault; yellow LED flashes rapidly |
| Camera confidence below 30 | Target excluded from normal warning decisions |

Additional constraints:

- Radar frames are produced every 50 ms.
- The FCW task runs every 10 ms.
- The camera provides no distance measurement, so radar and camera distances are not weighted together.
- A timeout from either sensor causes a system fault; single-sensor degraded operation is not used.
- Embedded buffers have fixed sizes and static storage; dynamic memory allocation is not used.
- The core algorithms do not depend on STM32 HAL, GPIO, `printf`, or PC-only headers.

## Repository Structure

```text
fcw/
├── app/
│   ├── main.c                 # Interactive PC simulation
│   └── export_csv.c           # Non-interactive CSV exporter
├── core/                      # Hardware-independent FCW modules
├── embedded/                  # NUCLEO CubeIDE projects and reproduction guide
├── docs/                      # Architecture, protocol specification, and demo media
├── protocol/                  # Radar, camera, and CRC-8 protocols
├── tests/unit/                # Unit tests
├── tools/
│   ├── plot_results.py        # CSV plotting utility
│   └── radar_simulator.ps1    # Windows radar UART simulator
├── results/                   # Scenario CSV files and plots
├── CMakeLists.txt
├── README.md                  # Chinese documentation
└── README_EN.md               # English documentation
```

## Build and Test on PC

### Requirements

- CMake 3.16 or newer;
- A C11-compatible C compiler;
- Ninja;
- Python 3;
- Matplotlib, required only for plotting.

### Build

```bash
cmake -S . -B build -G Ninja
cmake --build build
```

### Run Unit Tests

```bash
ctest --test-dir build --output-on-failure
```

Current regression result:

```text
100% tests passed, 0 tests failed out of 12
```

## Interactive PC Simulation

Run:

```bash
./build/fcw_demo
```

Available scenarios:

| Number | Scenario |
|---:|---|
| 1 | Approaching target |
| 2 | Radar loss and recovery |
| 3 | Camera loss and recovery |
| 4 | Camera confidence change |

## Export CSV History

Run from the repository root:

```bash
mkdir -p results

./build/fcw_export 1 results/approaching.csv
./build/fcw_export 2 results/radar_loss.csv
./build/fcw_export 3 results/camera_loss.csv
./build/fcw_export 4 results/confidence_change.csv
```

Each CSV contains 500 periodic FCW records. Its main fields include:

- `time_ms`: simulation time;
- `filtered_distance_m`: moving-average radar distance;
- `ttc_s`: TTC, left empty when invalid;
- `camera_confidence`: camera confidence;
- `camera_weight`: camera confidence weight;
- `radar_health` and `camera_health`: sensor health states;
- `alarm_level` and `system_state`: warning and system states;
- `red_on`, `yellow_on`, `green_on`, and `buzzer_on`: external outputs.

## Generate Plots

On Ubuntu WSL, install Matplotlib if necessary:

```bash
sudo apt update
sudo apt install -y python3-matplotlib
```

Generate all four figures:

```bash
python3 tools/plot_results.py
```

Output files:

- [Approaching target](results/approaching.png)
- [Radar loss and recovery](results/radar_loss.png)
- [Camera loss and recovery](results/camera_loss.png)
- [Camera confidence change](results/confidence_change.png)

Each figure contains four panels: filtered distance, TTC, camera confidence, and alarm state.

## PowerShell Radar Simulator

The script sends radar frames to the embedded controller through a USB-to-UART adapter. Run it in **Windows PowerShell**, not directly in WSL Bash.

From the repository root in Windows PowerShell:

```powershell
powershell -ExecutionPolicy Bypass -File ".\tools\radar_simulator.ps1" -Scenario approach
```

The default serial port is `COM9`. To use another port:

```powershell
powershell -ExecutionPolicy Bypass -File ".\tools\radar_simulator.ps1" -PortName COM10 -Scenario approach
```

Available scenarios:

| Argument | Behaviour |
|---|---|
| `safe` | Maintains a safe target |
| `caution` | Maintains a caution-level target |
| `critical` | Maintains a critical-warning target |
| `approach` | Moves the target continuously from 60 m to 5 m |
| `loss` | Transmits, stops, and then resumes transmission |

`-ExecutionPolicy Bypass` applies only to the current PowerShell process and does not permanently change the system execution policy.

## Embedded Demonstration Status

The hardware demonstration uses:

- NUCLEO-F446RE as the FCW main controller;
- NUCLEO-F103RB as the camera frame simulator;
- CP2102N as the USB-to-UART interface between the PC radar simulator and the main controller.

[![FCW hardware setup — top view](docs/images/fcw_hardware_setup.jpg)](docs/images/fcw_hardware_setup.jpg)

The left board is the F446RE main controller, the right board is the F103RB camera simulator, the CP2102N is at the upper left, and the breadboard contains the LEDs, buzzer, and I²C pull-up wiring.

The embedded implementation uses SysTick and a time-triggered main loop without an RTOS. UART reception uses an RXNE interrupt and a 64-byte static ring buffer; frame parsing and FCW processing run in the main loop. The I²C master includes bounded waits, error cleanup, and peripheral-reset recovery.

Both embedded projects are available under `embedded/`. They were imported into a clean CubeIDE workspace and built with 0 errors and 0 warnings.

See the [Embedded Build and Run Guide](embedded/README_EN.md) for import, flashing, wiring, and scenario-reproduction instructions.

## Project Management and Closure

- [Final project report](docs/final_report_EN.md): requirements, design, implementation, testing, hardware verification, debugging case, risks, and conclusion.
- [Failure Mode and Effects Analysis (FMEA)](docs/fmea_EN.md): failure modes, risk scores, existing controls, evidence limitations, and an engineering debugging case.
- [Project Gantt chart](docs/project_schedule_EN.md): project milestones, completion status, and delivery checklist.

The defined project scope was completed and closed on **2026-12-09**.
