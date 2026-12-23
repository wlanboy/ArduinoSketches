#include <Wire.h>
#include "rgb_lcd.h"

const uint8_t BUTTON_PIN = 2;
const uint8_t VOLUME_PIN = A0;

const uint8_t COLS = 16;
const uint8_t ROWS = 2;

// Alle Frequenzen in 100-kHz-Schritten, 1043 = 104,3 MHz
const uint16_t FREQ_START = 1043;
const uint16_t FREQ_MIN = 875;
const uint16_t FREQ_MAX = 1080;
const uint16_t FREQ_BAND = 870; // Kanal 0 im Band 87 bis 108 MHz
const uint16_t FREQ_SPUR = 960; // Hier meldet der Chip auch ohne Sender einen Treffer

const uint8_t VOLUME_JITTER = 5; // Kleinere Änderungen am Drehregler sind Rauschen

// RDA5807: Schreiben beginnt immer bei Register 0x02, Lesen immer bei 0x0A
const uint8_t RADIO_ADDRESS = 0x10;
const uint16_t CTRL_SOFT_RESET = 0x0002;
const uint16_t CTRL_UNMUTE = 0x4000;
const uint16_t CHAN_TUNE = 0x0010;
const uint16_t VOLUME_MASK = 0x000F;
const uint16_t STATUS_TUNED = 0x4000;   // Register 0x0A
const uint16_t STATUS_STATION = 0x0100; // Register 0x0B
const uint16_t CHIP_RDA5808 = 0x5808;   // Meldet das Ende der Abstimmung nicht

enum { REG_CTRL, REG_CHAN, REG_AUDIO, REG_VOLUME, REG_OPEN, REG_BLEND, REG_COUNT };

// Aktueller Inhalt der Register 0x02 bis 0x07
uint16_t regs[REG_COUNT] = {
  0xC401, // 0x02 Ausgang an, Ton an, 32,768-kHz-Takt, Chip an
  0x0000, // 0x03 Kanal, Band 87 bis 108 MHz, Raster 100 kHz
  0x0C00, // 0x04 Deemphasis 50 µs (Europa)
  0xC3A0, // 0x05 Suchschwelle 3, Lautstärke 0
  0x6000, // 0x06 Vorgabe des Herstellers
  0x4212  // 0x07 Vorgabe des Herstellers
};

rgb_lcd lcd;
uint16_t chipId = 0;
uint16_t freq = FREQ_START;
int volumeRaw = 0;
bool buttonWasPressed = false;
bool lightOn = true; // lcd.begin() schaltet das Licht ein

// Eingabezeile der Konsole, das längste Kommando ist "f 104.3"
char line[16];
uint8_t lineLength = 0;

void setup() {
  Serial.begin(9600);
  Wire.begin();
  pinMode(BUTTON_PIN, INPUT);
  lcd.begin(COLS, ROWS);
  lcd.print(F("FM-Radio"));

  // Lautstärke vor dem Einschalten setzen, damit das Radio nicht zu laut startet
  volumeRaw = analogRead(VOLUME_PIN);
  setVolumeLevel(volumeRaw / 64);

  if (!radioBegin()) {
    showLine(1, F("Kein Radio"));
    Serial.println(F("RDA5807 antwortet nicht, Verkabelung pruefen"));
    while (true) {}
  }
  Serial.print(F("Chip ID: 0x"));
  Serial.println(chipId, HEX);

  tune(freq);
  showFrequency();
  showVolume();
  printHelp();
  printStatus();
}

void loop() {
  readConsole();

  bool pressed = digitalRead(BUTTON_PIN) == HIGH;
  if (pressed && !buttonWasPressed) {
    seekNext(true);
  }
  buttonWasPressed = pressed;

  updateVolume();
  delay(20); // Entprellt den Taster
}

// Der Drehregler wirkt erst, wenn er eine neue Stufe erreicht. So bleibt eine per Konsole gesetzte Lautstärke stehen.
void updateVolume() {
  int raw = analogRead(VOLUME_PIN);
  int diff = raw - volumeRaw;
  if (abs(diff) <= VOLUME_JITTER) return;

  bool changed = raw / 64 != volumeRaw / 64;
  volumeRaw = raw;
  if (changed) changeVolume(raw / 64);
}

void changeVolume(uint8_t level) {
  setVolumeLevel(level);
  writeRegisters(REG_COUNT);
  showVolume();
  printStatus();
}

void changeFrequency(uint16_t newFreq) {
  freq = newFreq;
  tune(freq);
  showFrequency();
  printStatus();
}

