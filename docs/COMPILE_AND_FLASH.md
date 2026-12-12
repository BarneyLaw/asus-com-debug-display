# Compile, Flash & Bench Testing (Linux / Kubuntu)

## 1. Arduino IDE 2 Setup

1. Download and run the official **Arduino IDE 2 AppImage** from arduino.cc. Do **not** install via `apt install arduino`, which ships legacy IDE 1.x.
2. Grant your user serial port access (log out and back in afterward):
   ```bash
   sudo usermod -aG dialout "$USER"
   ```
3. Open **File → Preferences → Additional Boards Manager URLs** and add:
   ```text
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```
4. Open **Tools → Board → Boards Manager**, search for **esp32**, and install **esp32 by Espressif Systems v3.0+** (v2.x does not support ESP32-C6).

---

## 2. ESP32-C6 Board Settings

Plug the USB-C cable into the left **`CH343`** USB-C port on the dev kit and configure **Tools**:

| Setting | Value | Notes |
| :--- | :--- | :--- |
| **Board** | `ESP32C6 Dev Module` | |
| **Port** | `/dev/ttyACM0` (or `/dev/ttyUSB0`) | CH343 bridge |
| **USB CDC On Boot** | `Disabled` | Routes `Serial` to the `CH343` UART bridge |
| **Flash Mode** | `DIO` | Avoids boot loops on common ESP32-C6 dev kits |
| **Flash Size** | `4MB` | |
| **Zigbee Mode** | `Disabled` | |

> If this is your first flash on a new board, also set **Erase All Flash Before Sketch Upload: `Enabled`** for one clean upload to clear stale factory NVS.

---

## 3. Bench Testing Over USB (Recommended First)

Before connecting to the motherboard `COM_DEBUG` header, verify your 5621AS wiring by flashing [`firmware/post_usb_tester/post_usb_tester.ino`](../firmware/post_usb_tester/post_usb_tester.ino).

Then replay the verified ASUS ROG Strix Z890-A boot sequence from your Linux host:

```bash
python3 tools/replay_post.py /dev/ttyACM0 data/z890a_boot_sequence.txt
```

You should see the 7-segment display step through the AMI Aptio V UEFI boot codes (`00` → `7F` → ... → `AD` → `AF` → `B0` → `B1` → `A0` → `00`).

To verify CPU Temp Mode, you can also send `T48` over the serial port (the display will show `48.` with the right-hand decimal point lit, then revert to the last POST code after 5 seconds of silence).

---

## 4. Flashing Production Firmware

1. Open [`firmware/post_motherboard_live/post_motherboard_live.ino`](../firmware/post_motherboard_live/post_motherboard_live.ino) in Arduino IDE 2.
2. Verify the **Tools** settings from Section 2 and click **Upload**.
3. Unplug USB, power off the PC and PSU, connect `COM_DEBUG` (`SOUTC_P80` via 1 kΩ to `GPIO 18`, plus `GND` to `GND`), then power the ESP32-C6 via USB-C.

---

## 5. Capturing Raw POST Streams with a CP210x Adapter (Optional)

If you want to inspect or log raw bytes from `COM_DEBUG` using a 3.3V CP210x USB-UART adapter before connecting the ESP32-C6:

```bash
./tools/capture_cp210x.sh /dev/ttyUSB0 | tee boot_capture.txt
```

---

## 6. Phase 2: Running the CPU Temp Daemon (Linux)

Once the ESP32-C6 is connected to a USB port on the host PC (e.g., via an internal 9-pin USB 2.0 header-to-USB-C adapter):

```bash
python3 tools/cpu_temp_daemon.py /dev/ttyACM0
```

To auto-start on login with `systemd`:

```bash
mkdir -p ~/.config/systemd/user
cp tools/cpu-temp-display.service ~/.config/systemd/user/
# Edit ExecStart path in ~/.config/systemd/user/cpu-temp-display.service if needed
systemctl --user daemon-reload
systemctl --user enable --now cpu-temp-display.service
```
