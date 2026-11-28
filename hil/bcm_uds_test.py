import time
import threading
from virtual_can import VirtualCAN, CANFrame

REQUEST_ID = 0x731
RESPONSE_ID = 0x732

stop = threading.Event()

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
                     [0, 80, 0, 0, 0, 0, 0, 0])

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

tests = [
    ("Default session", [0x10, 0x01],
     [0x50, 0x01], None),

    ("Tester present", [0x3E, 0x00],
     [0x7E, 0x00], 2),

    ("Software ID", [0x22, 0xF2, 0x00],
     b"\x62\xF2\x00BCM-0100", 11),

    ("Actuator status", [0x22, 0xF2, 0x01],
     [0x62, 0xF2, 0x01], 7),

    ("Active fault mask", [0x22, 0xF2, 0x02],
     [0x62, 0xF2, 0x02], 7),

    ("Historical fault mask", [0x22, 0xF2, 0x03],
     [0x62, 0xF2, 0x03], 7),

    ("DTC count", [0x19, 0x01, 0xFF],
     [0x59, 0x01], 6),

    ("DTC records", [0x19, 0x02, 0xFF],
     [0x59, 0x02], None),

    ("Extended session", [0x10, 0x03],
     [0x50, 0x03], None)
]

worker = threading.Thread(target=vehicle, daemon=True)
worker.start()

passed = 0

try:
    with VirtualCAN() as bus:
        time.sleep(3)

        print("\n===== BCM UDS SMOKE TEST =====\n")

        for name, payload, prefix, length in tests:
            try:
                response = request(bus, payload)

                ok = response.startswith(bytes(prefix))

                if length is not None:
                    ok = ok and len(response) == length

                print(
                    f'{"PASS" if ok else "FAIL"} | '
                    f'{name:25} | '
                    f'{response.hex(" ").upper()}'
                )

                if ok:
                    passed += 1

                if ok and payload == [0x22, 0xF2, 0x02]:
                    mask = int.from_bytes(response[3:], "big")
                    print(f"       Active mask: 0x{mask:08X}")

                if ok and payload == [0x22, 0xF2, 0x03]:
                    mask = int.from_bytes(response[3:], "big")
                    print(f"       Historical mask: 0x{mask:08X}")

            except Exception as exc:
                print(f"FAIL | {name} | {exc}")

            time.sleep(0.1)

finally:
    stop.set()
    worker.join(timeout=2)

print(f"\nRESULT: {passed}/{len(tests)} PASSED")

raise SystemExit(0 if passed == len(tests) else 1)