void toggleMute() {
  regs[REG_CTRL] ^= CTRL_UNMUTE;
  writeRegisters(REG_COUNT);
  showVolume();
  printStatus();
}

void toggleLight() {
  lightOn = !lightOn;
  if (lightOn) {
    lcd.setColorWhite();
  } else {
    lcd.setRGB(0, 0, 0);
  }
  Serial.println(lightOn ? F("Licht an") : F("Licht aus"));
}

// Nächste Frequenz im Raster, an den Bandgrenzen geht es am anderen Ende weiter
uint16_t nextFrequency(bool up) {
  if (up) return freq >= FREQ_MAX ? FREQ_MIN : freq + 1;
  return freq <= FREQ_MIN ? FREQ_MAX : freq - 1;
}

// Nächsten Sender suchen, höchstens eine Runde durch das Band
void seekNext(bool up) {
  Serial.println(F("Suche..."));
  uint16_t start = freq;
  uint16_t unmute = regs[REG_CTRL] & CTRL_UNMUTE;
  bool found = false;

  regs[REG_CTRL] &= ~CTRL_UNMUTE; // Kein Rauschen während der Suche
  do {
    freq = nextFrequency(up);
    found = tune(freq) && freq != FREQ_SPUR;
    showFrequency();
  } while (!found && freq != start);
  regs[REG_CTRL] |= unmute; // Vorher stumm bleibt stumm
  writeRegisters(REG_COUNT);

  if (!found) {
    Serial.println(F("Kein Sender gefunden"));
    showLine(1, F("Kein Sender"));
    delay(2000);
    showVolume();
  }
  printStatus();
}

// ---------- Konsole ----------

void readConsole() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      // Leere Zeilen übergehen, damit "\r\n" nur einmal zählt
      if (lineLength > 0) {
        line[lineLength < sizeof(line) ? lineLength : sizeof(line) - 1] = '\0';
        bool complete = lineLength < sizeof(line);
        lineLength = 0;
        if (complete) {
          handleCommand(line);
        } else {
          Serial.println(F("Eingabe zu lang"));
        }
      }
    } else if (lineLength < sizeof(line) - 1) {
      line[lineLength++] = c;
    } else {
      lineLength = sizeof(line); // Merken, dass die Zeile nicht passt
    }
  }
}

void handleCommand(const char *text) {
  char command = tolower(text[0]);
  const char *value = text + 1;
  while (*value == ' ') value++;

  if (command == 'f') {
    uint16_t newFreq = parseFrequency(value);
    if (newFreq == 0) {
      Serial.println(F("Frequenz von 87.5 bis 108.0 angeben, z. B. f 104.3"));
    } else {
      changeFrequency(newFreq);
    }
    return;
  }
  if (command == 'v') {
    char *end;
    unsigned long level = strtoul(value, &end, 10);
    if (!isDigit(value[0]) || *end != '\0' || level > VOLUME_MASK) {
      Serial.println(F("Lautstaerke von 0 bis 15 angeben, z. B. v 8"));
    } else {
      changeVolume(level);
    }
    return;
  }

  // Die übrigen Kommandos haben keinen Wert
  if (*value != '\0') command = '\0';
  switch (command) {
    case '+': changeFrequency(nextFrequency(true)); break;
    case '-': changeFrequency(nextFrequency(false)); break;
    case '>': seekNext(true); break;
    case '<': seekNext(false); break;
    case 'm': toggleMute(); break;
    case '#': toggleLight(); break;
    case 'i': printStatus(); break;
    case 'h':
    case '?': printHelp(); break;
    default: Serial.println(F("Unbekannte Eingabe, h zeigt die Hilfe"));
  }
}

// "104.3", "104,3" oder "104" in 100-kHz-Schritte umrechnen, 0 bei ungültiger Eingabe
uint16_t parseFrequency(const char *text) {
  if (!isDigit(text[0])) return 0;
  char *end;
  unsigned long mhz = strtoul(text, &end, 10);
  if (mhz > FREQ_MAX / 10) return 0;

  uint16_t result = mhz * 10;
  if ((*end == '.' || *end == ',') && isDigit(end[1])) {
    result += end[1] - '0';
    end += 2;
  }
  if (*end != '\0' || result < FREQ_MIN || result > FREQ_MAX) return 0;
  return result;
}

