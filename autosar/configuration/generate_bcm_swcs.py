
from pathlib import Path
from copy import deepcopy
import xml.etree.ElementTree as ET
import json

ROOT = Path(__file__).resolve().parents[1]
ARXML = ROOT / "arxml"

NS = "http://autosar.org/schema/r4.0"
ET.register_namespace("", NS)


def tag(name):
    return f"{{{NS}}}{name}"


def add(parent, name, value=None, **attrs):
    node = ET.SubElement(parent, tag(name), attrs)
    if value is not None:
        node.text = str(value)
    return node


def find_named(parent, name):
    for node in parent:
        if node.findtext(tag("SHORT-NAME")) == name:
            return node
    return None


def save(tree, path):
    ET.indent(tree, space="    ")
    tree.write(
        path,
        encoding="utf-8",
        xml_declaration=True
    )


# ==========================================
# 1. Interface definitions
# ==========================================

INTERFACES = {
    "AmbientLightIf": [
        ("AmbientLight", "UInt8"),
        ("SampleTimeStamp", "UInt32"),
        ("SampleAvailable", "Boolean"),
    ],

    "LightingModeIf": [
        ("LightingMode", "UInt8"),
    ],

    "HeadlightCommandIf": [
        ("HeadlightRequest", "UInt8"),
    ],

    "LightingStatusIf": [
        ("RangeFault", "Boolean"),
        ("StaleFault", "Boolean"),
        ("InvalidModeFault", "Boolean"),
    ],

    "DoorSensorIf": [
        ("RawState", "UInt8"),
        ("SampleTimeStamp", "UInt32"),
        ("SampleAvailable", "Boolean"),
    ],

    "VehicleStateIf": [
        ("VehicleMoving", "Boolean"),
    ],

    "DoorStatusIf": [
        ("FrontLeftStatus", "UInt8"),
        ("FrontRightStatus", "UInt8"),
        ("RearLeftStatus", "UInt8"),
        ("RearRightStatus", "UInt8"),
        ("OpenDoorMask", "UInt8"),
        ("UnknownDoorMask", "UInt8"),
        ("AnyDoorOpen", "Boolean"),
    ],

    "DoorCommandIf": [
        ("DoorAjarWarning", "Boolean"),
        ("InteriorLightRequest", "Boolean"),
    ],

    "DoorDiagnosticIf": [
        ("RangeFaultMask", "UInt8"),
        ("StaleFaultMask", "UInt8"),
        ("BatterySaverActive", "Boolean"),
    ],

    "SystemTimeIf": [
        ("CurrentTimeMs", "UInt32"),
    ],
}


# ==========================================
# 2. Software component definitions
# ==========================================

COMPONENTS = {
    "LightingControl": {
        "period": "0.1",

        "required": {
            "AmbientLight_R": "AmbientLightIf",
            "LightingMode_R": "LightingModeIf",
            "LightingTime_R": "SystemTimeIf",
        },

        "provided": {
            "HeadlightCommand_P": "HeadlightCommandIf",
            "LightingStatus_P": "LightingStatusIf",
        },
    },

    "DoorControl": {
        "period": "0.01",

        "required": {
            "DoorFL_R": "DoorSensorIf",
            "DoorFR_R": "DoorSensorIf",
            "DoorRL_R": "DoorSensorIf",
            "DoorRR_R": "DoorSensorIf",
            "VehicleState_R": "VehicleStateIf",
            "DoorTime_R": "SystemTimeIf",
        },

        "provided": {
            "DoorStatus_P": "DoorStatusIf",
            "DoorCommand_P": "DoorCommandIf",
            "DoorDiagnostic_P": "DoorDiagnosticIf",
        },
    },
}


# ==========================================
# 3. Extend existing interface ARXML
# ==========================================

interface_path = ARXML / "BcmInterfaces.arxml"
interface_tree = ET.parse(interface_path)

package = next(
    p for p in interface_tree.iter(tag("AR-PACKAGE"))
    if p.findtext(tag("SHORT-NAME")) == "PortInterfaces"
)

elements = package.find(tag("ELEMENTS"))

for name, signals in INTERFACES.items():

    existing = find_named(elements, name)

    if existing is not None:
        actual = [
            (
                n.findtext(tag("SHORT-NAME")),
                n.findtext(tag("TYPE-TREF")).split("/")[-1]
            )
            for n in existing.iter(
                tag("VARIABLE-DATA-PROTOTYPE")
            )
        ]

        if actual != signals:
            raise RuntimeError(
                f"Interface mismatch: {name}"
            )

        continue

    interface = add(
        elements,
        "SENDER-RECEIVER-INTERFACE"
    )

    add(interface, "SHORT-NAME", name)
    add(interface, "IS-SERVICE", "false")

    data_elements = add(interface, "DATA-ELEMENTS")

    for signal, dtype in signals:
        variable = add(
            data_elements,
            "VARIABLE-DATA-PROTOTYPE"
        )

        add(variable, "SHORT-NAME", signal)

        add(
            variable,
            "TYPE-TREF",
            f"/DataTypes/ImplementationDataTypes/{dtype}",
            DEST="IMPLEMENTATION-DATA-TYPE"
        )

    print("Created interface:", name)

save(interface_tree, interface_path)


