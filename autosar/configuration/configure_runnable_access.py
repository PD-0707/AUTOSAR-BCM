from pathlib import Path
import xml.etree.ElementTree as ET

NS = "http://autosar.org/schema/r4.0"
ET.register_namespace("", NS)

FILE = (
    Path(__file__).resolve().parents[1]
    / "arxml"
    / "WiperControl.arxml"
)

COMPONENT = "/ComponentTypes/WiperControl"
INTERFACES = "/PortInterfaces"


def tag(name):
    return f"{{{NS}}}{name}"


def add_element(parent, name, value=None, **attributes):
    element = ET.SubElement(
        parent, tag(name), attributes
    )

    if value is not None:
        element.text = value

    return element


# Required port, interface, data element
READ_SIGNALS = [
    ("RainSensor_R", "RainSensorIf", "RainIntensity"),
    ("RainSensor_R", "RainSensorIf", "RainSampleTimeStamp"),
    ("RainSensor_R", "RainSensorIf", "RainSampleAvailable"),
    ("DriverInput_R", "DriverInputIf", "WiperMode"),
    ("DriverInput_R", "DriverInputIf", "ManualButtonState"),
    ("MotorFeedback_R", "MotorFeedbackIf", "MotorFault"),
    ("DiagnosticCommand_R", "DiagnosticCommandIf", "ResetRequest"),
]


# Provided port, interface, data element
WRITE_SIGNALS = [
    ("WiperCommand_P", "WiperCommandIf", "MotorRequest"),
    ("WiperStatus_P", "WiperStatusIf", "HealthStatus"),
    ("WiperStatus_P", "WiperStatusIf", "RainRangeFault"),
    ("WiperStatus_P", "WiperStatusIf", "RainStaleFault"),
    ("WiperStatus_P", "WiperStatusIf", "MotorFaultLatched"),
    ("WiperStatus_P", "WiperStatusIf", "InvalidModeFault"),
]


def create_access_group(runnable, signals, is_read):

    group_name = (
        "DATA-RECEIVE-POINT-BY-ARGUMENTS"
        if is_read
        else "DATA-SEND-POINTS"
    )

    # Remove previous generated group.
    # Allows the script to be executed repeatedly.
    for existing in runnable.findall(tag(group_name)):
        runnable.remove(existing)

    group = ET.Element(tag(group_name))

    for port, interface, signal in signals:

        access = add_element(group, "VARIABLE-ACCESS")

        prefix = "Read" if is_read else "Write"

        add_element(
            access,
            "SHORT-NAME",
            prefix + signal
        )

        variable = add_element(
            access, "ACCESSED-VARIABLE"
        )

        reference = add_element(
            variable, "AUTOSAR-VARIABLE-IREF"
        )

        port_type = (
            "R-PORT-PROTOTYPE"
            if is_read
            else "P-PORT-PROTOTYPE"
        )

        add_element(
            reference,
            "PORT-PROTOTYPE-REF",
            f"{COMPONENT}/{port}",
            DEST=port_type
        )

        add_element(
            reference,
            "TARGET-DATA-PROTOTYPE-REF",
            f"{INTERFACES}/{interface}/{signal}",
            DEST="VARIABLE-DATA-PROTOTYPE"
        )

    # Insert before the runnable's SYMBOL element.
    symbol = runnable.find(tag("SYMBOL"))

    if symbol is None:
        raise ValueError("Runnable SYMBOL missing")

    index = list(runnable).index(symbol)

    runnable.insert(index, group)


def main():

    tree = ET.parse(FILE)
    root = tree.getroot()

    runnables = {
        r.find(tag("SHORT-NAME")).text: r
        for r in root.iter(tag("RUNNABLE-ENTITY"))
    }

    init = runnables["WiperControl_Init"]
    run = runnables["WiperControl_Run"]

    create_access_group(init, WRITE_SIGNALS, False)

    create_access_group(run, READ_SIGNALS, True)
    create_access_group(run, WRITE_SIGNALS, False)

    ET.indent(tree, space="    ")

    tree.write(
        FILE,
        encoding="UTF-8",
        xml_declaration=True
    )

    print("Runnable configuration completed")
    print("Init write accesses:", len(WRITE_SIGNALS))
    print("Run read accesses:", len(READ_SIGNALS))
    print("Run write accesses:", len(WRITE_SIGNALS))
    print("Total accesses:",
          len(READ_SIGNALS) + 2 * len(WRITE_SIGNALS))


if __name__ == "__main__":
    main()