from pathlib import Path
import re
import xml.etree.ElementTree as ET

ARXML = Path(__file__).resolve().parents[1] / "arxml"

FILES = [
    "BcmDataTypes.arxml",
    "BcmInterfaces.arxml",
    "WiperControl.arxml",
]

REFERENCE_MAP = {
    "/BcmBaseTypes/": "/DataTypes/BaseTypes/",
    "/BcmDataTypes/": "/DataTypes/ImplementationDataTypes/",
    "/BcmInterfaces/": "/PortInterfaces/",
    "/BcmComponents/": "/ComponentTypes/",
}

PACKAGE_MAP = {
    "BcmInterfaces": "PortInterfaces",
    "BcmComponents": "ComponentTypes",
}

NS = "http://autosar.org/schema/r4.0"
ET.register_namespace("", NS)


def tag(name):
    return f"{{{NS}}}{name}"


def normalize(path):

    original = path.read_text(encoding="utf-8-sig").lstrip()

    backup = path.with_suffix(".arxml.original")

    if not backup.exists():
        backup.write_text(original, encoding="utf-8")

    root = ET.fromstring(original)

    for element in root.iter():

        if element.text:
            for old, new in REFERENCE_MAP.items():
                if element.text.startswith(old):
                    element.text = element.text.replace(
                        old, new, 1
                    )

    packages = root.find(tag("AR-PACKAGES"))

    if path.name == "BcmDataTypes.arxml":

        data_types = ET.Element(tag("AR-PACKAGE"))

        ET.SubElement(
            data_types, tag("SHORT-NAME")
        ).text = "DataTypes"

        nested = ET.SubElement(
            data_types, tag("AR-PACKAGES")
        )

        for package in list(packages):

            name = package.find(tag("SHORT-NAME"))

            if name.text == "BcmBaseTypes":
                name.text = "BaseTypes"

            elif name.text == "BcmDataTypes":
                name.text = "ImplementationDataTypes"

            else:
                continue

            packages.remove(package)
            nested.append(package)

        if len(nested):
            packages.append(data_types)

    else:

        for package in packages:

            name = package.find(tag("SHORT-NAME"))

            if name.text in PACKAGE_MAP:
                name.text = PACKAGE_MAP[name.text]

    tree = ET.ElementTree(root)

    ET.indent(tree, space="    ")

    tree.write(
        path,
        encoding="UTF-8",
        xml_declaration=True
    )

    print(f"Normalized: {path.name}")


for filename in FILES:
    normalize(ARXML / filename)

print("Package normalization completed")