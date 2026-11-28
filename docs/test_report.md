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
## Milestone 4 — Door Controller Verification

Target: ESP32 DevKit V1

Results:
- Wiper controller: 94/94 PASS
- Lighting controller: 88/88 PASS
- Door controller: 78/78 PASS
- Combined: 260/260 PASS

Verified door functionality:
- Startup initialization
- Independent four-door debouncing
- Switch bounce rejection
- Duplicate sample rejection
- Excessive sample gap handling
- Bitmask aggregation
- Sensor range and freshness diagnostics
- Door-ajar warning
- Interior light retention
- Reopening and timer cancellation
- Battery-saving timeout and rearming
- Timestamp rollover

Scope:
On-target functional verification using simulated
inputs and deterministic timestamp injection.
Physical hardware validation, scheduling,
system integration and AUTOSAR runtime are pending.

## Milestone 5 — Real-Time Scheduling Validation

Platform: ESP32 DevKit V1
Scheduler: FreeRTOS
Fast task: 10 ms, priority 3
Slow task: 100 ms, priority 2
Synchronization: FreeRTOS mutex

### Baseline
- Fast task executions: 11,990
- Slow task executions: 1,199
- Fast maximum observed duration: 19 us
- Slow maximum observed duration: 25 us
- Recorded deadline misses: 0

### Experiment A: Computational interference
- Injected load: 15 ms outside mutex
- Fast task executions: 30,156
- Fast maximum observed duration: 15 us
- Slow maximum observed duration: 15,026 us
- Recorded deadline misses: 0

### Experiment B: Shared-resource blocking
- Injected load: 30 ms inside mutex
- Fast task executions: 3,885
- Fast maximum observed duration: 20,337 us
- Fast deadline misses: 390
- Deadline miss rate: 10.04%
- Slow deadline misses: 0
- Catch-up execution observed

### Conclusion
Priority-based preemption alone does not guarantee
deadline compliance when tasks share resources.

Long mutex holding durations can cause high-priority
tasks to miss deadlines.

### Limitations
Simulated sensor inputs.
Approximate release-time tracking.
Observed timing, not formally established WCET.
Timing faults not yet integrated into BCM diagnostics.