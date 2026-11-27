# AUTOSAR-BCM Verification Report

## Milestone 1: Wiper Functional Verification

Target: ESP32 DevKit V1
Framework: Arduino / PlatformIO
Test date: 27 November 2026
Control cycle: Simulated 100 ms

| Test Group | Passed | Failed |
|---|---:|---:|
| Initialization | 2 | 0 |
| Automatic control | 4 | 0 |
| Motor fault and recovery | 6 | 0 |
| Manual restart interlock | 3 | 0 |
| Rain sensor failure | 4 | 0 |
| Rain sensor recovery | 4 | 0 |
| Total | 23 | 0 |

Overall Result: PASS

Limitations:
- Simulated sensor inputs and motor feedback.
- Physical actuator control not verified.
- Real-time scheduling not verified.
- AUTOSAR RTE and BSW integration pending.

## Milestone 2: Advanced Wiper Verification

Target: ESP32 DevKit V1
Date: 27 November 2026

Total assertions: 94
Passed: 94
Failed: 0
Pass rate: 100%

Verified:
- Threshold boundary conditions
- Sensor freshness and timeout monitoring
- Diagnostic reset robustness
- Duplicate sample rejection
- Recovery debouncing
- Simultaneous fault handling
- Startup restart interlock
- Invalid operating mode handling
- 32-bit timestamp rollover

Overall Result: PASS

Scope: On-target application testing with simulated
inputs and simulated time.
AUTOSAR runtime integration remains pending.

## Milestone 3 — Lighting Controller Verification

Target: ESP32 DevKit V1

- Wiper regression: 94/94 assertions passed.
- Lighting verification: 88/88 assertions passed.
- Combined result: 182/182 assertions passed.

Verified lighting functionality:
- Initialization
- Hysteresis boundaries
- Asymmetric temporal filtering
- Interrupted transitions
- Sensor range and freshness diagnostics
- Fault fallback and recovery
- Mode arbitration
- Timestamp rollover

Scope:
On-target functional verification using simulated
sensor inputs and injected timestamps.
Physical actuator operation, real-time scheduling,
AUTOSAR runtime integration and HIL remain pending.