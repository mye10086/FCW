# Final Report: FCW Simulation and Embedded Demonstration System

**Completion date: 2026-12-09**<br>
**Project repository:** <https://github.com/mye10086/FCW>

## Abstract

This project implements a reproducible FCW (Forward Collision Warning) simulation and embedded demonstration system. It combines a PC/WSL environment with two STM32 NUCLEO boards. The PC supports algorithm development, automated testing, scenario export, and result plotting. The NUCLEO-F446RE acts as the FCW main controller, the NUCLEO-F103RB simulates camera frames, and a PowerShell script transmits simulated radar data to the main controller through a CP2102N adapter.

The system calculates TTC (Time To Collision) from filtered distance and closing speed. Camera confidence, both sensor-health states, and the warning state machine determine the safe, caution, critical-warning, and system-fault outputs. The embedded implementation uses no RTOS. It combines SysTick, a 10 ms time-triggered main loop, UART RXNE interrupts, a static 64-byte ring buffer, and bounded I²C transactions. All buffers have fixed static storage, and dynamic memory allocation is not used.

Final verification includes 12/12 passing PC unit tests, four scenarios with 500 CSV records and corresponding plots each, clean-workspace CubeIDE builds of both embedded projects with 0 errors and 0 warnings, and hardware demonstrations of continuous approach, sensor loss and recovery, and confidence changes. The delivery also includes bilingual documentation, system architecture diagrams, a detailed communication protocol, FMEA, a project Gantt chart, and a demonstration video shorter than three minutes.

## 1. Project Objectives and Scope

### 1.1 Objectives

The project aims to:

1. divide the FCW core algorithm into independently testable modules;
2. reproduce approaching-target, sensor-loss, and confidence-change scenarios on PC/WSL;
3. run the same core algorithms and protocol parsers on real STM32 hardware;
4. drive warning outputs through real SysTick, UART, I²C, LED, and buzzer interfaces;
5. retain CSV files, plots, test results, build results, and video evidence;
6. produce a publicly presentable and reproducible GitHub project.

### 1.2 System Boundary

The system is intended for education, algorithm verification, and hardware demonstration. It does not connect to a production vehicle braking system and is not a production functional-safety system. Production camera-recognition algorithms, internal diagnostics of a real radar, vehicle actuators, and long-term road reliability are outside the project scope.

## 2. Requirements and Constraints

| Item | Implemented requirement |
|---|---|
| Safe state | TTC > 4.0 s; green LED on |
| Caution state | 2.0 s < TTC ≤ 4.0 s; yellow LED steadily on |
| Critical warning | TTC ≤ 2.0 s; red LED on and buzzer continuously active |
| Sensor fault | If either sensor supplies no valid data for more than 200 ms, enter the system-fault state and flash the yellow LED rapidly |
| Radar input | One frame every 50 ms; five-point moving average for distance |
| Camera confidence | Range 0–100; targets below 30 do not participate in normal warning decisions |
| Data fusion | The camera provides no distance, so radar and camera distances are not weighted |
| Fault strategy | A timeout of either sensor causes a system fault; normal single-sensor degraded operation is not used |
| Embedded scheduling | SysTick provides a 1 ms time base, and the main loop executes the FCW task every 10 ms |
| Software structure | No RTOS and no `malloc/free`; fixed-size statically allocated buffers |
| Reproducibility | CMake/CTest on PC and direct STM32CubeIDE import for the embedded projects |

The system-fault output has an independent path and is not mixed with the normal TTC warning levels. Low camera confidence controls target participation in normal warnings and is not equivalent to a camera communication timeout.

## 3. Overall System Design

![FCW system architecture](images/fcw_architecture.png)

The system contains three main paths:

1. **Radar path:** PowerShell scenario script → CP2102N → USART1 RX → RXNE interrupt → static ring buffer → UART frame parser;
2. **Camera path:** F103RB frame simulator → I²C bus → F446RE master reception and error recovery → camera frame parser;
3. **Output and evidence path:** filtering and TTC → health monitoring and state machine → LEDs and buzzer; PC scenarios → CSV files → plots and test evidence.

The PC and embedded versions share the core sources under `core/` and `protocol/`. Before delivery, corresponding `.c` and `.h` files were compared individually and found to be identical. This reduces the risk that the logic tested on PC diverges from the logic running on the embedded controller.

