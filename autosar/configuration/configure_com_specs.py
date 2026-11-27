from pathlib import Path
import xml.etree.ElementTree as ET

NS = "http://autosar.org/schema/r4.0"
ET.register_namespace("", NS)

ARXML = Path(__file__).resolve().parents[1] / "arxml"

def tag(name):
    return f"{{{NS}}}{name}"

# Load interface definitions
interfaces = ET.parse(ARXML / "BcmInterfaces.arxml")

interface_map = {}

for interface in interfaces.iter(
    tag("SENDER-RECEIVER-INTERFACE")
):
    name = interface.find(tag("SHORT-NAME")).text

    signals = [
        element.find(tag("SHORT-NAME")).text
        for element in interface.iter(
            tag("VARIABLE-DATA-PROTOTYPE")
        )
    ]

    interface_map[f"/PortInterfaces/{name}"] = signals


# Load component model
path = ARXML / "WiperControl.arxml"
tree = ET.parse(path)

total = 0

for port_type, direction, com_type in [
    (
        "R-PORT-PROTOTYPE",
        "REQUIRED",
        "NONQUEUED-RECEIVER-COM-SPEC"
    ),
    (
        "P-PORT-PROTOTYPE",
        "PROVIDED",
        "NONQUEUED-SENDER-COM-SPEC"
    ),
]:
    for port in tree.iter(tag(port_type)):

        port_name = port.find(tag("SHORT-NAME")).text

        interface_ref = port.find(
            tag(f"{direction}-INTERFACE-TREF")
        )

        interface_path = interface_ref.text

        signals = interface_map[interface_path]

        group_tag = tag(f"{direction}-COM-SPECS")

        # Remove previous configuration if present
        for old in port.findall(group_tag):
            port.remove(old)

        group = ET.Element(group_tag)

        for signal in signals:

            spec = ET.SubElement(group, tag(com_type))

            ref = ET.SubElement(
                spec,
                tag("DATA-ELEMENT-REF"),
                DEST="VARIABLE-DATA-PROTOTYPE"
            )

            ref.text = f"{interface_path}/{signal}"

            total += 1

        index = list(port).index(interface_ref)
        port.insert(index, group)

        print(f"{port_name}: {len(signals)} COM-SPECs")


ET.indent(tree, space="    ")

tree.write(
    path,
    encoding="utf-8",
    xml_declaration=True
)

print("Total COM-SPECs:", total)