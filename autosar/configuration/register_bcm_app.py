
from pathlib import Path
import shutil

PROJECT = Path(__file__).resolve().parents[2]
STACK = PROJECT / "third_party/as"
APP = STACK / "app/app"

SOURCE = PROJECT / "autosar/configuration/bsw"
DEST = APP / "config/BCM"

DEST.mkdir(parents=True, exist_ok=True)

for name in [
    "BCM.dbc",
    "Com.json",
    "CanIf.json",
    "PduR.json"
]:
    shutil.copy2(SOURCE / name, DEST / name)
    print("Copied:", name)

# Initially build communication without diagnostics.
# CanTp and DCM will be added in Hour 8.

import json

path = DEST / "CanIf.json"
cfg = json.loads(path.read_text())

for network in cfg["Networks"]:
    network["RxPdus"] = []
    network["TxPdus"] = []

path.write_text(json.dumps(cfg, indent=4))

path = DEST / "PduR.json"
cfg = json.loads(path.read_text())
cfg["Routines"] = []
path.write_text(json.dumps(cfg, indent=4))

sconscript = APP / "SConscript"

original = sconscript.read_text(encoding="utf-8")

marker = "# BCM APPLICATION INTEGRATION"

addition = '''

# BCM APPLICATION INTEGRATION

@register_application
class ApplicationBcmApp(ApplicationApp):

    def config(self):

        self.libsForApp = {
            "Com": Glob("config/BCM/Com.json"),
            "CanIf": Glob("config/BCM/CanIf.json"),
            "PduR": Glob("config/BCM/PduR.json"),
        }

        super().config()

        self.Append(
            CPPDEFINES=[
                "USE_CAN",
                "USE_STD_DEBUG"
            ]
        )

        self.LIBS.append("Simulator")

        self.source += Glob("config/BCM/*.c")

'''

backup = APP / "SConscript.bcm_backup"

if not backup.exists():
    shutil.copy2(sconscript, backup)

if marker not in original:
    sconscript.write_text(
        original + addition,
        encoding="utf-8"
    )
    print("BcmApp registered")
else:
    print("BcmApp already registered")

print("BCM application configuration ready")
