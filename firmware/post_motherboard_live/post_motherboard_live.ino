// Version 2: Motherboard Production Firmware (ESP32-C6 + 5621AS Common Cathode)
// - Default / POST Mode: Reads raw 1-byte hex POST codes on GPIO 18 (Serial1, 115200 8N1)
// - Future Temp Mode:    Auto-switches when "Txx\n" arrives on USB Serial (CH343, 115200)
//                        and lights DP; reverts to POST Mode after 5s of silence.

const uint8_t SEG_PINS[8] = {0, 1, 2, 3, 4, 5, 6, 7}; // A, B, C, D, E, F, G, DP
const uint8_t DIG_PINS[2] = {10, 11};                 // DIG1 (left), DIG2 (right)
const int     POST_RX_PIN = 18;                       // Wired to SOUTC_P80 via 1k resistor

// 5621AS Common Cathode polarity
const uint8_t SEG_ON  = HIGH;
const uint8_t SEG_OFF = LOW;
const uint8_t DIG_ON  = LOW;
const uint8_t DIG_OFF = HIGH;

// Bit order: bit 0 = A ... bit 6 = G (lowercase b and d for unambiguous hex)
const uint8_t HEX_FONT[16] = {
  0b00111111, // 0
  0b00000110, // 1
  0b01011011, // 2
  0b01001111, // 3
  0b01100110, // 4
  0b01101101, // 5
  0b01111101, // 6
  0b00000111, // 7
  0b01111111, // 8
  0b01101111, // 9
  0b01110111, // A
  0b01111100, // b
  0b00111001, // C
  0b01011110, // d
  0b01111001, // E
  0b01110001  // F
};

const unsigned long REFRESH_US      = 3000; // 3 ms per digit (~166 Hz, flicker-free)
const unsigned long TEMP_TIMEOUT_MS = 5000; // Drop back to POST Mode if OS stops sending

uint8_t postCode = 0x00;
uint8_t cpuTemp  = 0;
bool inTempMode  = false;

unsigned long lastRefreshUs = 0;
unsigned long lastTempMs    = 0;
uint8_t activeDigit         = 0;

char usbBuf[16];
uint8_t usbIdx = 0;

void handleTempLine(const char* line) {
  // Expects "T48" (clamped to 00..99)
  if ((line[0] == 'T' || line[0] == 't') && isDigit(line[1])) {
    int val = atoi(line + 1);
    if (val < 0)  val = 0;
    if (val > 99) val = 99;
    cpuTemp    = (uint8_t)val;
    inTempMode = true;
    lastTempMs = millis();
  }
}

void readInputs() {
  // 1. Live motherboard POST codes (raw single bytes 0x00..0xFF)
  while (Serial1.available() > 0) {
    postCode = (uint8_t)Serial1.read();
  }

  // 2. Passive USB listener for OS CPU temp daemon (stays idle until connected)
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      usbBuf[usbIdx] = '\0';
      if (usbIdx > 0) handleTempLine(usbBuf);
      usbIdx = 0;
    } else if (usbIdx < sizeof(usbBuf) - 1) {
      usbBuf[usbIdx++] = c;
    }
  }

  // 3. Watchdog: revert to POST Mode if PC reboots or temp daemon exits
  if (inTempMode && (millis() - lastTempMs > TEMP_TIMEOUT_MS)) {
    inTempMode = false;
  }
}

void refreshDisplay() {
  unsigned long now = micros();
  if (now - lastRefreshUs < REFRESH_US) return;
  lastRefreshUs = now;

  // Blank both digits before changing segments to prevent ghosting
  digitalWrite(DIG_PINS[0], DIG_OFF);
  digitalWrite(DIG_PINS[1], DIG_OFF);

  activeDigit = 1 - activeDigit;

  uint8_t digitVal;
  bool dpOn;
  if (inTempMode) {
    digitVal = (activeDigit == 0) ? (cpuTemp / 10) : (cpuTemp % 10);
    dpOn     = (activeDigit == 1); // Decimal point ON = CPU Temp
  } else {
    digitVal = (activeDigit == 0) ? ((postCode >> 4) & 0x0F) : (postCode & 0x0F);
    dpOn     = false;              // Decimal point OFF = POST code
  }

  uint8_t mask = HEX_FONT[digitVal & 0x0F];
  for (uint8_t i = 0; i < 7; i++) {
    digitalWrite(SEG_PINS[i], (mask & (1 << i)) ? SEG_ON : SEG_OFF);
  }
  digitalWrite(SEG_PINS[7], dpOn ? SEG_ON : SEG_OFF);

  digitalWrite(DIG_PINS[activeDigit], DIG_ON);
}

void setup() {
  for (uint8_t i = 0; i < 8; i++) {
    pinMode(SEG_PINS[i], OUTPUT);
    digitalWrite(SEG_PINS[i], SEG_OFF);
  }
  for (uint8_t i = 0; i < 2; i++) {
    pinMode(DIG_PINS[i], OUTPUT);
    digitalWrite(DIG_PINS[i], DIG_OFF);
  }

  // Non-blocking: safe even when powered from a dumb USB charger with no PC host
  Serial.begin(115200);

  // RX-only (TX = -1) so the ESP32-C6 never drives a voltage back into SOUTC_P80
  Serial1.begin(115200, SERIAL_8N1, POST_RX_PIN, -1);
}

void loop() {
  readInputs();
  refreshDisplay();
}
