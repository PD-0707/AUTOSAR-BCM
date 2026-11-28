from pathlib import Path
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
ARXML = ROOT / "arxml"

NS = "http://autosar.org/schema/r4.0"
ET.register_namespace("", NS)

def tag(name):
    return f"{{{NS}}}{name}"

def add(parent, name, value=None, **attributes):
    node = ET.SubElement(
        parent, tag(name), attributes
    )
    if value is not None:
        node.text = value
    return node

def find_named(parent, element, name):
    for node in parent.findall(tag(element)):
        if node.findtext(tag("SHORT-NAME")) == name:
            return node
    return None

def save(tree, path):
    ET.indent(tree, space="    ")
    tree.write(
        path,
        encoding="UTF-8",
        xml_declaration=True
    )

# =====================================
# 1. Configure SystemTimeIf
# =====================================

interface_path = ARXML / "BcmInterfaces.arxml"
tree = ET.parse(interface_path)

elements = tree.find(
    f".//{tag('ELEMENTS')}"
)

if find_named(
    elements,
    "SENDER-RECEIVER-INTERFACE",
    "SystemTimeIf"
) is None:

    interface = add(
        elements,
        "SENDER-RECEIVER-INTERFACE"
    )

    add(interface, "SHORT-NAME", "SystemTimeIf")
    add(interface, "IS-SERVICE", "false")

    data_elements = add(interface, "DATA-ELEMENTS")

    data = add(
        data_elements,
        "VARIABLE-DATA-PROTOTYPE"
    )

    add(data, "SHORT-NAME", "CurrentTimeMs")

    add(
        data,
        "TYPE-TREF",
        "/DataTypes/ImplementationDataTypes/UInt32",
        DEST="IMPLEMENTATION-DATA-TYPE"
    )

    save(tree, interface_path)

print("SystemTimeIf configured")

# =====================================
# 2. Configure required port
# =====================================

swc_path = ARXML / "WiperControl.arxml"
tree = ET.parse(swc_path)

swc = tree.find(
    f".//{tag('APPLICATION-SW-COMPONENT-TYPE')}"
)

ports = swc.find(tag("PORTS"))

if find_named(
    ports,
    "R-PORT-PROTOTYPE",
    "SystemTime_R"
) is None:

    port = add(ports, "R-PORT-PROTOTYPE")
    add(port, "SHORT-NAME", "SystemTime_R")

    specs = add(port, "REQUIRED-COM-SPECS")

    spec = add(
        specs,
        "NONQUEUED-RECEIVER-COM-SPEC"
    )

    add(
        spec,
        "DATA-ELEMENT-REF",
        "/PortInterfaces/SystemTimeIf/CurrentTimeMs",
        DEST="VARIABLE-DATA-PROTOTYPE"
    )

    add(
        port,
        "REQUIRED-INTERFACE-TREF",
        "/PortInterfaces/SystemTimeIf",
        DEST="SENDER-RECEIVER-INTERFACE"
    )

print("SystemTime_R configured")

# =====================================
# 3. Configure runnable data access
# =====================================

runnables = swc.find(
    f".//{tag('RUNNABLES')}"
)

run = find_named(
    runnables,
    "RUNNABLE-ENTITY",
    "WiperControl_Run"
)

reads = run.find(
    tag("DATA-RECEIVE-POINT-BY-ARGUMENTS")
)

if find_named(
    reads,
    "VARIABLE-ACCESS",
    "ReadCurrentTimeMs"
) is None:

    access = add(reads, "VARIABLE-ACCESS")

    add(
        access,
        "SHORT-NAME",
        "ReadCurrentTimeMs"
    )

    variable = add(access, "ACCESSED-VARIABLE")
    iref = add(variable, "AUTOSAR-VARIABLE-IREF")

    add(
        iref,
        "PORT-PROTOTYPE-REF",
        "/ComponentTypes/WiperControl/SystemTime_R",
        DEST="R-PORT-PROTOTYPE"
    )

    add(
        iref,
        "TARGET-DATA-PROTOTYPE-REF",
        "/PortInterfaces/SystemTimeIf/CurrentTimeMs",
        DEST="VARIABLE-DATA-PROTOTYPE"
    )

save(tree, swc_path)

print("Runnable time access configured")
print("System time configuration completed")