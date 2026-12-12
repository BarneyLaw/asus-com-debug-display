// Version 1: USB POST Sequence Replay Tester (ESP32-C6 + 5621AS Common Cathode)
// Reads 2-digit hex POST codes ("00".."FF") or "Txx" over USB Serial (CH343, 115200 baud)

const uint8_t SEG_PINS[8] = {0, 1, 2, 3, 4, 5, 6, 7}; // A, B, C, D, E, F, G, DP
const uint8_t DIG_PINS[2] = {10, 11};                 // DIG1 (left), DIG2 (right)

const uint8_t SEG_ON  = HIGH;
const uint8_t SEG_OFF = LOW;
const uint8_t DIG_ON  = LOW;
const uint8_t DIG_OFF = HIGH;

// Bit order: bit 0 = A ... bit 6 = G (lowercase b and d for unambiguous hex)
const uint8_t HEX_FONT[16] = {
  0b00111111, 0b00000110, 0b01011011, 0b01001111,
  0b01100110, 0b01101101, 0b01111101, 0b00000111,
  0b01111111, 0b01101111, 0b01110111, 0b01111100,
  0b00111001, 0b01011110, 0b01111001, 0b01110001
};

const unsigned long REFRESH_US      = 3000; // 3 ms per digit (~166 Hz, flicker-free)
const unsigned long TEMP_TIMEOUT_MS = 5000;

uint8_t postCode = 0x00;
uint8_t cpuTemp  = 0;
bool inTempMode  = false;

unsigned long lastRefreshUs = 0;
unsigned long lastTempMs    = 0;
uint8_t activeDigit         = 0;

char tokenBuf[16];
uint8_t tokenIdx = 0;

int hexVal(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return -1;
}

void handleToken(const char* tok) {
  // Optional Temp Mode test: e.g. "T48"
  if ((tok[0] == 'T' || tok[0] == 't') && isDigit(tok[1])) {
    int val = atoi(tok + 1);
    if (val < 0)  val = 0;
    if (val > 99) val = 99;
    cpuTemp    = (uint8_t)val;
    inTempMode = true;
    lastTempMs = millis();
    return;
  }

  // Standard 2-digit hex POST token: e.g. "7F", "A0", "B4"
  int hi = hexVal(tok[0]);
  int lo = hexVal(tok[1]);
  if (hi >= 0 && lo >= 0 && tok[2] == '\0') {
    postCode   = (uint8_t)((hi << 4) | lo);
    inTempMode = false;
  }
}

void readUsbTestStream() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    // Split on newlines, spaces, tabs, or commas (works with any .txt layout)
    if (c == '\n' || c == '\r' || c == ' ' || c == '\t' || c == ',') {
      if (tokenIdx > 0) {
        tokenBuf[tokenIdx] = '\0';
        handleToken(tokenBuf);
        tokenIdx = 0;
      }
    } else if (tokenIdx < sizeof(tokenBuf) - 1) {
      tokenBuf[tokenIdx++] = c;
    }
  }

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
    dpOn     = (activeDigit == 1);
  } else {
    digitVal = (activeDigit == 0) ? ((postCode >> 4) & 0x0F) : (postCode & 0x0F);
    dpOn     = false;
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

  Serial.begin(115200);
}

void loop() {
  readUsbTestStream();
  refreshDisplay();
}
