
from pathlib import Path
import sys
import os
import importlib

PROJECT = Path(__file__).resolve().parents[2]

STACK = PROJECT / "third_party" / "as"

CONFIG = (
    PROJECT
    / "autosar"
    / "configuration"
    / "bsw"
)

sys.path.insert(0, str(STACK / "tools"))

os.chdir(STACK)

modules = ["Com", "CanIf", "PduR"]

for name in modules:

    print(f"\n===== Generating {name} =====")

    config_file = CONFIG / f"{name}.json"

    if not config_file.exists():
        raise FileNotFoundError(config_file)

    generator = importlib.import_module(
        f"generator.{name}"
    )

    generator.Gen(str(config_file))

    print(f"{name} generation returned")

print("\n===== GENERATED FILES =====")

gen_dir = CONFIG / "GEN"

for path in sorted(gen_dir.glob("*")):
    print(path.name)

print("\nBSW generation completed")
