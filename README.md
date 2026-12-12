# ASUS `COM_DEBUG` POST Code & CPU Temp 7-Segment Display

An external 2-digit 7-segment POST code and CPU temperature display for ASUS motherboards that omit an onboard Q-Code LED but expose a `COM_DEBUG` header.

Built and verified on an **ASUS ROG Strix Z890-A** using an **ESP32-C6** and a **5621AS** 2-digit Common Cathode 7-segment display.

> **Compatibility:** This project works only with ASUS motherboards that have a `COM_DEBUG` header streaming 3.3V TTL UART Port 80 POST codes (`SOUTC_P80`, 115200 8N1). Differences in POST code tables between ASUS models do not affect the hardware or firmware,instead refer to your motherboard manual for code definitions.

---

## Features

1. **POST Mode (Default at power-on):** Reads raw single-byte hex POST codes (`0x00`–`0xFF`) from the motherboard's `COM_DEBUG` (`SOUTC_P80`) pin at **115200 baud (8N1)** and displays them live in hex (`00`–`FF`, decimal point OFF).
2. **CPU Temp Mode (Once OS boots):** Automatically switches to displaying CPU package temperature (`00`–`99`, right-hand decimal point ON) whenever a host daemon sends `Txx\n` (e.g., `T48\n`) over USB Serial.
3. **Automatic Reboot Watchdog:** If USB temperature packets stop for **5 seconds** (PC reboot, shutdown, or OS crash), the firmware automatically reverts to **POST Mode**.

### Rollout Phases

* **Phase 1 (Verified & Ready):** Live motherboard POST code display via `COM_DEBUG` (`SOUTC_P80` + `GND`), powered over USB-C (`CH343` port).
* **Phase 2 (In Progress):** Connect the ESP32-C6 internally via a 9-pin USB 2.0 motherboard header-to-USB-C adapter and run a lightweight background daemon (`tools/cpu_temp_daemon.py` on Linux, or `LibreHardwareMonitor` on Windows) to stream `Txx\n` over USB Serial. Production firmware already supports Phase 2 with zero reflashing.

---

## Critical Safety Warnings

Before wiring anything to your motherboard, read [docs/WIRING.md](docs/WIRING.md) in full:

1. **Power off the PC and switch the PSU OFF** before connecting or disconnecting `COM_DEBUG` wires.
2. **Never connect `+3V` or `O_COM1_TXD1`** from `COM_DEBUG` to the ESP32-C6. USB powers the board; connecting `+3V` causes 3.3V rail contention.
3. **Never wire a 5V board (e.g., Arduino Uno) to `COM_DEBUG`.** 5V logic/pull-ups can back-feed and damage the motherboard's 3.3V Super I/O chip.
4. **Always place a 1 kΩ series resistor** on `SOUTC_P80` → `GPIO 18`, and keep `Serial1` initialized as **RX-only** (`TX = -1`).

---

## Repository Layout

```text
asus-com-debug-display/
├── README.md
├── docs/
│   ├── WIRING.md                              # Pinouts, breadboard mapping, resistor math, safety rules
│   ├── COMPILE_AND_FLASH.md                   # Linux Arduino IDE 2 setup, ESP32-C6 Tools settings, bench test
│   └── TROUBLESHOOTING.md                     # Boot-loop fixes, CH343 serial quirks, brltty fix
├── firmware/
│   ├── post_motherboard_live/
│   │   └── post_motherboard_live.ino          # Production ESP32-C6 firmware (UART1 POST + USB Temp)
│   ├── post_usb_tester/
│   │   └── post_usb_tester.ino                # USB replay tester firmware (for bench testing)
│   └── optional_half_digit_mux.ino            # Optional 4-phase refreshDisplay() for 220 Ω @ 3.3V
├── tools/
│   ├── replay_post.py                         # Zero-dependency Linux termios POST sequence replay script
│   ├── capture_cp210x.sh                      # Helper to capture raw hex from a CP210x USB-UART adapter
│   ├── cpu_temp_daemon.py                     # Phase 2: Linux CPU temp streamer (sysfs / psutil)
│   └── cpu-temp-display.service               # Phase 2: systemd user unit for cpu_temp_daemon.py
└── data/
    └── z890a_boot_sequence.txt                # Verified raw hex POST capture from ASUS ROG Strix Z890-A
```

---

## Bill of Materials (BOM)

| Component | Exact Model / Spec | Notes |
| :--- | :--- | :--- |
| **Motherboard** | ASUS ROG Strix Z890-A (or any ASUS board with `COM_DEBUG`) | 6-1 pin `COM_DEBUG` header (`SOUTC_P80`, 3.3V TTL UART, 115200 8N1) |
| **Microcontroller** | Dual-USB-C ESP32-C6 Dev Kit (`CH343` + `ESP32C6`) | Native 3.3V logic; left USB-C port uses CH343 UART bridge |
| **7-Segment Display** | **5621AS** (0.56", 2-digit, Common Cathode, Red) | $V_f \approx 1.8\text{ V}$; 10-pin ($2 \times 5$) multiplexed |
| **Segment Resistors** | $8 \times 1\text{ k}\Omega$ | $\approx 1.5\text{ mA}$/seg at 3.3V ($\approx 12\text{ mA}$ max per digit pin) |
| **Signal Protection Resistor** | $1 \times 1\text{ k}\Omega$ | In series on `SOUTC_P80` → `GPIO 18` to protect Super I/O |
| **Wiring** | Breadboard + Male-to-Male & Female-to-Male jumpers | ESP32-C6 dev kit is wider than standard breadboard center columns |
| **Bench/Debug Gear (Optional)** | Silicon Labs CP210x (`10c4:ea60`), DMM | For verifying `COM_DEBUG` pinout and capturing raw POST streams |

---

## Quickstart

1. **Wire the 5621AS display** to the ESP32-C6 using eight 1 kΩ segment resistors as detailed in [docs/WIRING.md](docs/WIRING.md).
2. **Bench-test over USB (optional):** Flash [`firmware/post_usb_tester/post_usb_tester.ino`](firmware/post_usb_tester/post_usb_tester.ino) and replay the captured Z890-A boot sequence:
   ```bash
   python3 tools/replay_post.py /dev/ttyACM0 data/z890a_boot_sequence.txt
   ```
3. **Flash production firmware:** Open [`firmware/post_motherboard_live/post_motherboard_live.ino`](firmware/post_motherboard_live/post_motherboard_live.ino) in Arduino IDE 2 and flash using the settings in [docs/COMPILE_AND_FLASH.md](docs/COMPILE_AND_FLASH.md).
4. **Connect to `COM_DEBUG`:** With the PC powered off and PSU switched OFF, connect `GND` → `GND` and `SOUTC_P80` → `1 kΩ` → `GPIO 18`. Power the ESP32-C6 via USB-C and boot the PC.

---

## Phase 2 Roadmap

* **Linux CPU Temp Daemon:** `tools/cpu_temp_daemon.py` and `tools/cpu-temp-display.service` are included for testing CPU package temperature streaming (`Txx\n` at 1 Hz).
* **Windows Support:** Optional daemon support via `LibreHardwareMonitor` / `HWiNFO64` shared memory.
* **Optional Firmware Tweak:** Add a configurable option in `post_motherboard_live.ino` to ignore the trailing `00` that the ASUS Z890-A emits immediately after `A0`, so the display holds `A0` until the OS temp daemon takes over.
* **Shutdown Behavior Verification:** Shutdowns also emit POST codes; long-term behavior across sleep/shutdown cycles still needs full verification.
