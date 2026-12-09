# FCW Failure Mode and Effects Analysis

## 1. Purpose

This document performs an FMEA (Failure Mode and Effects Analysis) for the educational FCW (Forward Collision Warning) prototype to:

- identify potential failures in sensing, communication, scheduling, algorithms, and warning outputs;
- document existing prevention, detection, and recovery measures;
- prioritize residual risks;
- provide traceable material for project risk review and delivery assessment.

The analysis covers an educational demonstration prototype. It does not represent a production system or claim compliance with automotive functional-safety standards such as ISO 26262.

## 2. Scope

The system boundary includes:

1. the PowerShell radar simulator, CP2102N, and UART receive path;
2. the NUCLEO-F103RB camera simulator and I²C link;
3. protocol parsing, data fusion, TTC calculation, health monitoring, and the state machine on the NUCLEO-F446RE;
4. the green, yellow, and red LEDs and the buzzer;
5. PC-based scenario export, CSV files, plots, and unit tests.

Mechanical hardware, production camera algorithms, internal diagnostics of a real millimeter-wave radar, and vehicle braking actuators are outside the system boundary.

## 3. Scoring Method

The RPN (Risk Priority Number) is calculated as follows:

```text
RPN = S × O × D
```

### 3.1 Severity S

| Score | Criterion |
|---:|---|
| 1 | No significant functional impact; only logging or display anomalies |
| 2 | Minor degradation without impact on the primary warning logic |
| 3 | False warnings, partial loss of function, or misleading demonstration results |
| 4 | Delayed warnings, missing warnings, or transition to the system-fault state |
| 5 | Potentially no effective warning when required, or complete controller failure |

### 3.2 Occurrence O

| Score | Criterion |
|---:|---|
| 1 | Very rare; strong prevention exists and the failure has not been observed |
| 2 | Unlikely; normally requires a specific abnormal condition |
| 3 | Occasional; may occur under wiring, timing, or environmental disturbances |
| 4 | Frequent; can be triggered by normal handling or common disturbances |
| 5 | Very frequent; repeatedly occurs during normal operation |

No long-term road trials or statistical data are available. O is therefore a qualitative estimate based on debugging experience rather than a measured failure rate.

### 3.3 Detection D

| Score | Criterion |
|---:|---|
| 1 | Existing mechanisms almost always detect the failure promptly and provide a clear fault output |
| 2 | Relatively easy to detect through existing states, logs, or tests |
| 3 | Requires dedicated tests, plot inspection, or measurements |
| 4 | Primarily relies on manual observation, with no direct runtime diagnosis |
| 5 | Normally cannot be detected by the system itself |

A higher D score means that detection is more difficult. RPN is used only to prioritize risk review. High-severity items still require separate review even when their RPN is low.

## 4. FMEA Table

The scores represent the current risk assessment of the prototype. The final column contains risk-verification and improvement suggestions. These measures are not claimed as implemented features and do not constitute additional delivery tasks for this project.

