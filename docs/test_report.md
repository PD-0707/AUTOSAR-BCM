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