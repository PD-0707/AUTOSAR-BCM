
import socket
import struct
import time
import uuid
from dataclasses import dataclass

MULTICAST_IP = "224.244.224.245"
LOCAL_IP = "127.0.0.1"
BASE_PORT = 8000

FRAME_FORMAT = ">IB64sQ16s"
FRAME_SIZE = struct.calcsize(FRAME_FORMAT)


@dataclass
class CANFrame:
    can_id: int
    data: bytes
    timestamp: int = 0

    @property
    def dlc(self):
        return len(self.data)


class VirtualCAN:

    def __init__(self, channel=0, timeout=2.0):

        self.channel = channel
        self.port = BASE_PORT + channel
        self.node_uuid = uuid.uuid4().bytes

        # Receive socket
        self.rx_socket = socket.socket(
            socket.AF_INET,
            socket.SOCK_DGRAM,
            socket.IPPROTO_UDP
        )

        self.rx_socket.setsockopt(
            socket.SOL_SOCKET,
            socket.SO_REUSEADDR,
            1
        )

        self.rx_socket.bind(("", self.port))

        membership = (
            socket.inet_aton(MULTICAST_IP)
            + socket.inet_aton(LOCAL_IP)
        )

        self.rx_socket.setsockopt(
            socket.IPPROTO_IP,
            socket.IP_ADD_MEMBERSHIP,
            membership
        )

        self.rx_socket.settimeout(timeout)

        # Transmit socket
        self.tx_socket = socket.socket(
            socket.AF_INET,
            socket.SOCK_DGRAM,
            socket.IPPROTO_UDP
        )

        self.tx_socket.setsockopt(
            socket.IPPROTO_IP,
            socket.IP_MULTICAST_IF,
            socket.inet_aton(LOCAL_IP)
        )

        self.tx_socket.setsockopt(
            socket.IPPROTO_IP,
            socket.IP_MULTICAST_TTL,
            0
        )

        self.tx_socket.setsockopt(
            socket.IPPROTO_IP,
            socket.IP_MULTICAST_LOOP,
            1
        )

    def encode(self, frame):

        if not 0 <= frame.can_id <= 0xFFFFFFFF:
            raise ValueError("Invalid wire CAN ID")

        if frame.dlc > 64:
            raise ValueError("Payload exceeds 64 bytes")

        payload = frame.data.ljust(64, b"\x55")

        timestamp = (
            frame.timestamp
            or time.monotonic_ns() // 1000
        )

        return struct.pack(
            FRAME_FORMAT,
            frame.can_id,
            frame.dlc,
            payload,
            timestamp,
            self.node_uuid
        )

    def decode(self, packet):

        if len(packet) != FRAME_SIZE:
            raise ValueError("Invalid packet size")

        can_id, dlc, payload, timestamp, sender = (
            struct.unpack(FRAME_FORMAT, packet)
        )

        if dlc > 64:
            raise ValueError("Invalid payload length")

        # Ignore our own transmitted packets
        if sender == self.node_uuid:
            return None

        return CANFrame(
            can_id=can_id,
            data=payload[:dlc],
            timestamp=timestamp
        )

    def send(self, frame):

        packet = self.encode(frame)

        return self.tx_socket.sendto(
            packet,
            (MULTICAST_IP, self.port)
        )

    def receive(self):

        try:
            packet, _ = self.rx_socket.recvfrom(1024)
        except socket.timeout:
            return None

        return self.decode(packet)

    def close(self):

        self.rx_socket.close()
        self.tx_socket.close()

    def __enter__(self):
        return self

    def __exit__(self, exc_type, exc_value, traceback):
        self.close()


if __name__ == "__main__":

    print("AUTOSAR Virtual CAN Monitor")
    print("---------------------------")
    print(f"Multicast IP: {MULTICAST_IP}")
    print(f"Wire frame size: {FRAME_SIZE} bytes")

    try:
        with VirtualCAN(channel=0) as bus:

            print(f"CAN channel: {bus.channel}")
            print(f"UDP port: {bus.port}")
            print("Waiting for CAN frames...")

            while True:

                frame = bus.receive()

                if frame is not None:
                    print(
                        f"ID=0x{frame.can_id:08X} | "
                        f"DLC={frame.dlc} | "
                        f"DATA={frame.data.hex(' ').upper()}"
                    )
                else:
                    print("No new frame")

    except KeyboardInterrupt:
        print("\nCAN monitor stopped")