## 4. Core Algorithms and State Logic

### 4.1 Radar-Distance Filtering

Radar distance uses a five-point moving average:

```text
filtered_distance = (d[n] + d[n-1] + d[n-2] + d[n-3] + d[n-4]) / 5
```

This method suppresses frame-to-frame fluctuations. A moving average also introduces response delay, so filtering performance and response speed involve a trade-off. The filtered curve must not be interpreted as a delay-free measurement of true distance.

### 4.2 TTC Calculation

When target distance is valid and closing speed is a finite positive value:

```text
TTC = filtered_distance / closing_speed
```

Distance and speed are converted to consistent units before calculation. No misleading finite TTC is produced for zero closing speed, negative closing speed, or invalid input. Invalid TTC values are left blank in CSV files rather than written as zero, preventing “invalid” from being misread as “imminent collision.”

### 4.3 Confidence and Health Monitoring

- Camera confidence is restricted to 0–100.
- Targets with confidence below 30 do not participate in normal warning decisions.
- If either the radar or camera path supplies no valid data for more than 200 ms, its health state becomes invalid.
- After a sensor recovers, health is restored only when new valid data is received.
- The system does not weight radar and camera distances and does not continue normal warnings after a single-sensor timeout.

### 4.4 Warning-Output Mapping

| System condition | Green LED | Yellow LED | Red LED | Buzzer |
|---|---|---|---|---|
| Safe | On | Off | Off | Off |
| Caution | Off | Steady on | Off | Off |
| Critical warning | Off | Off | On | Continuous |
| System fault | Off | Fast flashing | Off | Off |

## 5. Communication Protocol

### 5.1 Radar UART

UART operates at 115200 bit/s with 8N1 framing. The F446RE uses USART1_RX on PA10 with AF7. Each radar frame contains nine bytes:

| Byte | Content |
|---|---|
| 0 | Header `0xAA` |
| 1 | Target ID; zero indicates an invalid target |
| 2–5 | `uint32_t` distance in mm, big-endian |
| 6–7 | `int16_t` closing speed in mm/s, big-endian |
| 8 | CRC-8 over bytes 0–7 |

### 5.2 Camera I²C

The F446RE is the I²C master and the F103RB is the slave. The 7-bit address is `0x30`, and the bus operates at 100 kHz. PB6 provides SCL and PB7 provides SDA, with both lines pulled up to 3.3 V through 4.7 kΩ resistors. Each camera frame contains four bytes:

| Byte | Content |
|---|---|
| 0 | Header `0xBB` |
| 1 | Confidence from 0 to 100 |
| 2 | Lane-line flag |
| 3 | CRC-8 over bytes 0–2 |

### 5.3 CRC-8

Both frame types use the same CRC-8 parameters:

```text
poly = 0x07
init = 0x00
refin = false
refout = false
xorout = 0x00
```

See the [communication protocol specification](protocol_EN.md) for complete byte definitions, example frames, timeout behavior, and error recovery.

## 6. Embedded Implementation

### 6.1 Time-Triggered Scheduling

SysTick provides a 1 ms time base. The main loop invokes the FCW update task every 10 ms using timestamps. This structure removes the RTOS dependency and gives protocol processing, health monitoring, and warning updates explicit execution boundaries.

### 6.2 UART Interrupts and Static Buffering

USART1 receives bytes through RXNE interrupts. The ISR (Interrupt Service Routine) only writes bytes into a static 64-byte ring buffer and performs no FCW, floating-point, or warning calculations. The main loop drains the buffer and calls the protocol parser, decoupling real-time byte reception from more complex frame processing.

### 6.3 I²C Error Recovery

The I²C master uses bounded waits and checks AF (Acknowledge Failure) early during the address phase. The error path generates STOP, cleans peripheral state, resets I²C1, and reinitializes the peripheral. This prevents a single slave fault from blocking the main loop indefinitely or leaving the bus unable to recover.

### 6.4 Hardware Interfaces

![FCW hardware setup — top view](images/fcw_hardware_setup.jpg)

