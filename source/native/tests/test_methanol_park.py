"""Check the MEthanol-only collector pipe against a local fake gateway."""
import socket
import struct
import subprocess
import unittest
from test_transport import BIN, exact, frame


class Park(unittest.TestCase):
    def check_pair(self, gear, speed, expected):
        with socket.socket() as server:
            server.bind(("127.0.0.1", 0))
            server.listen()
            server.settimeout(4)
            args = [BIN, "--host", "127.0.0.1", "--port", str(server.getsockname()[1]),
                    "--session", "--me-park", "--signals", str(1 << 20), "--cycles", "1"]
            with subprocess.Popen(args, stdout=subprocess.PIPE, stderr=subprocess.PIPE) as proc:
                with server.accept()[0] as conn:
                    conn.settimeout(3)
                    requests = []
                    while True:
                        first = conn.recv(1)
                        if not first:
                            break
                        length, control = struct.unpack(">IH", first + exact(conn, 5))
                        self.assertEqual(control, 1)
                        request = exact(conn, length)
                        requests.append(request.hex())
                        data = {"f41822da2e": gear, "f412010d": speed,
                                "f4120101": "410100070000", "f412012f": "412f80"}.get(request.hex())
                        reply = bytes.fromhex(data) if data else bytes([0x7f, request[2], 0x31])
                        conn.sendall(frame(1, bytes([request[1], 0xf4]) + reply))
                output, err = proc.communicate(timeout=5)
                self.assertEqual(proc.returncode, 0, err)
                stamp, tag, stationary = struct.unpack("=QII", output)
                self.assertGreater(stamp, 0)
                self.assertEqual((tag, stationary), (0x4d455031, expected))
                self.assertEqual(requests[0], "f41822da2e")
                self.assertEqual("f412010d" in requests, gear == "62da2e0006")

    def test_park_and_speed(self):
        for gear, speed, expected in [
                ("62da2e0006", "410d00", 1), ("62da2e0006", "410d01", 0),
                ("62da2e0006", "7f0131", 0), ("62da2e0005", "410d00", 0),
                ("62da2e00", "410d00", 0), ("7f2231", "410d00", 0)]:
            with self.subTest(gear=gear, speed=speed):
                self.check_pair(gear, speed, expected)


if __name__ == "__main__":
    unittest.main()