void printHelp() {
  Serial.println(F("f 104.3  Frequenz einstellen (87.5 bis 108.0)"));
  Serial.println(F("+ / -    100 kHz hoch / runter"));
  Serial.println(F("> / <    naechsten Sender aufwaerts / abwaerts suchen"));
  Serial.println(F("v 8      Lautstaerke einstellen (0 bis 15)"));
  Serial.println(F("m        Ton aus / an"));
  Serial.println(F("#        Licht aus / an"));
  Serial.println(F("i        Status anzeigen"));
  Serial.println(F("h        Hilfe anzeigen"));
}

void printStatus() {
  Serial.print(freq / 10);
  Serial.print('.');
  Serial.print(freq % 10);
  Serial.print(F(" MHz, Lautstaerke "));
  Serial.print(volumeLevel());
  if (isMuted()) Serial.print(F(" (stumm)"));

  uint16_t status[2];
  if (readRegisters(status, 2)) {
    Serial.print(F(", Signal "));
    Serial.print(status[1] >> 9); // 0 bis 127
    Serial.println((status[1] & STATUS_STATION) ? F(", Sender") : F(", kein Sender"));
  } else {
    Serial.println(F(", Radio antwortet nicht"));
  }
}

// ---------- Anzeige ----------

void showFrequency() {
  lcd.setCursor(0, 0);
  if (freq < 1000) lcd.print(' ');
  lcd.print(freq / 10);
  lcd.print('.');
  lcd.print(freq % 10);
  lcd.print(F(" MHz   "));
}

void showVolume() {
  if (isMuted()) {
    showLine(1, F("Stumm"));
    return;
  }
  showLine(1, F("Lautstaerke "));
  lcd.print(volumeLevel());
}

// Zeile löschen und Text ausgeben
void showLine(uint8_t row, const __FlashStringHelper *text) {
  lcd.setCursor(0, row);
  for (uint8_t i = 0; i < COLS; i++) lcd.print(' ');
  lcd.setCursor(0, row);
  lcd.print(text);
}

// ---------- RDA5807 ----------

// Chip zurücksetzen und einschalten, false wenn er nicht antwortet
bool radioBegin() {
  uint16_t ctrl = regs[REG_CTRL];
  regs[REG_CTRL] = CTRL_SOFT_RESET;
  bool ok = writeRegisters(1);
  regs[REG_CTRL] = ctrl;
  if (!ok) return false;
  delay(50);

  uint16_t status[5]; // Register 0x0A bis 0x0E, das letzte enthält die Chip-ID
  if (!readRegisters(status, 5)) return false;
  chipId = status[4];

  if (!writeRegisters(1)) return false;
  delay(600); // Der Quarz muss erst anschwingen
  return writeRegisters(REG_COUNT);
}

// Frequenz einstellen, true wenn dort ein Sender liegt
bool tune(uint16_t newFreq) {
  regs[REG_CHAN] = ((newFreq - FREQ_BAND) << 6) | CHAN_TUNE;
  bool ok = writeRegisters(REG_COUNT);
  regs[REG_CHAN] &= ~CHAN_TUNE; // Spätere Schreibzugriffe sollen nicht neu abstimmen
  if (!ok) return false;
  delay(50);

  uint16_t status[2];
  for (uint8_t i = 0; i < 5; i++) {
    delay(30);
    if (!readRegisters(status, 2)) return false;
    if ((status[0] & STATUS_TUNED) || chipId == CHIP_RDA5808) {
      return status[1] & STATUS_STATION;
    }
  }
  return false;
}

bool isMuted() {
  return !(regs[REG_CTRL] & CTRL_UNMUTE);
}

uint8_t volumeLevel() {
  return regs[REG_VOLUME] & VOLUME_MASK;
}

void setVolumeLevel(uint8_t level) {
  regs[REG_VOLUME] = (regs[REG_VOLUME] & ~VOLUME_MASK) | (level & VOLUME_MASK);
}

// Die ersten count Register ab 0x02 schreiben
bool writeRegisters(uint8_t count) {
  Wire.beginTransmission(RADIO_ADDRESS);
  for (uint8_t i = 0; i < count; i++) {
    Wire.write(highByte(regs[i]));
    Wire.write(lowByte(regs[i]));
  }
  return Wire.endTransmission() == 0;
}

// count Register ab 0x0A lesen
bool readRegisters(uint16_t *data, uint8_t count) {
  uint8_t bytes = count * 2;
  if (Wire.requestFrom(RADIO_ADDRESS, bytes) != bytes) return false;
  for (uint8_t i = 0; i < count; i++) {
    uint8_t high = Wire.read();
    uint8_t low = Wire.read();
    data[i] = word(high, low);
  }
  return true;
}
