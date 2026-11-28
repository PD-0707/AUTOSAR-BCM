# Build and reproduction instructions

## Dependencies

- Git
- Python 3.13
- SCons
- GCC through MSYS2 UCRT64
- PlatformIO
- Python packages ply and pycrc
- Upstream autoas/as build dependencies

The original Windows setup required additional upstream
dependency-download and compatibility work.

A clean-machine restoration has not been verified.

## Restore the stack

From a fresh repository checkout:

```powershell
python scripts/restore_stack.py
```

Do not run this over an existing working stack.

The restoration script checks out the recorded upstream
commit, applies the saved patch and restores the BCM
configuration and generated files.

It does not automatically install every upstream
dependency or guarantee successful dependency downloads.

## ESP32 build

```powershell
pio run
pio run -t upload
pio device monitor -b 115200
```

The verified environment used espressif32 7.0.1
and Arduino ESP32 framework 2.0.17.

## Virtual ECU build

```powershell
Push-Location third_party/as
python -m SCons --app=BcmApp --cpl=GCC -j2
Pop-Location
```

## Launch the virtual ECU

```powershell
Push-Location third_party/as
$env:AS_LOCAL_IP = "127.0.0.1"
.\build\nt\GCC\BcmApp\BcmApp.exe
```

Use a second terminal at the project root for tests.

## Validation

```powershell
python hil/bcm_final_validation.py
```

This test deliberately injects faults and clears
virtual ECU diagnostic records.

The result is written to reports/bcm_validation.json.

## Persistence testing

```powershell
python hil/bcm_persistence_test.py prepare
```

Restart the virtual ECU using the same working directory.

```powershell
python hil/bcm_persistence_test.py verify
python hil/bcm_persistence_test.py clear
```

The final command clears diagnostic records.

## Reproducibility limitations

The project preserves the working integration and
generated configuration snapshot. Upstream dependency
availability and a fresh-machine build remain unverified.
