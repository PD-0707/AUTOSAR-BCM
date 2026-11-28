
import time
from virtual_can import VirtualCAN, CANFrame

cases = [
    (0,   0),
    (20,  2),
    (50,  1),
    (80,  3),
    (100, 3),
    (150, 0),
    (0,   0),
]

passed = 0

with VirtualCAN(channel=0) as bus:

    for rain, expected in cases:

        payload = bytes([
            rain, 80, 0, 0,
            0, 0, 0, 0
        ])

        start = time.monotonic()
        deadline = start + 2.0
        actual = None
        success = False

        while time.monotonic() < deadline:

            bus.send(CANFrame(
    can_id=0x200,
    data=payload,
    timestamp=time.monotonic_ns() // 1000
))

            try:
                frame = bus.receive()
            except TimeoutError:
                continue

            if frame is None:
                continue

            if frame.can_id != 0x210:
                continue

            if len(frame.data) != 8:
                continue

            # Allow application and cyclic COM updates.
            if time.monotonic() - start < 0.3:
                continue

            actual = frame.data[0]

            if actual == expected:
                success = True
                break

        if success:
            passed += 1

        result = "PASS" if success else "FAIL"

        print(
            f"Rain={rain:3} | "
            f"Expected={expected} | "
            f"Actual={actual} | {result}"
        )

print(f"\nTOTAL: {passed}/{len(cases)}")
print(
    "OVERALL:",
    "PASS" if passed == len(cases)
    else "FAIL"
)
