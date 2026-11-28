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


state = {
    "rain": 85,
    "ambient": 80,
    "motor": 0,
    "wiper_mode": 0,
    "lighting_mode": 2,
    "reset": 0,
    "doors": [0, 0, 0, 0],
    "sensor_tx": True,
    "driver_tx": True,
    "door_tx": True
}

lock = threading.Lock()

def configure(**values):
    with lock:
        state.update(values)

def healthy():
    configure(
        rain=85,
        ambient=80,
        motor=0,
        wiper_mode=0,
        lighting_mode=2,
        reset=0,
        doors=[0, 0, 0, 0],
        sensor_tx=True,
        driver_tx=True,
        door_tx=True
    )

def vehicle():
    with VirtualCAN() as bus:

        next_slow = 0

        while not stop.is_set():

            now = time.monotonic()

            with lock:
                s = dict(state)

            if now >= next_slow:

                if s["sensor_tx"]:
                    send(bus, 0x200, [
                        s["rain"],
                        s["ambient"],
                        s["motor"],
                        0, 0, 0, 0, 0
                    ])

                if s["driver_tx"]:
                    send(bus, 0x201, [
                        s["wiper_mode"],
                        0,
                        s["lighting_mode"],
                        s["reset"],
                        0, 0, 0, 0
                    ])

                next_slow = now + 0.05

            if s["door_tx"]:
                send(bus, 0x202,
                     s["doors"] + [1, 0, 0, 0])

            stop.wait(0.005)

def raw_request(bus, payload):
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




# BCM_RESPONSE_CORRELATION

def response_matches(payload, response):

    if not response:
        return False

    sid = payload[0]

    # Negative response must match requested SID
    if response[0] == 0x7F:
        return (
            len(response) == 3
            and response[1] == sid
        )

    # Positive response must match requested SID
    if response[0] != ((sid + 0x40) & 0xFF):
        return False

    # Session control, tester present, DTC subfunction
    if sid in (0x10, 0x19, 0x3E):
        return (
            len(response) >= 2
            and len(payload) >= 2
            and response[1] == (payload[1] & 0x7F)
        )

    # ReadDataByIdentifier
    if sid == 0x22:
        return (
            len(response) >= 3
            and len(payload) >= 3
            and response[1:3] == bytes(payload[1:3])
        )

    return True


def request(bus, payload):

    for attempt in range(3):

        response = raw_request(bus, payload)

        if response_matches(payload, response):
            return response

        print(
            "WARN | Unrelated UDS response | "
            f"Request={bytes(payload).hex(' ')} | "
            f"Response={response.hex(' ')}"
        )

        # Do not automatically repeat state-changing
        # diagnostic services.
        if payload[0] != 0x22:
            raise RuntimeError(
                "Unexpected diagnostic response"
            )

        time.sleep(0.15)

    raise RuntimeError(
        "Unable to correlate diagnostic response"
    )


import json
from pathlib import Path
from datetime import datetime

results = []

cfg = json.loads(
    Path(
        "autosar/configuration/diagnostics/Dem.json"
    ).read_text(encoding="utf-8-sig")
)

dtcs = [
    int(item["Number"], 0)
    for item in cfg["DTCs"]
]

assert len(dtcs) == 15

def check(name, condition, detail=""):
    ok = bool(condition)

    results.append({
        "test": name,
        "passed": ok,
        "detail": str(detail)
    })

    print(
        f'{"PASS" if ok else "FAIL"} | '
        f'{name} | {detail}'
    )

def did(bus, number):
    response = request(
        bus, [0x22, number >> 8, number & 255]
    )

    assert response[:3] == bytes([
        0x62, number >> 8, number & 255
    ]), response.hex()

    assert len(response) == 7

    return response[3:]

def mask(bus):
    return int.from_bytes(
        did(bus, 0xF202), "big"
    )

def records(bus, status=0xFF):
    response = request(
        bus, [0x19, 0x02, status]
    )

    assert response[:2] == b"\x59\x02"
    assert len(response) >= 3
    assert (len(response)-3) % 4 == 0

    return {
        int.from_bytes(response[i:i+3], "big"):
        response[i+3]
        for i in range(3, len(response), 4)
    }

def clear(bus):
    response = request(bus, [0x10, 0x03])

    assert response.startswith(b"\x50\x03")

    response = request(
        bus, [0x14, 0xFF, 0xFF, 0xFF]
    )

    assert response == b"\x54"

def recover():
    healthy()

    time.sleep(0.5)

    configure(reset=1)
    time.sleep(0.5)

    configure(reset=0)
    time.sleep(2.5)

def fault_case(bus, name, bits, changes,
               actuator_index=None,
               expected=None):

    recover()

    configure(**changes)
    time.sleep(1.5)

    active = mask(bus)
    failed = records(bus, 0x01)

    for bit in bits:

        check(
            name + " application bit " + str(bit),
            bool(active & (1 << bit)),
            f"mask=0x{active:08X}"
        )

        check(
            name + " DEM DTC " + str(bit),
            dtcs[bit] in failed and
            bool(failed[dtcs[bit]] & 1),
            f"DTC=0x{dtcs[bit]:06X}"
        )

    if actuator_index is not None:

        value = did(bus, 0xF201)[actuator_index]

        check(
            name + " actuator fallback",
            value == expected,
            f"actual={value}, expected={expected}"
        )

    recover()

    active = mask(bus)
    failed = records(bus, 0x01)

    for bit in bits:

        check(
            name + " recovery bit " + str(bit),
            not (active & (1 << bit))
        )

        check(
            name + " DEM recovery " + str(bit),
            dtcs[bit] not in failed
        )

