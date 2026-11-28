# Verification report

## Final virtual ECU validation

- Total assertions: 95
- Passed: 95
- Failed: 0
- Process exit code: 0

Evidence:
- reports/bcm_validation.json
- reports/validation.log
- reports/final_build.log
- reports/esp32_build.log

## Diagnostic coverage

All 15 configured application diagnostic conditions
were injected and checked against corresponding
DEM DTCs.

Tests covered detection, fallback where applicable,
recovery, healthy monitoring, communication timeouts,
normal actuator behavior and negative UDS requests.

## Persistence experiment

DTC 0x900100 was injected using rain intensity 150.

Observed status:
- Active fault: 0x2F
- Recovered fault: 0x2E
- Cleared and completed healthy monitor: 0x00

Two freeze-frame records captured the invalid rain
reading and BCM operating context.

DTC and freeze-frame contents survived a virtual
ECU restart.

UDS service 0x14 cleared the diagnostic records.

## ESP32 timing experiments

Previously observed baseline measurements:

| Metric | Fast task | Slow task |
|---|---:|---:|
| Nominal period | 10 ms | 100 ms |
| Observed maximum jitter | 670 us | 179 us |
| Observed maximum execution | 19 us | 25 us |
| Deadline misses | 0 | 0 |

A separate 30 ms resource-holding experiment produced
390 deadline misses across 3885 fast-task executions.

This demonstrates the effect of shared-resource
blocking on periodic task execution.

These measurements were collected in earlier firmware
experiments, not during the final virtual ECU suite.

## Limitations

The final ESP32 check was a successful compilation,
not a complete rerun of physical hardware tests.

The virtual ECU suite is not exhaustive, does not
measure structural coverage and does not establish
AUTOSAR or functional safety compliance.
