import os
import sys
from pathlib import Path

PROJECT = Path(__file__).resolve().parents[2]

STACK = PROJECT / "third_party" / "as"

CONFIG = PROJECT / "autosar" / "configuration" / "rte.json"

if not STACK.exists():
    raise FileNotFoundError(STACK)

if not CONFIG.exists():
    raise FileNotFoundError(CONFIG)

sys.path.insert(0, str(STACK / "tools"))

os.chdir(STACK)

from generator.Rte import Gen

print("Starting BCM RTE generation")

Gen(str(CONFIG))

print("RTE generation completed")