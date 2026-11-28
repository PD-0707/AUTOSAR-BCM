from pathlib import Path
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



import sys

mode = sys.argv[1] if len(sys.argv) > 1 else "verify"

DTC = 0x900100

def stored(bus):
    response = request(bus, [0x19, 0x02, 0xFF])

    print("Stored DTCs:", response.hex(" ").upper())

    assert response.startswith(b"\x59\x02")
    assert len(response) >= 3
    assert (len(response) - 3) % 4 == 0

    return {
        int.from_bytes(response[i:i+3], "big"):
        response[i+3]
        for i in range(3, len(response), 4)
    }

def freeze_frame(bus):
    response = request(
        bus,
        [0x19, 0x04, 0x90, 0x01, 0x00, 0xFF]
    )

    print("Freeze frame:", response.hex(" ").upper())

    assert response.startswith(
        b"\x59\x04\x90\x01\x00"
    )

    assert len(response) > 6

    return response[6:]

worker = threading.Thread(
    target=vehicle, daemon=True
)

worker.start()

try:
    with VirtualCAN() as bus:

        rain = 85
        time.sleep(3)

        if mode == "prepare":

            print("\n===== PREPARE PERSISTENCE =====")

            rain = 150
            time.sleep(2)

            rain = 85
            time.sleep(2)

            dtcs = stored(bus)

            assert DTC in dtcs
            assert not (dtcs[DTC] & 1)

            data = freeze_frame(bus)

            Path("hil/persistence_snapshot.hex").write_text(
                data.hex()
            )

            print("Waiting for memory jobs...")
            time.sleep(10)

            print("PASS: Pre-restart evidence saved")

        elif mode == "verify":

            print("\n===== VERIFY PERSISTENCE =====")

            dtcs = stored(bus)

            assert DTC in dtcs, "DTC not retained"

            print("PASS: Rain DTC survived restart")

            expected = bytes.fromhex(
                Path(
                    "hil/persistence_snapshot.hex"
                ).read_text()
            )

            actual = freeze_frame(bus)

            assert actual == expected, (
                "Freeze-frame contents changed"
            )

            print("PASS: Freeze frames survived restart")

        elif mode == "clear":

            print("\n===== CLEAR DIAGNOSTICS =====")

            response = request(bus, [0x10, 0x03])

            assert response.startswith(b"\x50\x03")

            print("PASS: Extended session entered")

            response = request(
                bus, [0x14, 0xFF, 0xFF, 0xFF]
            )

            print("Clear response:", response.hex(" "))

            assert response == b"\x54"

            print("PASS: Clear DTC accepted")

            time.sleep(2)

            dtcs = stored(bus)

            failure_bits = 0xAF

            uncleared = {
                dtc: status
                for dtc, status in dtcs.items()
                if status & failure_bits
            }

            assert not uncleared, (
                f"Failure status retained: {uncleared}"
            )

            print("PASS: All DTC failure bits cleared")

            active = request(bus, [0x19, 0x02, 0x01])

            print("Active DTCs:", active.hex(" "))

            assert active.startswith(b"\x59\x02")
            assert len(active) == 3

            print("PASS: No active DTCs")

            response = request(
                bus,
                [0x19, 0x04, 0x90, 0x01, 0x00, 0xFF]
            )

            print(
                "Post-clear freeze frame:",
                response.hex(" ").upper()
            )

            time.sleep(10)

        else:
            raise ValueError("Unknown test mode")

finally:
    stop.set()
    worker.join(timeout=2)

print("\nTEST COMPLETED")