| ID | Failure mode and possible causes | Local and system effects | Existing prevention, detection, or recovery | S | O | D | RPN | Risk verification and improvement suggestions |
|---|---|---|---|---:|---:|---:|---:|---|
| F-01 | Radar UART data interruption caused by a loose cable, stopped transmitter, or incorrect receiver configuration | Radar health becomes invalid and normal warning generation is unavailable | No valid data for more than 200 ms triggers the system-fault state and fast yellow LED flashing; a radar-loss and recovery scenario is available | 4 | 3 | 1 | 12 | Check fault-entry and recovery timing and confirm that stale states are not retained after recovery |
| F-02 | Camera I²C non-response caused by slave reset, address mismatch, or a bus fault | Camera health becomes invalid and the system enters the fault state | Bounded waits, rapid AF detection, STOP generation, error cleanup, and I²C1 peripheral reset and reinitialization; a camera-loss and recovery scenario is available | 4 | 3 | 1 | 12 | Repeat slave-reset and recovery tests and record whether the bus becomes stuck |
| F-03 | UART bytes lost during blocking I²C waits because the main loop cannot read the receive register promptly | Fewer complete frames or checksum failures, potentially delaying warnings and causing a system fault | USART1 uses RXNE interrupts; the ISR only writes to a static 64-byte ring buffer, while parsing and calculation run in the main loop | 5 | 3 | 2 | 30 | Transmit 50 ms radar frames for an extended period during continuous camera communication and count valid and invalid complete frames; code analysis must not be described as direct ORE measurement |
| F-04 | Corrupted UART or I²C frames caused by interference, CRC errors, invalid headers, or illegal fields | Accepted corrupt data could produce an incorrect TTC; sustained rejection triggers a sensor fault | Fixed headers, length checks, field-range checks, and CRC-8; invalid frames do not update valid data | 4 | 2 | 1 | 8 | Add tests for bit flips, invalid headers, invalid lengths, and consecutive corrupted frames |
| F-05 | Radar-distance spikes, jumps, or abnormal values | Abnormal values entering the five-point moving average may disturb TTC and cause false or short-term abnormal warnings | Distance uses a five-point moving average; TTC uses filtered distance and closing speed | 4 | 3 | 3 | 36 | Add tests for isolated spikes, consecutive abnormal samples, distance steps, and filter delay; clamping or outlier rejection requires a separate requirements-change assessment |
| F-06 | Camera confidence near the threshold or fluctuating around it | Target participation may change repeatedly and affect the warning state | Confidence is limited to 0–100; targets below 30 do not participate in normal warnings; an 85→29→80 scenario is available | 3 | 2 | 2 | 12 | Verify boundary behavior at confidence values 29 and 30; hysteresis requires a separate requirements-change assessment |
| F-07 | Excessive main-loop or peripheral waiting prevents the 10 ms schedule from executing as expected | Sensor-timeout decisions, state updates, and warning outputs may be delayed | SysTick provides a 1 ms time base; the main loop uses time-triggered scheduling; I²C uses bounded waits and rapid error exits | 5 | 2 | 3 | 30 | Record worst-case main-loop execution time or measure scheduling jitter through GPIO toggling, focusing on concurrent I²C faults and high UART load |
| F-08 | LED or buzzer wiring, GPIO, or device failure | The software warning state is correct, but an external observer cannot see or hear the warning | Outputs were checked during hardware scenario demonstrations; software states can be exported for cross-checking | 5 | 2 | 4 | 40 | Check the three LEDs and buzzer before demonstrations; power-on output self-tests are a potential improvement, and no output-circuit diagnostics are currently claimed |
| F-09 | Complete F446RE power loss, reset, or loss of common ground | The controller cannot calculate; during complete power loss, even the fault LED may remain off | Wiring checks plus common-ground and power-supply constraints; sensor loss is detectable while the controller remains powered | 5 | 2 | 5 | 50 | Document the limitation that fault indication cannot be guaranteed after complete controller failure; inspect wiring while unpowered and do not add unverified circuitry |
| F-10 | Missing I²C pull-ups, incompatible voltage levels, or reversed SCL and SDA | Communication fails continuously and camera data becomes unavailable | PB6 and PB7, two 4.7 kΩ pull-ups to 3.3 V, and a common ground are used; communication failure triggers the system-fault state | 4 | 2 | 1 | 8 | Inspect wiring and pull-ups while unpowered; never interconnect CP2102 and development-board power pins |
| F-11 | Zero or negative closing speed or abnormal input produces no finite positive TTC | Without explicit handling, division by zero, invalid values, or incorrect warnings could occur | TTC includes a status field; invalid values are left blank in CSV rather than written as zero; warning logic incorporates the validity state | 4 | 2 | 2 | 16 | Check zero speed, receding targets, very small positive speeds, and boundary behavior at TTC = 2.0 s and 4.0 s |

## 5. Risk Priorities

The principal risks in descending RPN order are:

1. **F-09 Complete controller failure — RPN 50.** The system boundary explicitly excludes an independent safety backup, and fault indication cannot be guaranteed after complete controller failure.
2. **F-08 Physical warning-output failure — RPN 40.** Hardware demonstrations verify output behavior during those demonstrations but cannot prove that the output circuits will never fail.
3. **F-05 Distance anomalies and filtering effects — RPN 36.** The five-point moving average suppresses some fluctuations but also introduces response delay.
4. **F-03 Concurrent UART reception — RPN 30.** The interrupt and static-buffer structure resolved the reproducible complete-frame reception problem.
5. **F-07 Scheduling real-time behavior — RPN 30.** The 10 ms time-triggered schedule and bounded waits reduce blocking risk but do not constitute a formal real-time guarantee.

F-01 and F-02 have lower RPN values but severity scores of 4. Both were checked at system level through their corresponding loss-and-recovery scenarios.

## 6. Available Evidence and Traceability

| Evidence | Supported conclusion | What the evidence alone does not prove |
|---|---|---|
| 12/12 PC unit tests passed | Tested modules pass the specified test cases | Safe hardware operation under all conditions or complete boundary coverage |
| Four-scenario CSV files and plots | Changes in distance, TTC, confidence, health states, and warning states can be reviewed | Long-term reliability or statistical failure rates |
| Continuous-approach hardware video | The three warning indications change with the scenario | Permanent immunity of the LEDs or buzzer to physical failure |
| Radar-loss and recovery evidence | Radar timeout is detectable and operation resumes after recovery | Recovery under every possible duration or bus load |
| Camera-reset and recovery test | The I²C error-detection and reinitialization path operates | Recovery from every possible electrical I²C fault |
| Confidence-change evidence | Low-confidence suppression and recovery match the specified scenario | A relationship between real-camera confidence and recognition accuracy |
| Both CubeIDE projects build with 0 errors and 0 warnings | Repository sources can be reproduced in a clean workspace | Error-free compilation implies fault-free runtime behavior |

## 7. Engineering Debugging Case Record

The investigation of F-03 is archived as the following sequence:

```text
Observed symptom → two-level isolation using any received byte versus a complete valid frame
→ code-structure analysis → RXNE interrupt and static ring buffer
→ repetition of the same acceptance test
```

No direct USART1 ORE flag or dropped-byte count was recorded. The conclusion is therefore a diagnosis based on code structure and comparative experiments, not a register-level measurement proving ORE.

## 8. Review Record

| Item | Status |
|---|---|
| Analysis scope | Limited to the educational and demonstration prototype |
| Scoring basis | Defined; O is a qualitative estimate |
| Existing measures and improvement suggestions | Described separately |
| Available test evidence | Linked to repository CSV files, plots, videos, and build results |
| Project closure | Risk suggestions are analytical records and are not converted into delivery tasks |