The left board is the NUCLEO-F446RE main controller, and the right board is the NUCLEO-F103RB camera simulator. The CP2102N USB-to-UART adapter is at the upper left. The breadboard below contains the three LEDs, buzzer, I²C pull-up resistors, and common wiring.

| Signal | Interface |
|---|---|
| Radar UART input | F446RE PA10 / USART1_RX |
| I²C SCL | PB6 on both boards |
| I²C SDA | PB7 on both boards |
| Green LED | F446RE PB0 / A3 |
| Yellow LED | F446RE PA6 / D12 |
| Red LED | F446RE PA7 / D11 |
| Buzzer signal | F446RE PC7 / D9 |
| Confidence switching | F103RB B1 USER / PC13 |

See the [Embedded Build and Run Guide](../embedded/README_EN.md) for wiring, flashing, and safety checks.

## 7. PC Simulation, Testing, and Data Analysis

### 7.1 Build and Tests

The PC implementation uses C11, CMake, Ninja, and CTest with `-Wall -Wextra -Werror`. The final test record is 12/12 passing. This demonstrates that the specified test cases pass; it does not demonstrate coverage of every real-hardware boundary condition.

### 7.2 Scenario Export

The independent `fcw_export` tool exports scenario data at 10 ms intervals. Each CSV file contains 500 data records and one header row. Exported fields include:

- time;
- filtered distance;
- TTC;
- camera confidence and weight;
- radar and camera health;
- warning level and system state;
- logical states of the three LEDs and buzzer.

### 7.3 Scenarios and Evidence

| Scenario | Main input change | Verification focus | Evidence |
|---|---|---|---|
| Continuous approach | Distance decreases continuously | Safe → caution → critical-warning transitions | `results/approaching.csv` and `.png` |
| Radar loss and recovery | Radar data stops and resumes around 1–1.5 s | Radar timeout, system fault, and recovery | `results/radar_loss.csv` and `.png` |
| Camera loss and recovery | Camera data stops and resumes | Camera timeout, system fault, and recovery | `results/camera_loss.csv` and `.png` |
| Confidence change | 85 → 29 → 80 | Low-confidence suppression and recovery | `results/confidence_change.csv` and `.png` |

The plotting script uses the Matplotlib headless backend and runs directly in WSL. Invalid TTC values remain as gaps in the plots rather than being replaced by zero. All four plots were reviewed, and their trends matched the expected scenario behavior.

## 8. Hardware Verification Results

| Verification item | Result | Evidence or explanation |
|---|---|---|
| F446RE project import and build | Passed | Clean CubeIDE workspace with 0 errors and 0 warnings |
| F103RB project import and build | Passed | Clean CubeIDE workspace with 0 errors and 0 warnings |
| Continuous approach | Matched expectations | Three warning indications changed as the target approached |
| Radar loss and recovery | Matched expectations | Stopping transmission caused a fault; valid frames restored operation |
| Camera loss and recovery | Matched expectations | Slave reset caused a fault; restarting the slave restored operation |
| Confidence change | Matched expectations | Low-confidence targets were excluded and later rejoined normal warning decisions |
| Buzzer and LEDs | Matched demonstration expectations | Red LED and continuous buzzer for critical warning; rapid yellow flashing for faults |
| Final demonstration video | Complete | 49.991 s, 1280×720, H.264/AAC, with original on-site audio retained |

The final video is available under [demonstration media](media/fcw_demo.mp4), and independent scenario clips are stored under `media/clips/`. Videos demonstrate hardware behavior at recording time and do not replace automated tests or long-term reliability trials.

## 9. Engineering Debugging Case: UART Reception Concurrent with Blocking I²C

### 9.1 Symptom

After integrating the FCW task, scheduler, and warning outputs, camera I²C data remained valid. Without radar data, the yellow fault LED flashed rapidly. When PowerShell transmitted valid radar frames continuously through COM9 and the CP2102N, the system remained in the fault state instead of entering the expected steady-yellow caution state.

### 9.2 Two-Level Isolation

1. A latched “complete valid radar frame” indication did not change, showing that no complete valid frame had passed parsing.
2. A latched “any UART byte received” indication turned on, showing that at least some bytes arrived. The serial port, COM9, script, CP2102N wiring, and USART1 input were therefore basically functional.
3. The investigation was narrowed from the entire chain to the receive-and-processing path where bytes arrived but complete frames were not formed.

