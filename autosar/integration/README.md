# AUTOSAR stack integration

This directory preserves the project-specific
integration of the upstream autoas/as stack.

- stack_version.json: upstream repository and commit
- autoas_bcm.patch: modifications to tracked upstream files
- BCM/: active BCM adapter and BSW configuration
- generated_snapshot/: generated configuration snapshot
- Bcm_OsTasks.cpp: AUTOSAR OS integration skeleton

The patch includes application registration, simulator
compatibility changes, RTE generator adjustments,
virtual CAN backend configuration and a BCM-specific
DEM monitor-completion correction.

The AUTOSAR OS skeleton is not part of the verified
virtual ECU execution path.

Earlier configuration scripts are retained for
development history. Do not blindly rerun historical
registration or patch scripts over the final setup.
