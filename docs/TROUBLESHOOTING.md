# Troubleshooting

## `MCAUSE : 0x00000002` Boot Loop After First Flash

**Symptom:** The ESP32-C6 continuously reboots after uploading a sketch, printing `MCAUSE : 0x00000002` on the serial monitor.

**Cause:** Mismatched Flash/Zigbee settings or stale factory NVS partition data.

**Fix:** In Arduino IDE 2 under **Tools**, set:
* **Flash Mode:** `DIO`
* **Zigbee Mode:** `Disabled`
* **Erase All Flash Before Sketch Upload:** `Enabled`

Upload once to wipe and reflash cleanly, then you can set **Erase All Flash** back to `Disabled` for faster subsequent uploads.

---

## Replay Script Fails After Replugging ESP32-C6 on Linux

**Symptom:** `tools/replay_post.py` or manual `echo`/`stty` commands stop updating the display after unplugging and replugging the ESP32-C6.

**Cause:** Linux resets `/dev/ttyACM0` back to 9600 baud on replug, and running `stty` in a separate process before opening the port can toggle CH343 `DTR`/`RTS` lines and hold the ESP32-C6 in reset or download mode.

**Fix:** Always use `tools/replay_post.py` (or `tools/cpu_temp_daemon.py`), which configures 115200 8N1 raw mode via `termios` and explicitly clears `DTR`/`RTS` via `ioctl` on the **same open file descriptor**.

> **Note:** If you plug into the right-hand native `ESP32C6` USB-C port instead of the left-hand `CH343` port, pass `--no-dtr-release` to `cpu_temp_daemon.py` or comment out the `fcntl.ioctl` line in `replay_post.py`.

---

## CP210x `/dev/ttyUSB0` Disappears Immediately on Kubuntu / Ubuntu

**Symptom:** Plugging in a Silicon Labs CP210x USB-UART adapter (`10c4:ea60`) creates `/dev/ttyUSB0` briefly and then immediately disconnects it in `dmesg`.

**Cause:** The `brltty` Braille display daemon claims USB ID `10c4:ea60` by default.

**Fix:**
```bash
sudo apt remove brltty
```
Unplug and replug the CP210x adapter.

---

## Display Shows `00` Immediately After `A0` on Boot

**Symptom:** During a healthy ASUS ROG Strix Z890-A boot, the display finishes with `AD` → `AF` → `B0` → `B1` → `A0` and then immediately flips to `00`.

**Cause:** Normal motherboard behavior—the Z890-A emits a trailing `0x00` byte right after OS handoff (`0xA0`).

**Workaround:** Once Phase 2 (`tools/cpu_temp_daemon.py`) is running, the display switches to live CPU temperature (`xx.`) as soon as the OS starts the daemon. A planned firmware option will allow ignoring the trailing `0x00` after `0xA0` to hold `A0` on screen.

---

## Shutdown POST Codes

**Note:** System shutdowns also emit POST codes over `COM_DEBUG`. If the ESP32-C6 stays powered from standby USB (`+5VSB`) while the PC is off, it will display the last shutdown code once the 5-second CPU temp watchdog expires. Long-term behavior across sleep/shutdown states is still being evaluated.