# ==========================================
# 4. Port generation
# ==========================================

def create_port(parent, name, interface, required):

    direction = "R" if required else "P"

    port = add(
        parent,
        f"{direction}-PORT-PROTOTYPE"
    )

    add(port, "SHORT-NAME", name)

    if required:
        specs = add(port, "REQUIRED-COM-SPECS")
        spec_type = "NONQUEUED-RECEIVER-COM-SPEC"
        ref_type = "REQUIRED-INTERFACE-TREF"
    else:
        specs = add(port, "PROVIDED-COM-SPECS")
        spec_type = "NONQUEUED-SENDER-COM-SPEC"
        ref_type = "PROVIDED-INTERFACE-TREF"

    for signal, dtype in INTERFACES[interface]:

        spec = add(specs, spec_type)

        add(
            spec,
            "DATA-ELEMENT-REF",
            f"/PortInterfaces/{interface}/{signal}",
            DEST="VARIABLE-DATA-PROTOTYPE"
        )

    add(
        port,
        ref_type,
        f"/PortInterfaces/{interface}",
        DEST="SENDER-RECEIVER-INTERFACE"
    )


# ==========================================
# 5. Runnable data access generation
# ==========================================

def create_accesses(runnable, component,
                    ports, required):

    if not ports:
        return

    container_name = (
        "DATA-RECEIVE-POINT-BY-ARGUMENTS"
        if required else "DATA-SEND-POINTS"
    )

    container = ET.Element(tag(container_name))

    for port, interface in ports.items():

        for signal, dtype in INTERFACES[interface]:

            access = add(container, "VARIABLE-ACCESS")

            prefix = "Read" if required else "Write"

            add(
                access,
                "SHORT-NAME",
                f"{prefix}_{port}_{signal}"
            )

            variable = add(access, "ACCESSED-VARIABLE")

            iref = add(
                variable,
                "AUTOSAR-VARIABLE-IREF"
            )

            add(
                iref,
                "PORT-PROTOTYPE-REF",
                f"/ComponentTypes/{component}/{port}",
                DEST=(
                    "R-PORT-PROTOTYPE"
                    if required
                    else "P-PORT-PROTOTYPE"
                )
            )

            add(
                iref,
                "TARGET-DATA-PROTOTYPE-REF",
                f"/PortInterfaces/{interface}/{signal}",
                DEST="VARIABLE-DATA-PROTOTYPE"
            )

    symbol = runnable.find(tag("SYMBOL"))

    if symbol is None:
        raise RuntimeError("Runnable SYMBOL missing")

    runnable.insert(
        list(runnable).index(symbol),
        container
    )


# ==========================================
# 6. Generate software components
# ==========================================

template = ET.parse(ARXML / "WiperControl.arxml")

for component, config in COMPONENTS.items():

    tree = deepcopy(template)

    swc = next(
        tree.iter(tag("APPLICATION-SW-COMPONENT-TYPE"))
    )

    # Rename component, behavior and runnable references.
    for node in swc.iter():
        if node.text:
            node.text = node.text.replace(
                "WiperControl", component
            )

    ports = swc.find(tag("PORTS"))
    ports.clear()

    for name, interface in config["required"].items():
        create_port(ports, name, interface, True)

    for name, interface in config["provided"].items():
        create_port(ports, name, interface, False)

    behavior = next(
        swc.iter(tag("SWC-INTERNAL-BEHAVIOR"))
    )

    for event in behavior.iter(tag("TIMING-EVENT")):
        event.find(tag("PERIOD")).text = config["period"]

    for runnable in behavior.iter(tag("RUNNABLE-ENTITY")):

        name = runnable.findtext(tag("SHORT-NAME"))

        # Remove WiperControl-specific signal accesses.
        for child in list(runnable):
            if child.tag in {
                tag("DATA-RECEIVE-POINT-BY-ARGUMENTS"),
                tag("DATA-RECEIVE-POINT-BY-VALUES"),
                tag("DATA-READ-ACCESSS"),
                tag("DATA-WRITE-ACCESSS"),
                tag("DATA-SEND-POINTS"),
            }:
                runnable.remove(child)

        if name.endswith("_Run"):
            create_accesses(
                runnable,
                component,
                config["required"],
                True
            )

        create_accesses(
            runnable,
            component,
            config["provided"],
            False
        )

    save(tree, ARXML / f"{component}.arxml")

    reads = sum(
        len(INTERFACES[i])
        for i in config["required"].values()
    )

    writes = sum(
        len(INTERFACES[i])
        for i in config["provided"].values()
    )

    print(f"\nCreated SWC: {component}")
    print("Read APIs :", reads)
    print("Write APIs:", writes)
    print("Period    :", config["period"], "seconds")


# ==========================================
# 7. Update RTE generator configuration
# ==========================================

config_path = ROOT / "configuration" / "rte.json"

config = json.loads(
    config_path.read_text(encoding="utf-8")
)

for component in COMPONENTS:

    path = f"../arxml/{component}.arxml"

    if path not in config["Arxml"]:
        config["Arxml"].append(path)

config_path.write_text(
    json.dumps(config, indent=4) + "\n",
    encoding="utf-8"
)

print("\nBCM SWC configuration generation completed")
