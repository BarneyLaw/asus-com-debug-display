#!/usr/bin/env python3
"""Phase 2: Linux CPU package temperature daemon for post_motherboard_live.ino.

Streams "T{temp:02d}\\n" at 1 Hz over USB Serial (CH343, 115200 8N1) using
stdlib termios/fcntl with CH343 DTR/RTS release. Reads CPU package temperature
from psutil (if installed) or Linux sysfs (/sys/class/hwmon and
/sys/class/thermal) with zero mandatory external dependencies.
"""

import argparse
import fcntl
import glob
import os
import signal
import struct
import sys
import termios
import time
from typing import Optional

_RUNNING = True


def _handle_signal(_signum: int, _frame: object) -> None:
    global _RUNNING
    _RUNNING = False


def read_cpu_temp_psutil() -> Optional[float]:
    """Try reading CPU package temperature via psutil (optional dependency)."""
    try:
        import psutil  # type: ignore
    except ImportError:
        return None

    if not hasattr(psutil, "sensors_temperatures"):
        return None

    temps = psutil.sensors_temperatures()
    if not temps:
        return None

    # Prefer Intel coretemp / AMD k10temp package sensors
    for driver in ("coretemp", "k10temp", "zenpower", "acpitz"):
        entries = temps.get(driver)
        if not entries:
            continue
        for entry in entries:
            label = (entry.label or "").lower()
            if "package" in label or "tctl" in label or "tdie" in label:
                return float(entry.current)
        return float(entries[0].current)

    for entries in temps.values():
        if entries:
            return float(entries[0].current)
    return None


def read_cpu_temp_sysfs() -> Optional[float]:
    """Read CPU package temperature from Linux hwmon or thermal_zone sysfs."""
    # 1. Check /sys/class/hwmon for coretemp / k10temp
    for name_path in sorted(glob.glob("/sys/class/hwmon/hwmon*/name")):
        try:
            with open(name_path, "r", encoding="utf-8") as f:
                name = f.read().strip()
        except OSError:
            continue
        if name not in ("coretemp", "k10temp", "zenpower"):
            continue
        hwmon_dir = os.path.dirname(name_path)
        temp_inputs = sorted(glob.glob(os.path.join(hwmon_dir, "temp*_input")))
        for input_path in temp_inputs:
            label_path = input_path.replace("_input", "_label")
            label = ""
            if os.path.exists(label_path):
                try:
                    with open(label_path, "r", encoding="utf-8") as f:
                        label = f.read().strip().lower()
                except OSError:
                    pass
            if "package" in label or "tctl" in label or "tdie" in label:
                try:
                    with open(input_path, "r", encoding="utf-8") as f:
                        return int(f.read().strip()) / 1000.0
                except (OSError, ValueError):
                    pass
        if temp_inputs:
            try:
                with open(temp_inputs[0], "r", encoding="utf-8") as f:
                    return int(f.read().strip()) / 1000.0
            except (OSError, ValueError):
                pass

    # 2. Fallback to /sys/class/thermal/thermal_zone*
    for zone_type_path in sorted(glob.glob("/sys/class/thermal/thermal_zone*/type")):
        try:
            with open(zone_type_path, "r", encoding="utf-8") as f:
                ztype = f.read().strip().lower()
        except OSError:
            continue
        if "x86_pkg_temp" in ztype or "cpu" in ztype or "acpitz" in ztype:
            temp_path = os.path.join(os.path.dirname(zone_type_path), "temp")
            try:
                with open(temp_path, "r", encoding="utf-8") as f:
                    return int(f.read().strip()) / 1000.0
            except (OSError, ValueError):
                pass

    return None


def get_cpu_temp() -> Optional[int]:
    temp = read_cpu_temp_psutil()
    if temp is None:
        temp = read_cpu_temp_sysfs()
    if temp is None:
        return None
    return max(0, min(99, int(round(temp))))


def open_serial_ch343(port: str, release_dtr_rts: bool = True) -> int:
    fd = os.open(port, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
    try:
        attrs = termios.tcgetattr(fd)
        attrs[0] = 0
        attrs[1] = 0
        attrs[2] = termios.CS8 | termios.CREAD | termios.CLOCAL
        attrs[3] = 0
        attrs[4] = termios.B115200
        attrs[5] = termios.B115200
        termios.tcsetattr(fd, termios.TCSANOW, attrs)

        flags = fcntl.fcntl(fd, fcntl.F_GETFL)
        fcntl.fcntl(fd, fcntl.F_SETFL, flags & ~os.O_NONBLOCK)

        if release_dtr_rts:
            fcntl.ioctl(fd, 0x5417, struct.pack("I", 0x002 | 0x004))
    except Exception:
        os.close(fd)
        raise
    return fd


def main() -> None:
    parser = argparse.ArgumentParser(
        description="Stream CPU package temperature (Txx) to the ESP32-C6 display."
    )
    parser.add_argument(
        "port",
        nargs="?",
        default="/dev/ttyACM0",
        help="Serial port connected to ESP32-C6 CH343 (default: /dev/ttyACM0)",
    )
    parser.add_argument(
        "--interval",
        type=float,
        default=1.0,
        help="Polling interval in seconds (default: 1.0)",
    )
    parser.add_argument(
        "--no-dtr-release",
        action="store_true",
        help="Skip CH343 DTR/RTS release ioctl (for native ESP32-C6 USB port)",
    )
    args = parser.parse_args()

    signal.signal(signal.SIGINT, _handle_signal)
    signal.signal(signal.SIGTERM, _handle_signal)

    fd = open_serial_ch343(args.port, release_dtr_rts=not args.no_dtr_release)
    try:
        time.sleep(2.0)  # Allow ESP32-C6 to settle if port open toggled reset
        while _RUNNING:
            temp = get_cpu_temp()
            if temp is not None:
                os.write(fd, f"T{temp:02d}\n".encode("ascii"))
            time.sleep(args.interval)
    finally:
        os.close(fd)


if __name__ == "__main__":
    main()
