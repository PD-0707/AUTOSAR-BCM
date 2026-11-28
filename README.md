# AUTOSAR-BCM

## Automotive Body Control Module

An embedded automotive Body Control Module implementing
wiper control, automatic lighting, door monitoring,
fault diagnostics and recovery using shared application
logic across an ESP32 target and an AUTOSAR Classic-based
virtual ECU.

![Language](https://img.shields.io/badge/Language-C%2FC%2B%2B-blue)
![Platform](https://img.shields.io/badge/Platform-ESP32-blue)
![RTOS](https://img.shields.io/badge/RTOS-FreeRTOS-green)
![Validation](https://img.shields.io/badge/Virtual%20Validation-95%2F95-brightgreen)

## Project highlights

- Three automotive software components: wiper, lighting
  and door control.
- AUTOSAR ARXML component, interface, datatype and
  composition descriptions.
- Generated RTE interfaces with custom runtime bindings.
- Generated AUTOSAR OS configuration.
- Integration of an existing AUTOSAR-based BSW stack.
- Virtual CAN communication using DBC-defined messages.
- ISO-TP diagnostic transport and UDS services.
- Fifteen configured diagnostic events.
- Fault detection, degraded operation and recovery.
- Freeze-frame and extended-data retrieval.
- Persistent DTC storage across virtual ECU restarts.
- ESP32 FreeRTOS execution with 10 ms and 100 ms tasks.
- Automated Python virtual ECU validation.

## Architecture

```mermaid
flowchart TD
    A[Wiper SWC] --> D[RTE interfaces]
    B[Lighting SWC] --> D
    C[Door SWC] --> D
    D --> E[ESP32 implementation]
    D --> F[Virtual ECU implementation]
    E --> G[FreeRTOS tasks]
    G --> H[GPIO and PWM drivers]
    F --> I[COM PduR CanIf]
    F --> J[DCM DEM CanTp]
    J --> K[NvM Fee Fls]
    I --> L[Virtual CAN]
    J --> L
    L --> M[Python vehicle and diagnostic tester]
```

## Validation results

| Verification | Successful assertions |
|---|---:|
| Wiper controller | 94/94 |
| Lighting controller | 88/88 |
| Door controller | 78/78 |
| BCM integration | 79/79 |
| UDS smoke testing | 9/9 |
| Initial fault injection | 9/9 |
| Final virtual ECU validation | 95/95 |

These results were collected across development milestones.
They include overlapping checks and do not represent
unique test cases or exhaustive coverage.

The final consolidated virtual ECU suite passed all
95 assertions with zero failures.

All 15 configured diagnostic events were exercised.

Additional demonstrations:

- DTC and freeze-frame persistence across restart.
- Diagnostic clearing and monitor completion.
- Negative UDS response handling.
- Successful ESP32 firmware compilation.
- FreeRTOS timing and resource-contention experiments.

## Repository structure

```text
autosar/
    arxml/              AUTOSAR system descriptions
    configuration/      RTE, OS and BSW configuration
    integration/        Stack patches and BCM adapter
    swc/                Software component implementations
include/                Application interfaces
src/                    Controllers, drivers and services
hil/                    Virtual vehicle and diagnostic tests
reports/                Recorded validation evidence
docs/                   Technical documentation
tests/                  Requirements and fault matrix
```

The historical hil directory name is retained, but the
virtual ECU tests are software-in-the-loop tests rather
than physical hardware-in-the-loop validation.

## Build environment

- Windows
- Python 3.13
- GCC / MSYS2 UCRT64
- SCons
- PlatformIO
- Arduino ESP32 framework
- ESP32 DevKit V1

See [Build instructions](docs/build.md) for dependency
restoration and build commands.

## Documentation

- [Architecture](docs/architecture.md)
- [Requirements](docs/requirements.md)
- [Hardware BOM](docs/hardware_bom.md)
- [Pin mapping](docs/pin_mapping.md)
- [Validation report](docs/test_report.md)
- [Fault matrix](tests/fault_matrix.md)
- [Integration notes](autosar/integration/README.md)

## Scope and limitations

This is an educational engineering implementation,
not a production-qualified or certified automotive ECU.

The ESP32 executes FreeRTOS with custom hardware drivers.
The virtual ECU executes an existing AUTOSAR-based BSW
stack using its simulator platform.

AUTOSAR OS configuration was generated, but actual
AUTOSAR OS execution was not demonstrated.

Generated RTE interfaces use project-specific runtime
bindings rather than a complete production RTE.

Physical CAN, full ARXML schema conformance, production
diagnostic security, functional safety certification
and guaranteed power-loss resilience were not verified.

## Third-party attribution

The virtual BSW implementation uses the autoas/as project.
The upstream implementation remains subject to its
original licensing terms.

Project-specific modifications and integration files are
preserved separately under autosar/integration.


## System overview

![Functional block diagram](docs/images/block-diagram.svg)

The BCM processes simulated vehicle inputs, controls wiper, lighting and door functions, and aggregates diagnostic faults. The physical ESP32 demonstration uses switches and LEDs instead of automotive sensors and actuators.

## Control flow

![Control flowchart](docs/images/flowchart.svg)

Door monitoring runs nominally every 10 ms; wiper and lighting control run every 100 ms. Fault handling is controller-specific. The virtual ECU additionally reports events to DEM.

## Software architecture

![Software architecture](docs/images/architecture.svg)

The ESP32 and virtual ECU share application logic and RTE bindings but use separate execution environments. The virtual ECU integrates autoas/as BSW; the ESP32 uses FreeRTOS and custom drivers. Generated AUTOSAR OS configuration is not executed in the verified build.

## Live hardware demonstration

![ESP32 BCM breadboard prototype](docs/images/live-demo.png)

Physical prototype with ESP32, push buttons, jumper wires and LED actuator indicators. The photo documents the hardware setup, not physical CAN or full AUTOSAR execution.

## Verification highlights

| Metric | Result |
|---|---:|
| Final virtual ECU assertions | 95/95 |
| Failed assertions | 0 |
| Configured diagnostic events exercised | 15/15 |
| ESP32 firmware build | Successful |

See [validation evidence](reports/bcm_validation.json) and [test report](docs/test_report.md). Virtual tests are software-in-the-loop; production AUTOSAR compliance is not claimed.


## License

This integrated software project is released under
the GNU General Public License v3.0.

See [LICENSE](LICENSE) and
[Third-party notices](THIRD_PARTY_NOTICES.md).

The upstream autoas/as implementation is credited
to its original authors.

