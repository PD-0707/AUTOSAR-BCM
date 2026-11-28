# Third-Party Software and Attribution

## autoas/as

Upstream repository:
https://github.com/autoas/as

Upstream commit:
dfe6e073a6e00be742db5c0ace6688d103d275f7

Copyright (C) 2025 Parai Wang

Upstream licensing: GPLv3 or commercial license.

This project uses the GPLv3 licensing option.

## Project-specific contributions

- Automotive BCM application controllers
- ARXML component and interface configurations
- RTE runtime bindings
- BCM-specific BSW configuration and integration
- Virtual CAN and UDS validation
- Diagnostic event mapping and fault injection
- ESP32 FreeRTOS implementation
- System documentation and verification

## Upstream modifications

Project-specific changes to the upstream stack are
preserved in autosar/integration/autoas_bcm.patch.

These include application registration, simulator
compatibility changes, RTE generator adjustments,
virtual CAN backend configuration and a BCM-specific
DEM monitor-completion correction.

The modifications were developed in November 2026.

Original upstream copyright and licensing notices
remain applicable.

This project is not affiliated with, endorsed by,
or certified by AUTOSAR or the upstream developers.

Other third-party dependencies remain subject to
their respective licenses.
