
import time

from virtual_can import VirtualCAN, CANFrame


# AUTOSAR diagnostic configuration
REQUEST_ID = 0x731
RESPONSE_ID = 0x732
FUNCTIONAL_ID = 0x7DF

CAN_CHANNEL = 0
FRAME_LENGTH = 8
PADDING = 0x55

RESPONSE_TIMEOUT = 2.0
PENDING_TIMEOUT = 6.0


NRC_CODES = {
    0x10: "General Reject",
    0x11: "Service Not Supported",
    0x12: "Subfunction Not Supported",
    0x13: "Incorrect Message Length or Format",
    0x21: "Busy Repeat Request",
    0x22: "Conditions Not Correct",
    0x24: "Request Sequence Error",
    0x31: "Request Out Of Range",
    0x33: "Security Access Denied",
    0x78: "Response Pending",
    0x7E: "Subfunction Not Supported In Session",
    0x7F: "Service Not Supported In Session",
}


class DiagnosticTester:

    def __init__(self, bus):
        self.bus = bus

    def send_frame(self, payload):

        if len(payload) > FRAME_LENGTH:
            raise ValueError("CAN payload too large")

        data = payload.ljust(
            FRAME_LENGTH,
            bytes([PADDING])
        )

        self.bus.send(
            CANFrame(
                can_id=REQUEST_ID,
                data=data
            )
        )

        print(
            f"TX 0x{REQUEST_ID:03X}: "
            f"{data.hex(' ').upper()}"
        )

    def send_request(self, request):

        # ISO-TP single-frame request
        if not 1 <= len(request) <= 7:
            raise ValueError(
                "Only single-frame requests supported"
            )

        payload = bytes([len(request)]) + request

        self.send_frame(payload)

    def receive_frame(self, deadline):

        while time.monotonic() < deadline:

            frame = self.bus.receive()

            if frame is None:
                continue

            # Ignore unrelated CAN traffic
            if frame.can_id != RESPONSE_ID:
                continue

            if not frame.data:
                continue

            print(
                f"RX 0x{RESPONSE_ID:03X}: "
                f"{frame.data.hex(' ').upper()}"
            )

            return frame.data

        raise TimeoutError("Diagnostic response timeout")

    def send_flow_control(self):

        # 0x30: Continue To Send
        # BS = 0: No additional block limit
        # STmin = 0 ms
        self.send_frame(
            bytes([0x30, 0x00, 0x00])
        )

    def receive_response(self, deadline):

        data = self.receive_frame(deadline)

        frame_type = data[0] >> 4

        # ISO-TP Single Frame
        if frame_type == 0:

            length = data[0] & 0x0F

            if length == 0 or length > len(data) - 1:
                raise ValueError(
                    "Invalid single-frame length"
                )

            return data[1:1 + length]

        # ISO-TP First Frame
        if frame_type == 1:

            if len(data) < 3:
                raise ValueError("Invalid first frame")

            total_length = (
                ((data[0] & 0x0F) << 8)
                | data[1]
            )

            if total_length <= 7:
                raise ValueError(
                    "Invalid multi-frame length"
                )

            response = bytearray(data[2:])

            self.send_flow_control()

            expected_sequence = 1

            # Receive Consecutive Frames
            while len(response) < total_length:

                cf_deadline = min(
                    deadline,
                    time.monotonic() + 1.0
                )

                cf = self.receive_frame(cf_deadline)

                if len(cf) < 2:
                    raise ValueError(
                        "Empty consecutive frame"
                    )

                if cf[0] >> 4 != 2:
                    raise ValueError(
                        "Expected consecutive frame"
                    )

                sequence = cf[0] & 0x0F

                if sequence != expected_sequence:
                    raise ValueError(
                        "ISO-TP sequence mismatch"
                    )

                response.extend(cf[1:])

                expected_sequence = (
                    expected_sequence + 1
                ) % 16

            return bytes(response[:total_length])

        raise ValueError(
            f"Unexpected ISO-TP frame type: {frame_type}"
        )

    def request(self, request):

        self.send_request(request)

        deadline = (
            time.monotonic() + RESPONSE_TIMEOUT
        )

        absolute_deadline = (
            time.monotonic() + 30.0
        )

        while True:

            response = self.receive_response(deadline)

            if not response:
                raise ValueError("Empty UDS response")

            # Negative Response
            if response[0] == 0x7F:

                if len(response) < 3:
                    raise ValueError(
                        "Malformed negative response"
                    )

                if response[1] != request[0]:
                    raise ValueError(
                        "Unexpected response SID"
                    )

                nrc = response[2]

                if nrc == 0x78:

                    print("ECU response pending...")

                    deadline = min(
                        time.monotonic() + PENDING_TIMEOUT,
                        absolute_deadline
                    )

                    continue

                description = NRC_CODES.get(
                    nrc,
                    "Unknown NRC"
                )

                raise RuntimeError(
                    f"NRC 0x{nrc:02X}: {description}"
                )

            expected_sid = request[0] + 0x40

            if response[0] != expected_sid:
                raise ValueError(
                    "Unexpected positive response SID"
                )

            return response

    def tester_present(self):

        return self.request(
            bytes([0x3E, 0x00])
        )

    def default_session(self):

        return self.request(
            bytes([0x10, 0x01])
        )

    def read_did(self, did):

        return self.request(
            bytes([
                0x22,
                (did >> 8) & 0xFF,
                did & 0xFF
            ])
        )

    def read_dtc_count(self):

        return self.request(
            bytes([0x19, 0x01, 0xFF])
        )


