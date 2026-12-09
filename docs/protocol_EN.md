[中文](protocol.md) | [English](protocol_EN.md)

# FCW Communication Protocol Specification

This document defines the radar UART and camera I²C frames used by the current FCW demonstration system. Protocol implementations are located under `protocol/`, and the PC and F446RE builds use identical protocol sources.

See the [System Architecture Diagram](images/fcw_architecture.png) for the complete data path.

## 1. General Conventions

- Multi-byte integers use **big-endian** byte order, with the most significant byte transmitted first.
- Every frame ends with one CRC-8 byte.
- The trailing CRC byte itself is excluded from the CRC calculation.
- Only complete frames that pass validation update the corresponding sensor data and health state.
- Invalid targets, CRC errors, and timeouts are not used as valid inputs for normal warning decisions.

### 1.1 CRC-8 Parameters

| Parameter | Value |
|---|---|
| Polynomial | `0x07` |
| Initial value | `0x00` |
| Input reflection | No |
| Output reflection | No |
| Final XOR value | `0x00` |

## 2. Radar UART Protocol

### 2.1 Physical and Serial Parameters

| Item | Configuration |
|---|---|
| Transmitter | Windows PowerShell radar simulator |
| Adapter | CP2102N USB-to-UART converter |
| Receiver | F446RE USART1 on PA10 |
| Baud rate | 115200 bit/s |
| Data format | Eight data bits, no parity, one stop bit |
| Frame period | 50 ms |
| Frame length | 9 bytes |

### 2.2 Frame Format

| Byte | Field | Type | Description |
|---:|---|---|---|
| 0 | Header | `uint8_t` | Fixed at `0xAA` |
| 1 | Target ID | `uint8_t` | `0` indicates an invalid target |
| 2–5 | Distance | `uint32_t` | Millimetres, big-endian |
| 6–7 | Closing speed | `int16_t` | Millimetres per second, big-endian |
| 8 | CRC-8 | `uint8_t` | Covers bytes 0–7 |

After converting distance and closing speed to metres and metres per second, TTC is calculated for a valid target with positive closing speed:

```text
TTC = distance_m / closing_speed_mps
```

A target with zero or negative closing speed is not interpreted as an approaching collision risk, and its TTC is marked invalid.

### 2.3 Verified Examples

| Complete frame | Distance | Closing speed | TTC | Normal output |
|---|---:|---:|---:|---|
| `AA 01 00 00 EA 60 27 10 38` | 60 m | 10 m/s | 6 s | Safe |
| `AA 01 00 00 75 30 27 10 98` | 30 m | 10 m/s | 3 s | Caution |
| `AA 01 00 00 27 10 27 10 0B` | 10 m | 10 m/s | 1 s | Critical |

The CRC values in these frames were recalculated and confirmed as `0x38`, `0x98`, and `0x0B`, respectively.

### 2.4 Embedded Reception Path

```text
USART1 RXNE interrupt
    → 64-byte static ring buffer
    → Main loop drains the buffer
    → radar_protocol byte-by-byte parsing
    → CRC-8 validation
    → Radar data and health-state update
```

The interrupt service routine only stores received bytes. It does not perform frame parsing, floating-point calculations, or FCW decisions. This avoids the real-time risk associated with combining blocking I²C operations with byte-at-a-time UART polling.

## 3. Camera I²C Protocol

### 3.1 Bus Parameters

| Item | Configuration |
|---|---|
| Master | F446RE I²C1 |
| Slave | F103RB I²C1 |
| Seven-bit slave address | `0x30` |
| Bus speed | 100 kHz |
| SCL | PB6 on both boards |
| SDA | PB7 on both boards |
| Pull-ups | 4.7 kΩ to 3.3 V on each signal |
| Frame length | 4 bytes |

### 3.2 Frame Format

| Byte | Field | Type | Description |
|---:|---|---|---|
| 0 | Header | `uint8_t` | Fixed at `0xBB` |
| 1 | Confidence | `uint8_t` | Valid range 0–100 |
| 2 | Lane-line flag | `uint8_t` | `0` for absent, `1` for present |
| 3 | CRC-8 | `uint8_t` | Covers bytes 0–2 |

The camera provides no distance measurement, so radar and camera distances are not weighted together. Confidence determines whether the camera target participates in normal warning decisions. A target with confidence below 30 is excluded.

### 3.3 Verified Examples

| Complete frame | Confidence | Lane-line flag | Processing result |
|---|---:|---:|---|
| `BB 50 01 0D` | 80 | Present | Participates in normal warning decisions |
| `BB 3C 01 04` | 60 | Present | Participates in normal warning decisions |
| `BB 14 01 02` | 20 | Present | Low confidence; target excluded from normal warnings |

The CRC values in these frames were recalculated and confirmed as `0x0D`, `0x04`, and `0x02`, respectively.

### 3.4 Error Recovery

The I²C master implements:

- Bounded waits to prevent indefinite main-loop blocking;
- Early AF (Acknowledge Failure) detection during the address phase;
- STOP generation and error-state cleanup after a failure;
- I²C1 peripheral reset through RCC followed by reinitialisation;
- Automatic recovery after the camera responds again, without manually resetting the F446RE.

## 4. Health Monitoring and State Outputs

### 4.1 Timing Parameters

| Parameter | Value |
|---|---:|
| FCW scheduling period | 10 ms |
| Radar frame period | 50 ms |
| Sensor timeout threshold | Over 200 ms |
| Fault yellow-LED flash interval | 100 ms |

### 4.2 Processing Rules

- If either sensor has no valid data for over 200 ms, the system enters the sensor-fault state.
- Single-sensor degraded operation is not used.
- During a fault, the yellow LED flashes rapidly and the buzzer remains off.
- After valid frames resume, sensor health and normal warning behaviour recover automatically.
- Under normal conditions, TTC > 4.0 s is safe, 2.0 s < TTC ≤ 4.0 s is caution, and TTC ≤ 2.0 s is critical.
- In the critical state, the red LED is on and the buzzer sounds continuously.

## 5. Regression and Evidence

- Twelve PC unit tests cover protocols, CRC, core algorithms, and output mapping.
- Four PC scenarios export CSV histories and generate distance, TTC, confidence, and alarm-state plots.
- Three hardware videos demonstrate the approaching target, loss and recovery, and confidence-change scenarios.
- Both F446RE and F103RB projects were imported into a clean CubeIDE workspace and built with 0 errors and 0 warnings.
