
from pathlib import Path
from copy import deepcopy
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
ARXML = ROOT / "arxml"

NS = "http://autosar.org/schema/r4.0"
ET.register_namespace("", NS)

COMPONENTS = [
    "WiperControl",
    "LightingControl",
    "DoorControl",
]

COMPOSITION = "BcmComposition"
BASE = f"/ComponentTypes/{COMPOSITION}"


def tag(name):
    return f"{{{NS}}}{name}"


def add(parent, name, value=None, **attrs):
    node = ET.SubElement(parent, tag(name), attrs)

    if value is not None:
        node.text = str(value)

    return node


# Create composition ARXML structure.

root = ET.Element(tag("AUTOSAR"))

packages = add(root, "AR-PACKAGES")
package = add(packages, "AR-PACKAGE")

add(package, "SHORT-NAME", "ComponentTypes")

elements = add(package, "ELEMENTS")

composition = add(
    elements,
    "COMPOSITION-SW-COMPONENT-TYPE"
)

add(composition, "SHORT-NAME", COMPOSITION)

outer_ports = add(composition, "PORTS")
instances = add(composition, "COMPONENTS")
connectors = add(composition, "CONNECTORS")

port_count = 0
connector_count = 0

for component in COMPONENTS:

    source = ET.parse(
        ARXML / f"{component}.arxml"
    )

    swc = next(
        source.iter(
            tag("APPLICATION-SW-COMPONENT-TYPE")
        )
    )

    instance_name = f"{component}Instance"

    # Instantiate the application SWC.

    instance = add(
        instances,
        "SW-COMPONENT-PROTOTYPE"
    )

    add(instance, "SHORT-NAME", instance_name)

    add(
        instance,
        "TYPE-TREF",
        f"/ComponentTypes/{component}",
        DEST="APPLICATION-SW-COMPONENT-TYPE"
    )

    # Expose each component port through
    # a composition boundary port.

    for port in swc.find(tag("PORTS")):

        port_name = port.findtext(
            tag("SHORT-NAME")
        )

        outer_name = f"{component}_{port_name}"

        required = (
            port.tag == tag("R-PORT-PROTOTYPE")
        )

        port_type = (
            "R-PORT-PROTOTYPE"
            if required
            else "P-PORT-PROTOTYPE"
        )

        outer_port = deepcopy(port)

        outer_port.find(
            tag("SHORT-NAME")
        ).text = outer_name

        outer_ports.append(outer_port)

        # Create delegation connector.

        connector = add(
            connectors,
            "DELEGATION-SW-CONNECTOR"
        )

        add(
            connector,
            "SHORT-NAME",
            f"Delegate_{outer_name}"
        )

        inner = add(
            connector,
            "INNER-PORT-IREF"
        )

        iref = add(
            inner,
            "R-PORT-IN-COMPOSITION-INSTANCE-REF"
            if required
            else
            "P-PORT-IN-COMPOSITION-INSTANCE-REF"
        )

        add(
            iref,
            "CONTEXT-COMPONENT-REF",
            f"{BASE}/{instance_name}",
            DEST="SW-COMPONENT-PROTOTYPE"
        )

        add(
            iref,
            "TARGET-R-PORT-REF"
            if required
            else "TARGET-P-PORT-REF",
            f"/ComponentTypes/{component}/{port_name}",
            DEST=port_type
        )

        add(
            connector,
            "OUTER-PORT-REF",
            f"{BASE}/{outer_name}",
            DEST=port_type
        )

        port_count += 1
        connector_count += 1

    print("Instantiated:", instance_name)

tree = ET.ElementTree(root)

ET.indent(tree, space="    ")

tree.write(
    ARXML / "BcmComposition.arxml",
    encoding="utf-8",
    xml_declaration=True
)

print("\nBCM composition generation completed")
print("SWC instances :", len(COMPONENTS))
print("Outer ports   :", port_count)
print("Delegations   :", connector_count)
