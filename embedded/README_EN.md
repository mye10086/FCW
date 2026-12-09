[中文](README.md) | [English](README_EN.md)

# Embedded Build and Run Guide

This directory contains the two STM32CubeIDE projects used by the FCW demonstration system.

| Directory | Board | Role |
|---|---|---|
| `f446re_fcw` | NUCLEO-F446RE | Main FCW controller; receives radar and camera data and controls warning outputs |
| `f103rb_camera_simulator` | NUCLEO-F103RB | Camera frame simulator; transmits camera frames with selectable confidence over I²C |

Both projects use register-level code without an RTOS and do not contain CubeMX `.ioc` files. The core algorithms do not depend on STM32 HAL.

## Build Verification

Both projects were re-imported from this directory into a new STM32CubeIDE workspace and built successfully:

| Project | Result |
|---|---|
| `f446re_blink` | 0 errors, 0 warnings |
| `f103rb_blink` | 0 errors, 0 warnings |

The internal project names remain `f446re_blink` and `f103rb_blink`. These names are retained from the early hardware smoke tests and do not affect current functionality.

## Requirements

- STM32CubeIDE;
- NUCLEO-F446RE;
- NUCLEO-F103RB;
- CP2102N USB-to-UART adapter;
- Green, yellow, and red LEDs;
- Three-pin buzzer module;
- Two 4.7 kΩ resistors for I²C pull-ups;
- Jumper wires and Windows PowerShell.

## Import the Projects

Use a new CubeIDE workspace to avoid name conflicts with older projects.

1. Select `File → Import → General → Existing Projects into Workspace`.
2. Under `Select root directory`, choose the repository's `embedded` directory.
3. Select `f446re_blink` and `f103rb_blink`.
4. Do not select `Copy projects into workspace`; build directly from the repository sources.
5. Click `Finish`.
6. Right-click each project and select `Build Project`.

If the welcome page hides the project list, open `Window → Show View → Project Explorer`.

## Flash the Boards

1. Connect the computer to the target board through its on-board ST-LINK USB connector.
2. Right-click the target project and select `Debug As → STM32 C/C++ Application`, or use an existing debug configuration.
3. Wait for CubeIDE to flash the board and enter the debug view.
4. Resume execution, or leave the debugger and press the board reset button.
5. Repeat for the second board.

Do not copy the firmware into the ST-LINK virtual USB drive and do not format that virtual drive.

## Wiring

### F446RE Main Controller

| F446RE pin | Function | Connection |
|---|---|---|
| PA10 | USART1_RX, AF7 | CP2102N TXD |
| PB6 | I²C1_SCL | F103RB PB6, with a 4.7 kΩ pull-up to 3.3 V |
| PB7 | I²C1_SDA | F103RB PB7, with a 4.7 kΩ pull-up to 3.3 V |
| PB0 / A3 | Green LED | Green LED signal |
| PA6 / D12 | Yellow LED | Yellow LED signal |
| PA7 / D11 | Red LED | Red LED signal |
| PC7 / D9 | Buzzer control | Three-pin buzzer module signal |
| GND | Common ground | Common ground with F103RB, CP2102N, and external modules |

### F103RB Camera Simulator

| F103RB pin or component | Function |
|---|---|
| PB6 | I²C1_SCL |
| PB7 | I²C1_SDA |
| B1 USER / PC13 | Switches camera confidence between 80 and 20 |
| LD2 | Turns on after an I²C response to assist communication observation |

### Wiring Safety

- Wire the system while powered off and inspect the connections before applying power.
- Both boards, the CP2102N, and the external output modules must share a common ground.
- Connect the I²C pull-up resistors to 3.3 V, not 5 V.
- Only CP2102N TXD and GND are required. Do not interconnect its 5 V or 3.3 V power pins with the board power pins.
- Use a supply voltage appropriate for the buzzer module.

## Communication Parameters

### Radar UART

- USART1;
- Reception on PA10;
- 115200 bit/s;
- Eight data bits, no parity, one stop bit;
- Radar frame period of 50 ms;
- RXNE interrupt and a 64-byte static ring buffer.

### Camera I²C

- F446RE is the master and F103RB is the slave;
- Seven-bit slave address `0x30`;
- 100 kHz;
- PB6 is SCL and PB7 is SDA;
- The master implements bounded waits, error cleanup, and peripheral-reset recovery.

## Run

1. Complete the wiring and inspect the common ground and I²C pull-ups.
2. Start the F103RB and F446RE.
3. Open the repository root in Windows PowerShell.
4. Run the radar simulator, for example:

```powershell
powershell -ExecutionPolicy Bypass -File ".\tools\radar_simulator.ps1" -PortName COM9 -Scenario approach
```

Change `-PortName` if the adapter uses another serial port.

## Reproduce the Scenarios

| Scenario | Action | Expected result |
|---|---|---|
| Safe | Run `safe` | Green LED on |
| Caution | Run `caution` | Yellow LED steady on |
| Critical | Run `critical` | Red LED on and buzzer sounding continuously |
| Approaching target | Run `approach` | Output changes from safe to caution and then critical |
| Radar loss and recovery | Run `loss` | Yellow LED flashes rapidly after a timeout over 200 ms; normal warning resumes after recovery |
| Low camera confidence | Press B1 on the F103RB | Confidence switches between 80 and 20; at 20 the target is excluded from normal warnings |
| Camera loss and recovery | Temporarily stop and then restore F103RB responses | F446RE enters the fault state and automatically returns to normal operation after camera recovery |

A flashing yellow fault LED at startup is expected until valid data has been received from both sensors.

## Implementation Notes

- SysTick provides a 1 ms time base.
- The FCW task is scheduled every 10 ms.
- The UART interrupt only stores received bytes; frame parsing and FCW processing run in the main loop.
- All communication buffers have fixed sizes and static storage.
- Neither `malloc`, `free`, nor an RTOS is used.
- The PC and F446RE core algorithm and protocol modules were compared file by file and are identical.
