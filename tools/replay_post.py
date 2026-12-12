#!/usr/bin/env python3
"""Replay a captured POST code sequence over USB Serial to post_usb_tester.ino.

Uses Python's built-in termios and fcntl (zero external dependencies) to
configure 115200 8N1 raw mode directly on the open file descriptor and release
CH343 DTR/RTS lines so the ESP32-C6 is not held in reset after a Linux replug.
"""

import fcntl
import os
import struct
import sys
import termios
import time


def main() -> None:
    if len(sys.argv) < 3:
        print("Usage: python3 replay_post.py /dev/ttyACM0 data/z890a_boot_sequence.txt")
        sys.exit(1)

    port, path = sys.argv[1], sys.argv[2]
    with open(path, "r", encoding="utf-8") as f:
        codes = f.read().split()

    fd = os.open(port, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
    try:
        # Configure 115200 8N1 raw mode directly on this open handle
        attrs = termios.tcgetattr(fd)
        attrs[0] = 0
        attrs[1] = 0
        attrs[2] = termios.CS8 | termios.CREAD | termios.CLOCAL
        attrs[3] = 0
        attrs[4] = termios.B115200
        attrs[5] = termios.B115200
        termios.tcsetattr(fd, termios.TCSANOW, attrs)

        # Restore blocking mode for reliable writes
        flags = fcntl.fcntl(fd, fcntl.F_GETFL)
        fcntl.fcntl(fd, fcntl.F_SETFL, flags & ~os.O_NONBLOCK)

        # Release DTR & RTS on CH343 so the board is not held in reset/download
        # (Comment out the line below if plugged into the right-hand native ESP32C6 port)
        fcntl.ioctl(fd, 0x5417, struct.pack("I", 0x002 | 0x004))

        time.sleep(2.0)  # Give ESP32-C6 time to boot if opening the port reset it
        for c in codes:
            print("Showing:", c, flush=True)
            os.write(fd, (c + "\n").encode("ascii"))
            time.sleep(0.25)

        input("Replay finished. Press Enter to close port...")
    finally:
        os.close(fd)


if __name__ == "__main__":
    main()
