
import time
from virtual_can import VirtualCAN

expected_ids = {0x210, 0x211}
received_ids = set()

with VirtualCAN(channel=0) as bus:

    print("Listening for BCM messages...")

    deadline = time.monotonic() + 5

    while time.monotonic() < deadline:

        try:
            frame = bus.receive()

        except TimeoutError:
            continue

        if frame is None:
            continue

        if frame.can_id in expected_ids:

            received_ids.add(frame.can_id)

            print(
                f"ID: 0x{frame.can_id:03X} "
                f"DLC: {len(frame.data)} "
                f"DATA: {frame.data.hex(' ')}"
            )

        if received_ids == expected_ids:
            break

print("\n===== TEST RESULTS =====")

for can_id in sorted(expected_ids):

    result = (
        "PASS"
        if can_id in received_ids
        else "FAIL"
    )

    print(f"0x{can_id:03X}: {result}")

print(
    "OVERALL:",
    "PASS" if received_ids == expected_ids
    else "FAIL"
)
