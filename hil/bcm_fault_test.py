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


passed = 0
total = 0

def check(name, condition):
    global passed, total

    total += 1
    passed += int(bool(condition))

    print(
        f'{"PASS" if condition else "FAIL"} | {name}'
    )

def read_did(bus, did):
    response = request(
        bus, [0x22, did >> 8, did & 0xFF]
    )

    expected = bytes([
        0x62, did >> 8, did & 0xFF
    ])

    if not response.startswith(expected):
        raise RuntimeError(response.hex(" "))

    if len(response) != 7:
        raise RuntimeError("Unexpected DID length")

    return response[3:]

def read_mask(bus, did):
    return int.from_bytes(
        read_did(bus, did), "big"
    )

worker = threading.Thread(
    target=vehicle, daemon=True
)

worker.start()

try:
    with VirtualCAN() as bus:

        print("\n===== BCM FAULT INJECTION =====")

        # Phase 1: Healthy operation
        rain = 0
        time.sleep(3)

        active = read_mask(bus, 0xF202)

        print(f"Baseline mask: 0x{active:08X}")

        check(
            "Rain range fault inactive",
            not (active & 1)
        )

        # Phase 2: Verify normal wiper operation
        rain = 85
        time.sleep(1)

        actuator = read_did(bus, 0xF201)

        check(
            "Heavy rain commands HIGH wiper",
            actuator[0] == 3
        )

        # Phase 3: Inject invalid rain reading
        rain = 150
        time.sleep(2)

        active = read_mask(bus, 0xF202)
        history = read_mask(bus, 0xF203)
        actuator = read_did(bus, 0xF201)

        print(f"Active mask: 0x{active:08X}")
        print(f"History mask: 0x{history:08X}")

        check(
            "Rain range fault detected",
            bool(active & 1)
        )

        check(
            "Wiper fallback OFF",
            actuator[0] == 0
        )

        check(
            "Fault recorded in application history",
            bool(history & 1)
        )

        # Phase 4: Read DEM records
        response = request(
            bus, [0x19, 0x02, 0x01]
        )

        print(
            "Active DEM records:",
            response.hex(" ").upper()
        )

        check(
            "DEM reports at least one failed DTC",
            response.startswith(b"\x59\x02")
            and len(response) >= 7
            and (len(response) - 3) % 4 == 0
        )

        # Phase 5: Restore valid sensor input
        rain = 85
        time.sleep(2)

        active = read_mask(bus, 0xF202)
        history = read_mask(bus, 0xF203)
        actuator = read_did(bus, 0xF201)

        check(
            "Active rain range fault cleared",
            not (active & 1)
        )

        check(
            "Wiper automatically recovered",
            actuator[0] == 3
        )

        check(
            "Historical fault retained",
            bool(history & 1)
        )

finally:
    stop.set()
    worker.join(timeout=2)

print(f"\nRESULT: {passed}/{total} PASSED")

raise SystemExit(0 if passed == total else 1)
