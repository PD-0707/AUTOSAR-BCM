from pathlib import Path
import ast
import shutil

PROJECT = Path(__file__).resolve().parents[2]

TARGET = (
    PROJECT
    / "third_party"
    / "as"
    / "tools"
    / "generator"
    / "asar.py"
)

BACKUP = TARGET.with_suffix(".py.bcm_backup")

source = TARGET.read_text(encoding="utf-8")

MARKER = "# BCM MULTI-ELEMENT SUPPORT"

if MARKER in source:
    print("Generator already patched")
    raise SystemExit(0)

helper = '''
# BCM MULTI-ELEMENT SUPPORT
def GetPortDataElements(workspace, port):
    interface = workspace.find(port.port_interface_ref)

    if interface is None:
        raise Exception(
            f"Interface not found for {port.name}"
        )

    if isinstance(interface, ar_element.ModeSwitchInterface):
        return []

    elements = []

    if len(interface.data_elements) == 1:
        return list(interface.data_elements)

    for spec in port.com_spec:
        ref = getattr(spec, "data_element_ref", None)

        if ref is None:
            continue

        name = ref.value.split("/")[-1]

        for element in interface.data_elements:
            if element.name == name:
                if element not in elements:
                    elements.append(element)
                break
        else:
            raise Exception(
                f"Unresolved data element {name}"
            )

    if not elements:
        raise Exception(
            f"No configured data elements for {port.name}"
        )

    return elements


def RegisterBcmDataType(
    workspace, dataElem, ImplementationDataTypes
):
    dtype = workspace.find(dataElem.type_ref)

    if not isinstance(
        dtype, ar_element.ImplementationDataType
    ):
        raise Exception(
            f"Unsupported data type for {dataElem.name}"
        )

    if dtype not in ImplementationDataTypes:
        ImplementationDataTypes.append(dtype)

    if dtype.category == "ARRAY":
        info = GetArrayInfo(workspace, dtype)
        elementType = info["Type"]

        if isinstance(
            elementType, ar_element.ImplementationDataType
        ):
            if elementType not in ImplementationDataTypes:
                ImplementationDataTypes.append(elementType)

    return dtype


'''

anchor = "def GenRteSwc("

if source.count(anchor) != 1:
    raise RuntimeError("Unexpected generator structure")

source = source.replace(
    anchor,
    helper + anchor,
    1
)

# Replace the single-element selection in the
# read and write API generation loops.

old = (
    "            dataElem = GetPortDataElement_T("
    "workspace, port, ImplementationDataTypes)\n"
    "            if dataElem != None:\n"
    "                dataElemType = "
    "workspace.find(dataElem.type_ref)"
)

new = (
    "            for dataElem in "
    "GetPortDataElements(workspace, port):\n"
    "                dataElemType = RegisterBcmDataType("
    "workspace, dataElem, ImplementationDataTypes)"
)

start = source.index("def GenRteSwc(")
end = source.index("def GenRteTypes(", start)

section = source[start:end]

if section.count(old) != 2:
    raise RuntimeError(
        "Expected two API generation loops"
    )

section = section.replace(old, new)

source = (
    source[:start]
    + section
    + source[end:]
)

# Correct the unrelated logging typo in AnalyzeSwc.
source = source.replace(
    'f"  Read {data_read.name} from '
    '{port_prototype_ref} -> {target_data_prototype_ref}"'
    '\n                            )\n'
    '                            if target_data_prototype_ref is not None:\n'
    '                                results["IB-DATA-WRITE"]',
    'f"  Write {data_write.name} from '
    '{port_prototype_ref} -> {target_data_prototype_ref}"'
    '\n                            )\n'
    '                            if target_data_prototype_ref is not None:\n'
    '                                results["IB-DATA-WRITE"]'
)

# Check Python syntax before modifying the original.
ast.parse(source)

if not BACKUP.exists():
    shutil.copy2(TARGET, BACKUP)

TARGET.write_text(source, encoding="utf-8")

print("Generator patch successful")
print("Python syntax validation passed")
print("Original generator backed up:", BACKUP)