def run_diagnostic_tests():

    passed = 0
    failed = 0

    print("=" * 50)
    print("AUTOSAR ECU - DIAGNOSTIC VALIDATION")
    print("=" * 50)

    with VirtualCAN(
        channel=CAN_CHANNEL,
        timeout=0.05
    ) as bus:

        tester = DiagnosticTester(bus)

        tests = [
            (
                "Tester Present",
                tester.tester_present,
                b"\x7E\x00",
                2
            ),
            (
                "Default Session",
                tester.default_session,
                b"\x50\x01",
                2
            ),
            (
                "Read Fingerprint F15B",
                lambda: tester.read_did(0xF15B),
                b"\x62\xF1\x5B",
                13
            ),
            (
                "Read DID AB02",
                lambda: tester.read_did(0xAB02),
                b"\x62\xAB\x02",
                13
            ),
            (
                "Read DTC Count",
                tester.read_dtc_count,
                b"\x59\x01",
                6
            ),
        ]

        for name, function, expected, min_length in tests:

            print("\n" + "-" * 50)
            print("TEST:", name)

            try:

                response = function()

                print(
                    "UDS RESPONSE:",
                    response.hex(" ").upper()
                )

                if (
                    response.startswith(expected)
                    and len(response) >= min_length
                ):

                    print("RESULT: PASS")
                    passed += 1

                    if name == "Read DTC Count":

                        dtc_count = int.from_bytes(
                            response[4:6],
                            byteorder="big"
                        )

                        print("DTC count:", dtc_count)

                else:

                    print("RESULT: FAIL")
                    failed += 1

            except (
                TimeoutError,
                RuntimeError,
                ValueError,
                OSError
            ) as error:

                print("RESULT: FAIL")
                print("REASON:", error)
                failed += 1

            time.sleep(0.3)

    print("\n" + "=" * 50)
    print("DIAGNOSTIC TEST SUMMARY")
    print("=" * 50)

    print("Total tests:", passed + failed)
    print("Passed:", passed)
    print("Failed:", failed)

    if failed == 0:
        print("OVERALL RESULT: PASS")
    else:
        print("OVERALL RESULT: FAIL")


if __name__ == "__main__":
    run_diagnostic_tests()
