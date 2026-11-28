
from pathlib import Path
import re

PROJECT = Path(__file__).resolve().parents[2]

reference = (
    PROJECT
    / "third_party/as/app/app/config/Com/CAN0.dbc"
)

target = (
    PROJECT
    / "autosar/configuration/BCM.dbc"
)

destination = (
    PROJECT
    / "autosar/configuration/bsw/BCM.dbc"
)

ref_text = reference.read_text(encoding="utf-8-sig")
bcm_text = target.read_text(encoding="utf-8-sig")

# Reuse the header from the working DBC.
ref_match = re.search(r"(?m)^BU_\s*:", ref_text)

# Preserve our BCM nodes, messages and signals.
bcm_match = re.search(r"(?m)^BU_\s*:", bcm_text)

if not ref_match or not bcm_match:
    raise RuntimeError("DBC node declaration missing")

header = ref_text[:ref_match.start()]
body = bcm_text[bcm_match.start():]

fixed = header + body.rstrip() + "\n\n"

backup = target.with_suffix(".dbc.backup")

if not backup.exists():
    backup.write_bytes(target.read_bytes())

target.write_text(fixed, encoding="utf-8")
destination.write_text(fixed, encoding="utf-8")

print("DBC normalization completed")
print("Messages:", len(re.findall(r"(?m)^BO_ ", fixed)))
print("Signals:", len(re.findall(r"(?m)^\s+SG_ ", fixed)))
print("Trailing newline:", fixed.endswith("\n"))
print("Backup:", backup.name)
