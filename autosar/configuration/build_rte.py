
Import("env")

from pathlib import Path

project = Path(env.subst("$PROJECT_DIR"))

generated = project / "autosar/configuration/GEN"
swc = project / "autosar/swc"

components = [
    "WiperControl",
    "LightingControl",
    "DoorControl",
]

required = [
    generated / "Rte_Type.h",
    generated / "Bcm_RteRuntime.h",
    generated / "Bcm_RteRuntime.cpp",
]

for component in components:
    required.append(
        generated / f"Rte_{component}.h"
    )

    required.append(
        swc / f"{component}.cpp"
    )

for path in required:
    if not path.exists():
        raise RuntimeError(
            f"Missing AUTOSAR file: {path}"
        )

env.BuildSources(
    "$BUILD_DIR/autosar_runtime",
    str(generated),
    src_filter=["+<Bcm_RteRuntime.cpp>"]
)

env.BuildSources(
    "$BUILD_DIR/autosar_swc",
    str(swc),
    src_filter=[
        f"+<{component}.cpp>"
        for component in components
    ]
)

print("AUTOSAR multi-SWC build integration enabled")
