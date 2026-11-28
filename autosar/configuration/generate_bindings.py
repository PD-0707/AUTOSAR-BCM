
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
GEN = ROOT / "configuration" / "GEN"

COMPONENTS = {
    "WiperControl": (8, 6),
    "LightingControl": (5, 4),
    "DoorControl": (14, 12),
}

header = [
    "// Automatically generated BCM runtime bindings",
    "#ifndef BCM_RTE_RUNTIME_H",
    "#define BCM_RTE_RUNTIME_H",
]

cpp = [
    "// Automatically generated BCM runtime bindings",
    '#include "Bcm_RteRuntime.h"',
    "",
]

used_apis = set()
total_reads = 0
total_writes = 0

for component in COMPONENTS:
    header.append(f'#include "Rte_{component}.h"')

header.append("")

for component, expected in COMPONENTS.items():

    source = (
        GEN / f"Rte_{component}.h"
    ).read_text(encoding="utf-8")

    reads = re.findall(
        r"Std_ReturnType\s+Rte_Read_(\w+)"
        r"\s*\(\s*(\w+)\s*\*\s*data\s*\)\s*;",
        source
    )

    writes = re.findall(
        r"Std_ReturnType\s+Rte_Write_(\w+)"
        r"\s*\(\s*(\w+)\s+data\s*\)\s*;",
        source
    )

    if (len(reads), len(writes)) != expected:
        raise RuntimeError(
            f"{component}: unexpected API count"
        )

    for direction, signals in [
        ("Read", reads),
        ("Write", writes)
    ]:
        for name, dtype in signals:
            api = f"Rte_{direction}_{name}"

            if api in used_apis:
                raise RuntimeError(
                    f"Duplicate API: {api}"
                )

            used_apis.add(api)

    short = component.removesuffix("Control")

    input_type = f"Rte{short}Inputs"
    output_type = f"Rte{short}Outputs"

    # Preserve the existing Wiper runtime API.
    prefix = (
        "RteRuntime"
        if short == "Wiper"
        else f"Rte{short}Runtime"
    )

    namespace = f"{short}Binding"

    # Generate input structure
    header.append(f"struct {input_type} {{")

    for name, dtype in reads:
        header.append(f"    {dtype} {name};")

    header.extend(["};", ""])

    # Generate output structure
    header.append(f"struct {output_type} {{")

    for name, dtype in writes:
        header.append(f"    {dtype} {name};")

    header.extend(["};", ""])

    # Runtime management APIs
    header.extend([
        f"void {prefix}_Init();",
        f"void {prefix}_SetInputs("
        f"const {input_type}& inputs);",
        f"bool {prefix}_GetOutputs("
        f"{output_type}& outputs);",
        f"void {prefix}_InvalidateInputs();",
        "",
    ])

    # Independent communication buffers
    cpp.extend([
        f"namespace {namespace} {{",
        f"    static {input_type} inputBuffer{{}};",
        f"    static {output_type} outputBuffer{{}};",
        "    static bool inputsValid = false;",
        "    static unsigned int writtenMask = 0;",
        f"    constexpr unsigned int ALL_WRITTEN = "
        f"{(1 << len(writes)) - 1}U;",
        "}",
        "",
    ])

    ns = namespace + "::"

    # Initialization
    cpp.extend([
        f"void {prefix}_Init() {{",
        f"    {ns}inputBuffer = {{}};",
        f"    {ns}outputBuffer = {{}};",
        f"    {ns}inputsValid = false;",
        f"    {ns}writtenMask = 0;",
        "}",
        "",
    ])

    # Publish new inputs
    cpp.extend([
        f"void {prefix}_SetInputs("
        f"const {input_type}& inputs) {{",
        f"    {ns}inputBuffer = inputs;",
        f"    {ns}inputsValid = true;",
        f"    {ns}writtenMask = 0;",
        "}",
        "",
    ])

    # Retrieve complete outputs
    cpp.extend([
        f"bool {prefix}_GetOutputs("
        f"{output_type}& outputs) {{",
        f"    if ({ns}writtenMask != {ns}ALL_WRITTEN)",
        "        return false;",
        f"    outputs = {ns}outputBuffer;",
        "    return true;",
        "}",
        "",
    ])

    # Invalidate communication
    cpp.extend([
        f"void {prefix}_InvalidateInputs() {{",
        f"    {ns}inputsValid = false;",
        f"    {ns}writtenMask = 0;",
        "}",
        "",
    ])

    # Generate Rte_Read functions
    for name, dtype in reads:
        cpp.extend([
            f"Std_ReturnType Rte_Read_{name}"
            f"({dtype} *data) {{",
            f"    if (!{ns}inputsValid || data == nullptr)",
            "        return E_NOT_OK;",
            f"    *data = {ns}inputBuffer.{name};",
            "    return E_OK;",
            "}",
            "",
        ])

    # Generate Rte_Write functions
    for index, (name, dtype) in enumerate(writes):
        cpp.extend([
            f"Std_ReturnType Rte_Write_{name}"
            f"({dtype} data) {{",
            f"    {ns}outputBuffer.{name} = data;",
            f"    {ns}writtenMask |= (1U << {index});",
            "    return E_OK;",
            "}",
            "",
        ])

    total_reads += len(reads)
    total_writes += len(writes)

    print(
        f"{component}: "
        f"{len(reads)} reads, "
        f"{len(writes)} writes"
    )

header.append("#endif")

(GEN / "Bcm_RteRuntime.h").write_text(
    "\n".join(header) + "\n",
    encoding="utf-8"
)

(GEN / "Bcm_RteRuntime.cpp").write_text(
    "\n".join(cpp) + "\n",
    encoding="utf-8"
)

print("\nBCM multi-SWC runtime generation completed")
print("Read implementations :", total_reads)
print("Write implementations:", total_writes)
print("Total implementations:", total_reads + total_writes)
