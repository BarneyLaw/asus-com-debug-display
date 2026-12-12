// Optional 4-Phase Half-Digit Multiplexing (For 220 Ohm Resistors @ 3.3V)
// Drop-in replacement for REFRESH_US, activeDigit, and refreshDisplay() in
// post_motherboard_live.ino or post_usb_tester.ino.
//
// Limits simultaneous lit segments per digit to 4 (<= 24 mA total per digit sink pin
// at 3.3V with 220 Ohm resistors, vs. ~48 mA if all 8 segments were active at once).
// Never use 220 Ohm resistors on a 5V board.

const unsigned long REFRESH_US = 1500; // 1.5 ms/phase (~166 Hz full frame)
uint8_t activePhase = 0;               // 0..3 (DIG1 A-D, DIG1 E-DP, DIG2 A-D, DIG2 E-DP)

void refreshDisplay() {
  unsigned long now = micros();
  if (now - lastRefreshUs < REFRESH_US) return;
  lastRefreshUs = now;

  digitalWrite(DIG_PINS[0], DIG_OFF);
  digitalWrite(DIG_PINS[1], DIG_OFF);

  activePhase = (activePhase + 1) & 0x03;
  uint8_t activeDigit = activePhase >> 1;
  bool upperHalf      = activePhase & 1;

  uint8_t digitVal;
  bool dpOn;
  if (inTempMode) {
    digitVal = (activeDigit == 0) ? (cpuTemp / 10) : (cpuTemp % 10);
    dpOn     = (activeDigit == 1);
  } else {
    digitVal = (activeDigit == 0) ? ((postCode >> 4) & 0x0F) : (postCode & 0x0F);
    dpOn     = false;
  }

  uint8_t fullMask  = HEX_FONT[digitVal & 0x0F] | (dpOn ? 0x80 : 0x00);
  uint8_t phaseMask = fullMask & (upperHalf ? 0xF0 : 0x0F);

  for (uint8_t i = 0; i < 8; i++) {
    digitalWrite(SEG_PINS[i], (phaseMask & (1 << i)) ? SEG_ON : SEG_OFF);
  }

  digitalWrite(DIG_PINS[activeDigit], DIG_ON);
}
