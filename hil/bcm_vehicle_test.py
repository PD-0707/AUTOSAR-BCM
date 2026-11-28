import time
import threading
import socket
from virtual_can import VirtualCAN, CANFrame

vehicle = {
    "rain": 0,
    "ambient": 80,
    "motor_fault": 0,
    "wiper_mode": 0,
    "button": 0,
    "lighting_mode": 2,
    "reset": 0,
    "doors": [0, 0, 0, 0],
    "moving": 1,
    "sensor_enabled": True,
    "driver_enabled": True,
    "door_enabled": True,
}

lock = threading.Lock()
stop = threading.Event()

latest = {}
passed = 0
total = 0


def update(**values):
    with lock:
        vehicle.update(values)


def transmit(bus, can_id, data):
    bus.send(CANFrame(
        can_id=can_id,
        data=bytes(data),
        timestamp=time.monotonic_ns() // 1000
    ))


def vehicle_task(bus):
    next_slow = 0.0

    while not stop.is_set():
        now = time.monotonic()

        with lock:
            v = vehicle.copy()
            v["doors"] = vehicle["doors"].copy()

        if now >= next_slow:
            next_slow = now + 0.1

            if v["sensor_enabled"]:
                transmit(bus, 0x200, [
                    v["rain"],
                    v["ambient"],
                    v["motor_fault"],
                    0, 0, 0, 0, 0
                ])

            if v["driver_enabled"]:
                transmit(bus, 0x201, [
                    v["wiper_mode"],
                    v["button"],
                    v["lighting_mode"],
                    v["reset"],
                    0, 0, 0, 0
                ])

        if v["door_enabled"]:
            transmit(bus, 0x202, [
                *v["doors"],
                v["moving"],
                0, 0, 0
            ])

        stop.wait(0.01)


def receiver_task(bus):
    while not stop.is_set():
        try:
            frame = bus.receive()
        except (TimeoutError, socket.timeout):
            continue

        if frame is None or len(frame.data) != 8:
            continue

        with lock:
            if frame.can_id == 0x210:
                d = frame.data

                latest.update({
                    "wiper": d[0],
                    "headlight": d[1] & 1,
                    "door_warning": (d[1] >> 1) & 1,
                    "interior_light": (d[1] >> 2) & 1,
                    "ready": (d[1] >> 3) & 1,
                    "open_mask": d[2],
                    "unknown_mask": d[3],
                    "actuator_rx": time.monotonic(),
                })

            elif frame.can_id == 0x211:
                latest.update({
                    "active": int.from_bytes(
                        frame.data[:4], "little"
                    ),
                    "historical": int.from_bytes(
                        frame.data[4:], "little"
                    ),
                    "diagnostic_rx": time.monotonic(),
                })


def check(name, field, expected, wait=1.0, mask=None):
    global passed, total

    total += 1

    time.sleep(wait)

    with lock:
        actual = latest.get(field)

        timestamp_key = (
            "diagnostic_rx"
            if field in ("active", "historical")
            else "actuator_rx"
        )

        received = latest.get(timestamp_key, 0)

    fresh = time.monotonic() - received < 0.5

    if actual is not None and mask is not None:
        actual &= mask

    success = fresh and actual == expected

    if success:
        passed += 1

    result = "PASS" if success else "FAIL"

    print(
        f"{name:35} "
        f"Expected={expected} "
        f"Actual={actual} {result}"
    )


with VirtualCAN(channel=0) as bus:

    tx = threading.Thread(
        target=vehicle_task,
        args=(bus,),
        daemon=True
    )

    rx = threading.Thread(
        target=receiver_task,
        args=(bus,),
        daemon=True
    )

    tx.start()
    rx.start()

    try:
        print("\n===== STARTUP =====")

        check("System ready", "ready", 1, 2)
        check("No active faults", "active", 0)

        print("\n===== WIPER =====")

        update(rain=0)
        check("Dry windshield", "wiper", 0)

        update(rain=20)
        check("Light rain", "wiper", 2)

        update(rain=50)
        check("Moderate rain", "wiper", 1)

        update(rain=80)
        check("Heavy rain", "wiper", 3)

        update(rain=150)
        check("Invalid rain inhibits wiper", "wiper", 0)
        check("Rain range fault", "active", 1, mask=1)

        update(rain=80)
        check("Rain sensor recovery", "wiper", 3, 2)
        check("Range fault cleared", "active", 0, mask=1)
        check("Range fault history", "historical", 1, mask=1)

        print("\n===== LIGHTING =====")

        update(ambient=20)
        check("Darkness headlights ON", "headlight", 1)

        update(ambient=80)
        check("Daylight headlights OFF", "headlight", 0, 3)

        print("\n===== DOORS =====")

        update(doors=[1, 0, 0, 0])
        check("Front-left door open", "open_mask", 1)
        check("Moving vehicle warning", "door_warning", 1)
        check("Interior light ON", "interior_light", 1)

        update(doors=[0, 0, 0, 0])
        check("All doors closed", "open_mask", 0)
        check("Door warning cleared", "door_warning", 0)

        print("\n===== COMMUNICATION LOSS =====")

        update(sensor_enabled=False)

        check("Sensor timeout wiper OFF", "wiper", 0)
        check("Sensor timeout not ready", "ready", 0)
        check("Rain stale fault", "active", 2, mask=2)

        update(sensor_enabled=True)

        check("Sensor communication recovery", "wiper", 3, 2)
        check("Sensor faults cleared", "active", 0)

        update(door_enabled=False)

        check("Door timeout unknown mask", "unknown_mask", 15)
        check("Door timeout warning", "door_warning", 1)
        check("Door timeout not ready", "ready", 0)

        update(door_enabled=True)

        check("Door communication recovery", "unknown_mask", 0, 2)

        update(driver_enabled=False)

        check("Driver timeout wiper OFF", "wiper", 0)
        check("Driver timeout headlights ON", "headlight", 1)
        check("Driver timeout not ready", "ready", 0)

        update(driver_enabled=True)

        check("Driver communication recovery", "ready", 1, 2)
        check("Final active faults", "active", 0)

    finally:
        stop.set()
        tx.join(timeout=3)
        rx.join(timeout=3)

print("\n===== FINAL RESULTS =====")
print(f"TOTAL: {passed}/{total}")
print("OVERALL:", "PASS" if passed == total else "FAIL")
