# Wiring & Hardware Reference

## Critical Safety Rules

1. **Power off the PC and switch the PSU OFF** before connecting or disconnecting `COM_DEBUG` wires.
2. **Never connect `+3V` or `O_COM1_TXD1`** from `COM_DEBUG` to the ESP32-C6. USB powers the ESP32-C6; connecting `+3V` causes 3.3V rail contention.
3. **Never wire a 5V Arduino Uno to `COM_DEBUG`.** The Uno's 5V logic/pull-ups can back-feed and damage the motherboard's 3.3V Super I/O chip.
4. **Always use the 1 kΩ series resistor** on `SOUTC_P80` → `GPIO 18`, and initialize `Serial1` as **RX-only** (`TX = -1`).

---

## 1. ASUS ROG Strix Z890-A `COM_DEBUG` Header

Verified via continuity testing. The header uses a 6-1 pin layout (`+ + +` top row, `+ _ +` bottom row with a missing center key pin):

```text
  (top-left outer)    (top-middle)    (top-right outer)
      [ GND ]            [ GND ]       [ O_COM1_TXD1 ]  <-- leave empty
    [ SOUTC_P80 ]        [  _  ]           [ +3V ]      <-- leave empty
 (bottom-left outer)     (empty)      (bottom-right outer)
```

| Motherboard `COM_DEBUG` Pin | Series Resistor | ESP32-C6 Pin | Notes |
| :--- | :--- | :--- | :--- |
| **Bottom-left outer** (`SOUTC_P80`) | 1 kΩ | **GPIO 18** | Right header, between GPIO 19 and GPIO 9 |
| **Top-left outer** or **Top-middle** (`GND`) | None (direct) | **GND** | Shared ground reference |
| **Top-right** (`O_COM1_TXD1`) & **Bottom-right** (`+3V`) | — | *(Unplugged)* | Do not connect |

---

## 2. 5621AS Display Pinout (Common Cathode)

Holding the 5621AS upright (decimal points on the bottom), pins count counter-clockwise starting from Pin 1 at the bottom-left:

```text
  Pin 10   Pin 9    Pin 8    Pin 7    Pin 6
   [A]      [B]     [DIG1]   [DIG2]    [F]
  +----------------------------------------+
  |      ___              ___              |
  |     |   |            |   |             |
  |     |___|            |___|             |
  |     |   | .          |   | .           |
  |     |___|            |___|             |
  +----------------------------------------+
   [C]      [DP]     [E]      [D]      [G]
  Pin 1    Pin 2    Pin 3    Pin 4    Pin 5
```

---

## 3. 5621AS → ESP32-C6 Pin Mapping

| 5621AS Pin | Function | Series Resistor | ESP32-C6 GPIO |
| :--- | :--- | :--- | :--- |
| **10** | Segment A | 1 kΩ | **GPIO 0** |
| **9** | Segment B | 1 kΩ | **GPIO 1** |
| **1** | Segment C | 1 kΩ | **GPIO 2** |
| **4** | Segment D | 1 kΩ | **GPIO 3** |
| **3** | Segment E | 1 kΩ | **GPIO 4** |
| **6** | Segment F | 1 kΩ | **GPIO 5** |
| **5** | Segment G | 1 kΩ | **GPIO 6** |
| **2** | Decimal Point (DP) | 1 kΩ | **GPIO 7** |
| **8** | Digit 1 (Left / High Nibble) | None (direct) | **GPIO 10** |
| **7** | Digit 2 (Right / Low Nibble) | None (direct) | **GPIO 11** |

### ESP32-C6 Pins Deliberately Avoided

* **GPIO 8** — Onboard RGB LED / strapping pin
* **GPIO 9** — BOOT strapping pin (note: sits directly adjacent to GPIO 18)
* **GPIO 15** — Strapping pin
* **GPIO 12, GPIO 13** — Native USB-C (`ESP32C6` port)
* **TX, RX** — UART0 / `CH343` USB-UART bridge

### Breadboard Tip

Most dual-USB-C ESP32-C6 dev kits are wider than standard breadboard center columns. Span the board across two adjacent breadboards or use female-to-male jumpers directly on the exposed header side.

---

## 4. Segment Resistor Sizing & Current Math

For a red 5621AS display ($V_f \approx 1.8\text{ V}$) driven from 3.3V GPIO:

$$I_{\text{seg}} = \frac{3.3\text{ V} - 1.8\text{ V}}{R} = \frac{1.5\text{ V}}{R}$$

* **1 kΩ (Recommended Default):**
  * $\approx 1.5\text{ mA}$/segment at 3.3V ($\approx 12\text{ mA}$ max sink current on `DIG1`/`DIG2` when displaying `8.`).
  * Safe on both 3.3V ESP32-C6 and 5V boards ($\approx 3.2\text{ mA}$/segment at 5V).
  * Produces a clean, glare-free indoor glow well within ESP32-C6 GPIO sink limits.
* **220 Ω (Optional Brighter 3.3V Mode):**
  * Draws $\approx 6.8\text{ mA}$/segment at 3.3V (up to $\approx 54\text{ mA}$ if all 8 segments sink into one digit pin simultaneously, which exceeds safe GPIO sink limits).
  * **Only** use 220 Ω on the ESP32-C6 if you replace `refreshDisplay()` with the 4-phase half-digit multiplexing snippet in [`firmware/optional_half_digit_mux.ino`](../firmware/optional_half_digit_mux.ino), which caps active segments to 4 per phase ($\le 24\text{–}27\text{ mA}$).
  * **Never** use 220 Ω on a 5V Arduino Uno.
* **Never run with 0 Ω (no resistors):** Above $V_f \approx 1.8\text{ V}$, LEDs behave like a dead short and will destroy GPIO sink transistors (`DIG1`/`DIG2`) or burn out display segments.
