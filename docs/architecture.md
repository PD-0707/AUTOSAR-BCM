# System architecture

## Application components

### Wiper control

Automatic and manual operating modes, rain-intensity
thresholds, range validation, stale-data detection,
motor-fault latching and controlled recovery.

Automatic requests:
- Below 10: OFF
- 10 to 34: INTERMITTENT
- 35 to 69: LOW
- 70 to 100: HIGH

Invalid automatic sensor input requests OFF.
Motor faults require a healthy motor condition and
an explicit reset request before recovery.

### Lighting control

OFF, ON and AUTO modes.

Automatic lighting uses hysteresis:
- Darkness threshold: 30
- Brightness threshold: 45
- Activation delay: 500 ms
- Deactivation delay: 2000 ms

Invalid automatic sensor data requests headlights ON.

### Door control

Four independent door inputs with 50 ms debounce,
100 ms stale-data supervision, moving-vehicle warnings,
interior-light hold and battery-saving logic.

Unknown door states are treated conservatively when
the vehicle is moving.

## Application integration

The BCM manager maps application inputs to RTE runtime
bindings, invokes the software components and aggregates
actuator outputs and diagnostic fault masks.

## ESP32 execution

- Fast task: 10 ms, door control and diagnostics.
- Slow task: 100 ms, wiper and lighting control.
- FreeRTOS mutex protects shared application state.
- GPIO and PWM provide physical demonstration outputs.

## Virtual ECU execution

The virtual platform integrates COM, PduR, CanIf,
CanTp, DCM, DEM, NvM, Fee, Fls and EcuM.

The BCM adapter receives virtual CAN inputs through
COM receive callouts, invokes application logic and
publishes actuator and diagnostic signals through COM.

The adapter decodes received payloads directly.
A complete generated COM-to-RTE mapping is not used.

## CAN messages

| CAN ID | Message | Nominal period |
|---|---|---|
| 0x200 | Sensor inputs | 100 ms |
| 0x201 | Driver inputs | 100 ms |
| 0x202 | Door inputs | 10 ms |
| 0x210 | Actuator status | 100 ms |
| 0x211 | Diagnostic status | 100 ms |
| 0x731 | Physical diagnostic request | On demand |
| 0x732 | Diagnostic response | On demand |

The final test harness uses faster input transmission
periods to reduce host scheduling sensitivity.

## UDS services

| SID | Service |
|---|---|
| 0x10 | Diagnostic Session Control |
| 0x14 | Clear Diagnostic Information |
| 0x19 | Read DTC Information |
| 0x22 | Read Data By Identifier |
| 0x3E | Tester Present |

DIDs:

- F200: Software identifier
- F201: Actuator status
- F202: Active application fault mask
- F203: Historical application fault mask

Application historical masks are RAM-based and separate
from persistent DEM records.

## Diagnostic memory

DEM records are connected to NvM, Fee and Fls on the
virtual platform.

Freeze-frame data captures rain intensity, ambient
light, door masks and actuator/mode context.

Restart persistence was demonstrated for the rain
range DTC and its freeze-frame records.

## Scheduling limitation

The virtual ECU uses the reference simulator scheduler.
Generated AUTOSAR OS configuration is preserved as
a separate configuration deliverable.