### 9.3 Cause Analysis

The previous structure processed at most one UART byte per main-loop iteration and then performed a blocking single-byte I²C read. With UART bytes arriving continuously at 115200 bit/s, the main loop could fail to read the receive register promptly during I²C waits. This created a risk of lost bytes, incomplete frames, and persistent CRC failures.

No USART1 ORE (Overrun Error) flag or dropped-byte count was recorded directly. The diagnosis is therefore based on code structure and comparative experiments; it is not a claim that ORE was proven through register measurement.

### 9.4 Fix and Retest

The fix consisted of:

- enabling the USART1 RXNE interrupt and its NVIC interrupt;
- limiting the ISR to writes into a static 64-byte ring buffer;
- draining the buffer and parsing frames in the main loop;
- retaining bounded I²C waits and error recovery;
- introducing neither dynamic memory nor an RTOS.

The same radar scenario was then repeated. Continuous valid frames produced the steady-yellow caution state. Stopping transmission caused the fault flashing state after approximately 200 ms, and valid transmission restored normal operation. This case demonstrates that multi-peripheral systems require concurrent-path verification; a single-link smoke test cannot replace system-level timing checks.

## 10. Risk Analysis and Limitations

See the complete [FMEA](fmea_EN.md). Principal residual risks include:

| Risk | RPN | Current conclusion |
|---|---:|---|
| Complete controller power loss or failure | 50 | No independent safety backup exists, and fault indication cannot be guaranteed after complete failure |
| Physical LED or buzzer failure | 40 | Correct software states do not prove permanent availability of the physical output circuits |
| Distance spikes and filter delay | 36 | The five-point average suppresses fluctuations but cannot eliminate every effect of abnormal input |
| Concurrent UART reception | 30 | The reproduced issue was fixed, but long-term stress and statistical failure rates were not measured |
| Real-time scheduling | 30 | Bounded waits and time-triggered scheduling are used, but no formal real-time guarantee is provided |

Additional limitations include:

- simulated test inputs do not represent the error distributions of production sensors;
- no road, environmental, electromagnetic-compatibility, or long-term aging tests were performed;
- warning states are for demonstration and do not control a vehicle;
- improvement suggestions in project documents are not implemented-feature claims.

## 11. Project Closure and Reproducibility

See the [project Gantt chart](project_schedule_EN.md). All defined tasks were completed on 2026-12-09, and the delivery scope excludes a PPT presentation.

The principal repository structure is:

```text
core/                  FCW core algorithms
protocol/              UART and I²C frame parsing and CRC
app/                   Interactive PC simulation and CSV export
tests/                 Unit tests
tools/                 Radar simulation and plotting scripts
embedded/              Two CubeIDE projects and bilingual instructions
results/               Four-scenario CSV files and plots
docs/                  Architecture, protocol, FMEA, Gantt chart, reports, and media
```

The reproduction sequence is:

1. Follow the main README to configure the PC build and run CTest.
2. Run `fcw_export` and the plotting script to regenerate evidence for all four scenarios.
3. Import and build both CubeIDE projects according to the embedded guide.
4. Inspect wiring while unpowered, then power the system and reproduce the hardware scenarios.
5. Compare results against the protocol, CSV files, plots, and videos.

## 12. Conclusion

The project completed the full chain from modular algorithms and dual-sensor protocols to PC scenario verification and a real STM32 hardware demonstration. RXNE interrupts, the static ring buffer, and bounded I²C recovery resolved the concurrent-reception and bus-recovery problems exposed during integration. CSV files, plots, unit tests, clean-workspace builds, and hardware videos together provide reviewable delivery evidence.

The system meets its objectives as an educational prototype and public demonstration project while retaining explicit limitations concerning production sensors, long-term reliability, output-circuit diagnostics, and complete controller failure. The defined project scope closed on 2026-12-09.

## Appendix: Main Delivery Links

- [Chinese main README](../README.md)
- [English main README](../README_EN.md)
- [Communication protocol](protocol_EN.md)
- [Embedded Build and Run Guide](../embedded/README_EN.md)
- [FMEA](fmea_EN.md)
- [Project Gantt chart](project_schedule_EN.md)
- [Final demonstration video](media/fcw_demo.mp4)