worker = threading.Thread(
    target=vehicle, daemon=True
)

worker.start()

try:
    with VirtualCAN() as bus:

        print("\n===== 1. BASELINE =====")

        recover()

        check(
            "Healthy application mask",
            mask(bus) == 0
        )

        check(
            "Heavy rain wiper HIGH",
            did(bus, 0xF201)[0] == 3
        )

        print("\n===== 2. DEM MONITOR COMPLETION =====")

        clear(bus)
        time.sleep(3)

        pending = records(bus, 0x50)

        check(
            "All healthy monitors completed",
            not pending,
            pending
        )

        check(
            "No failed DTC after clear",
            not records(bus, 0xAF)
        )

        print("\n===== 3. WIPER FAULTS =====")

        fault_case(
            bus, "Rain range",
            [0], {"rain": 150}, 0, 0
        )

        fault_case(
            bus, "Rain and ambient timeout",
            [1, 5], {"sensor_tx": False}, 0, 0
        )

        fault_case(
            bus, "Wiper motor fault",
            [2], {"motor": 1}, 0, 0
        )

        fault_case(
            bus, "Invalid wiper mode",
            [3], {"wiper_mode": 255}, 0, 0
        )

        print("\n===== 4. LIGHTING FAULTS =====")

        fault_case(
            bus, "Ambient range",
            [4], {"ambient": 150}, 1, 1
        )

        fault_case(
            bus, "Invalid lighting mode",
            [6], {"lighting_mode": 255}, 1, 1
        )

        print("\n===== 5. DOOR FAULTS =====")

        for i, name in enumerate(
            ["FL", "FR", "RL", "RR"]
        ):
            doors = [0, 0, 0, 0]
            doors[i] = 2

            fault_case(
                bus, "Door " + name + " range",
                [7+i], {"doors": doors}, 2, 1
            )

        fault_case(
            bus, "Door communication timeout",
            [11, 12, 13, 14],
            {"door_tx": False}, 2, 1
        )

        print("\n===== 6. DRIVER TIMEOUT =====")

        fault_case(
            bus, "Driver communication timeout",
            [3, 6],
            {"driver_tx": False}, 0, 0
        )

        print("\n===== 7. NORMAL LIGHTING =====")

        recover()

        configure(ambient=20)
        time.sleep(1)

        check(
            "Darkness activates headlights",
            did(bus, 0xF201)[1] == 1
        )

        configure(ambient=80)
        time.sleep(3)

        check(
            "Brightness deactivates headlights",
            did(bus, 0xF201)[1] == 0
        )

        print("\n===== 8. NORMAL DOOR OPERATION =====")

        configure(doors=[1, 0, 0, 0])
        time.sleep(0.5)

        check(
            "Moving vehicle door warning",
            did(bus, 0xF201)[2] == 1
        )

        configure(doors=[0, 0, 0, 0])
        time.sleep(0.5)

        check(
            "Door warning clears",
            did(bus, 0xF201)[2] == 0
        )

        print("\n===== 9. NEGATIVE UDS =====")

        request(bus, [0x10, 0x01])

        for name, payload, nrc in [
            ("Unknown service",
             [0x99], [0x11]),

            ("Unknown DID",
             [0x22, 0xEE, 0xEE], [0x31]),

            ("Malformed ReadDID",
             [0x22, 0xF2], [0x13]),

            ("Clear denied in default session",
             [0x14, 0xFF, 0xFF, 0xFF],
             [0x7E, 0x7F, 0x31])
        ]:

            response = request(bus, payload)

            check(
                name,
                len(response) == 3 and
                response[0] == 0x7F and
                response[1] == payload[0] and
                response[2] in nrc,
                response.hex(" ").upper()
            )

        print("\n===== 10. FINAL CLEAR =====")

        recover()

        clear(bus)
        time.sleep(3)

        check(
            "All failure statuses cleared",
            not records(bus, 0xAF)
        )

        response = request(
            bus,
            [0x19, 0x04, 0x90, 0x01, 0x00, 0xFF]
        )

        check(
            "Rain freeze-frame records removed",
            response[:5] ==
            b"\x59\x04\x90\x01\x00"
            and len(response) == 6,
            response.hex(" ").upper()
        )

        check(
            "Final healthy application",
            mask(bus) == 0
        )

        time.sleep(10)

except Exception as exc:

    check("Unexpected test exception", False, repr(exc))

finally:

    stop.set()
    worker.join(timeout=2)

    passed = sum(r["passed"] for r in results)

    report = {
        "timestamp": datetime.now().isoformat(),
        "passed": passed,
        "failed": len(results)-passed,
        "total": len(results),
        "results": results
    }

    output = Path("reports")
    output.mkdir(exist_ok=True)

    (output / "bcm_validation.json").write_text(
        json.dumps(report, indent=4),
        encoding="utf-8"
    )

    print("\n===== FINAL VALIDATION RESULT =====")

    print(f"PASSED: {passed}/{len(results)}")
    print(f"FAILED: {len(results)-passed}")

    print("Report: reports/bcm_validation.json")

    raise SystemExit(
        0 if passed == len(results) else 1
    )
