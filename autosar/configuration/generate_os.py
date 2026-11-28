
from pathlib import Path
import sys
import os

PROJECT = Path(__file__).resolve().parents[2]

STACK = PROJECT / "third_party" / "as"

CONFIG = (
    PROJECT
    / "autosar"
    / "configuration"
    / "os.json"
)

if not STACK.exists():
    raise RuntimeError("AUTOSAR stack missing")

if not CONFIG.exists():
    raise RuntimeError("OS configuration missing")

sys.path.insert(
    0,
    str(STACK / "tools")
)

os.chdir(STACK)

from generator.Os import Gen

generated = Gen(str(CONFIG))

print("\nAUTOSAR OS generation completed")

for path in generated:
    print(path)

gen_dir = CONFIG.parent / "GEN"

for name in ["Os_Cfg.h", "Os_Cfg.c"]:
    path = gen_dir / name

    if not path.exists():
        raise RuntimeError(
            f"Missing generated file: {name}"
        )

    print("Verified:", name)
