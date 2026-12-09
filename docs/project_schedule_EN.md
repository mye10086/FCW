# FCW Project Gantt Chart

## 1. Project Status

The FCW (Forward Collision Warning) project completed its defined deliverables and closed on **2026-12-09**.

- Every task included in the project scope is complete.
- A PPT presentation is not included in the deliverables.
- Improvement suggestions in the risk analysis explain system limitations and are not unfinished tasks.
- Early activities use milestone dates supported by available records; precise start and end dates have not been invented.

## 2. Gantt Chart

```mermaid
gantt
    title FCW Project Delivery Gantt Chart - Closed
    dateFormat  YYYY-MM-DD
    axisFormat  %m-%d

    section Project Milestones
    Requirements and modular PC baseline and GitHub repository :done, m1, 2026-12-02, 1d
    Concurrent UART reception diagnosis and fix                :done, m2, 2026-12-08, 1d
    Four-scenario evidence and embedded reproduction           :done, m3, 2026-12-09, 1d
    Demonstration video and independent scenario clips         :done, m4, 2026-12-09, 1d
    System architecture and detailed communication protocol    :done, m5, 2026-12-09, 1d
    FMEA and project Gantt chart                               :done, m6, 2026-12-09, 1d
    Project acceptance and delivery closure                    :done, m7, 2026-12-09, 1d
```

## 3. Completion Table

| Stage | Completion date | Status | Main outputs |
|---|---|---|---|
| Requirements, modular PC baseline, and repository setup | 2026-12-02 | Complete | FCW core modules, protocol interfaces, scheduling framework, and public GitHub repository |
| UART and blocking-I²C concurrency debugging | 2026-12-08 | Complete | RXNE interrupt, static 64-byte ring buffer, and repetition of the same acceptance test |
| Scenario evidence and embedded integration | 2026-12-09 | Complete | Four-scenario CSV/PNG files, 12/12 passing tests, and both projects at 0 errors and 0 warnings |
| Hardware demonstration media | 2026-12-09 | Complete | Final demonstration video, three independent scenario clips, and cover image |
| System architecture and protocol documentation | 2026-12-09 | Complete | Chinese and English architecture diagrams and bilingual UART/I²C/CRC/timeout/recovery documentation |
| FMEA and project Gantt chart | 2026-12-09 | Complete | Risk analysis, evidence limitations, and complete project-closure record |
| Project acceptance and delivery closure | 2026-12-09 | Complete | Code, documents, media, and reproduction materials organized in the repository |

## 4. Delivery Checklist

### 4.1 PC and Algorithms

- [x] Modular FCW core algorithms completed.
- [x] UART and I²C protocol parsing completed.
- [x] Ten-millisecond time-triggered scheduling and sensor-health monitoring completed.
- [x] All 12/12 CTest tests passed.
- [x] CSV export available for all four scenarios.
- [x] Distance, TTC, confidence, and warning-state plots generated and reviewed.

### 4.2 Embedded Systems

- [x] F446RE FCW main-controller project added to the repository.
- [x] F103RB camera-simulator project added to the repository.
- [x] Both CubeIDE projects imported and built in a clean workspace.
- [x] Both projects build with 0 errors and 0 warnings.
- [x] Continuous approach, sensor loss and recovery, and confidence-change scenarios reproduced.
- [x] Bilingual documentation provided for wiring, power, common ground, pins, and communication parameters.

### 4.3 Documents and Media

- [x] Chinese and English main README files completed.
- [x] Chinese and English system architecture diagrams completed.
- [x] Chinese and English communication-protocol documentation completed.
- [x] FMEA completed.
- [x] Project Gantt chart completed with every item closed.
- [x] Final demonstration video is shorter than three minutes.
- [x] Three independent hardware scenario clips archived.
- [x] A PPT presentation is excluded from the project deliverables.

## 5. Project Scope Closure

This delivery is bounded by reproducible PC simulation, a two-board embedded demonstration, test evidence, system documentation, and demonstration videos. PPT, CAN, OLED, adjacent-lane filtering, and other extensions are neither part of the completed scope nor listed as pending work.
