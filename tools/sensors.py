"""Read-only monitor for the MCU-Link serial port on macOS (Python 3)."""
import argparse
import glob
import os
import re
import select
import termios
import time
import tty

# The MCUXpresso integer formatter may space-pad a single hex digit.
PACKET = re.compile(rb"LF (\w+) DIP=([0-9a-f]+) raw= *([0-9a-f]{1,2}) center=([01])", re.I)


def monitor(port, seconds):
    fd = os.open(port, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
    original = termios.tcgetattr(fd)
    try:
        tty.setraw(fd)
        config = termios.tcgetattr(fd)
        config[4] = config[5] = termios.B115200
        termios.tcsetattr(fd, termios.TCSANOW, config)
        start = time.monotonic()
        buffer = b""
        previous = None
        changes = 0
        print("Stânga → dreapta, niveluri digitale brute. Lasă DIP 1 pe OFF.")
        while not seconds or time.monotonic() - start < seconds:
            if not select.select([fd], [], [], 0.25)[0]:
                continue
            data = os.read(fd, 4096)
            if not data:
                break
            *lines, buffer = (buffer + data).split(b"\n")
            for line in lines:
                packet = PACKET.search(line)
                if not packet:
                    continue
                state, dip, raw, center = packet.groups()
                value = int(raw, 16)
                if previous is not None:
                    changes |= previous ^ value
                previous = value
                bits = format(value, "08b")[::-1]
                switches = format(int(dip, 16), "04b")[::-1]
                print(f"{state.decode():4}   {bits}   {value:02X}   DIP 1234={switches}"
                      f"   centru={'DA' if center == b'1' else 'nu'}"
                      f"   senzori care au comutat={bin(changes).count('1')}/8", flush=True)
    finally:
        try:
            termios.tcsetattr(fd, termios.TCSANOW, original)
        finally:
            os.close(fd)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port")
    parser.add_argument("--seconds", type=float, default=0)
    args = parser.parse_args()
    ports = [args.port] if args.port else glob.glob("/dev/cu.usbmodem*")
    if len(ports) != 1:
        parser.error("Indică portul MCU-Link cu --port. Porturi detectate: " + ", ".join(ports))
    try:
        monitor(ports[0], args.seconds)
    except KeyboardInterrupt:
        pass
