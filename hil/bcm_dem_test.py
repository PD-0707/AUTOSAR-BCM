import time
import threading
from virtual_can import VirtualCAN, CANFrame

REQUEST_ID = 0x731
RESPONSE_ID = 0x732

stop = threading.Event()
rain = 0

def send(bus, can_id, data):
    bus.send(CANFrame(
        can_id=can_id,
        data=bytes(data),
        timestamp=time.monotonic_ns() // 1000
    ))

def vehicle():
    with VirtualCAN() as bus:
        next_slow = 0

        while not stop.is_set():
            now = time.monotonic()

            if now >= next_slow:
                send(bus, 0x200,
                     [rain, 80, 0, 0, 0, 0, 0, 0])

                send(bus, 0x201,
                     [0, 0, 2, 0, 0, 0, 0, 0])

                next_slow = now + 0.1

            send(bus, 0x202,
                 [0, 0, 0, 0, 0, 0, 0, 0])

            stop.wait(0.01)

def request(bus, payload):
    frame = bytes([len(payload)]) + bytes(payload)
    send(bus, REQUEST_ID, frame.ljust(8, b"\x55"))

    deadline = time.monotonic() + 5
    result = bytearray()
    total = 0
    sequence = 1

    while time.monotonic() < deadline:
        try:
            rx = bus.receive()
        except TimeoutError:
            continue

        if rx is None or rx.can_id != RESPONSE_ID:
            continue

        data = rx.data

        if not data:
            continue

        kind = data[0] >> 4

        if kind == 0:
            length = data[0] & 0x0F
            response = bytes(data[1:1 + length])

            if response == bytes([0x7F, payload[0], 0x78]):
                continue

            return response

        if kind == 1:
            total = ((data[0] & 0x0F) << 8) | data[1]
            result = bytearray(data[2:])
            sequence = 1

            send(bus, REQUEST_ID,
                 [0x30, 0, 0, 0x55,
                  0x55, 0x55, 0x55, 0x55])

        elif kind == 2 and total:
            if (data[0] & 0x0F) != sequence:
                raise RuntimeError("ISO-TP sequence error")

            sequence = (sequence + 1) & 0x0F
            result.extend(data[1:])

            if len(result) >= total:
                return bytes(result[:total])

    raise TimeoutError("No diagnostic response")



import json
from pathlib import Path

cfg = json.loads(
    Path(
        "autosar/configuration/diagnostics/Dem.json"
    ).read_text(encoding="utf-8-sig")
)

print("Configured rain range DTC:")
print(json.dumps(cfg["DTCs"][0], indent=2))

def query(bus, name, payload):
    response = request(bus, payload)

    print(
        f"{name:25} | "
        f"{response.hex(' ').upper()}"
    )

    return response

def records(response):
    if not response.startswith(b"\x59\x02"):
        raise RuntimeError("Invalid DTC response")

    if len(response) < 3 or (len(response)-3) % 4:
        raise RuntimeError("Invalid DTC record length")

    return {
        int.from_bytes(response[i:i+3], "big"):
        response[i+3]
        for i in range(3, len(response), 4)
    }

worker = threading.Thread(
    target=vehicle, daemon=True
)

worker.start()

try:
    with VirtualCAN() as bus:

        rain = 85
        time.sleep(3)

        print("\n===== HEALTHY BASELINE =====")

        before = records(query(
            bus, "Active DTCs",
            [0x19, 0x02, 0x01]
        ))

        print("\n===== INJECT RAIN FAULT =====")

        rain = 150
        time.sleep(2)

        after = records(query(
            bus, "Active DTCs",
            [0x19, 0x02, 0x01]
        ))

        new = set(after) - set(before)

        print("\nNew failed DTCs:")

        for dtc in sorted(new):

            print(
                f"DTC: 0x{dtc:06X}, "
                f"Status: 0x{after[dtc]:02X}"
            )

            query(
                bus,
                "Freeze-frame record",
                [
                    0x19, 0x04,
                    (dtc >> 16) & 0xFF,
                    (dtc >> 8) & 0xFF,
                    dtc & 0xFF,
                    0xFF
                ]
            )

            query(
                bus,
                "Extended data",
                [
                    0x19, 0x06,
                    (dtc >> 16) & 0xFF,
                    (dtc >> 8) & 0xFF,
                    dtc & 0xFF,
                    0xFF
                ]
            )

        print("\n===== RECOVERY =====")

        rain = 85
        time.sleep(2)

        recovered = records(query(
            bus, "Active DTCs",
            [0x19, 0x02, 0x01]
        ))

        query(
            bus, "All stored DTCs",
            [0x19, 0x02, 0xFF]
        )

        print(
            "\nNew DTCs no longer active:",
            all(dtc not in recovered for dtc in new)
            if new else "INCONCLUSIVE"
        )

finally:
    stop.set()
    worker.join(timeout=2)

