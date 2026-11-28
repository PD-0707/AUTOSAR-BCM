from pathlib import Path
import subprocess
import shutil
import json

root = Path(__file__).resolve().parents[1]

integration = root / "autosar/integration"

meta = json.loads(
    (integration / "stack_version.json")
    .read_text(encoding="utf-8")
)

stack = root / "third_party/as"

def run(*args):
    subprocess.run(args, check=True)

if stack.exists():
    raise SystemExit(
        "Existing stack detected. "
        "Restoration stopped to protect working files."
    )

stack.parent.mkdir(parents=True, exist_ok=True)

run(
    "git", "clone",
    meta["repository"], str(stack)
)

run(
    "git", "-C", str(stack),
    "checkout", "--detach", meta["commit"]
)

patch = integration / "autoas_bcm.patch"

run(
    "git", "-C", str(stack),
    "apply", "--check", str(patch)
)

run(
    "git", "-C", str(stack),
    "apply", str(patch)
)

shutil.copytree(
    integration / "BCM",
    stack / "app/app/config/BCM",
    dirs_exist_ok=True
)

shutil.copytree(
    integration / "generated_snapshot",
    root / "autosar/configuration/GEN",
    dirs_exist_ok=True
)

print("PASS: Stack integration restored")
print("Install required upstream build dependencies.")
print("See docs/build.md before building.")

