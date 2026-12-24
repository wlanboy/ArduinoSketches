#include <Wire.h>
#include <EEPROM.h>
#include <LiquidCrystal_I2C.h>

const uint8_t COLS = 20;
const uint8_t ROWS = 4;
LiquidCrystal_I2C lcd(0x27, COLS, ROWS);

const uint8_t BUTTON_PIN = 4;
const bool BUTTON_TO_GND = false; // true: einfacher Taster zwischen D4 und GND, ohne Widerstand
const uint8_t LED_PIN = 3;
const uint8_t BUZZER_PIN = 6;
const uint8_t VOLUME = 5;         // Lautstärke 1 bis 50, 0 ist stumm. Wirkt über die Impulsbreite in Prozent
const uint8_t DEBOUNCE_MS = 30;
const uint16_t LONG_MS = 700;     // Ab hier zählt ein Druck als lang
const uint16_t RESET_MS = 3000;   // So lange beim Einschalten halten, dann beginnt ein neues Ei

// Zum Ausprobieren erhöhen: Bei 60 vergeht für das Tier pro Sekunde eine Minute. Höchstens 1000.
const uint16_t TIME_FACTOR = 1;

// Alle Werte laufen von 0 (schlecht) bis 100 (gut). Die Zeiten sind Sekunden pro Punkt.
const uint8_t FED_SECONDS = 90;           // Satt: von voll auf leer in 2,5 Stunden, im Schlaf doppelt so lang
const uint8_t MOOD_SECONDS = 60;          // Laune: 1 Stunde 40 Minuten, im Schlaf bleibt sie gleich
const uint8_t ENERGY_SECONDS = 120;       // Wach: 3 Stunden 20 Minuten
const uint8_t SLEEP_SECONDS = 6;          // Schlaf: von leer auf voll in 10 Minuten
const uint8_t LOW_VALUE = 25;             // Darunter schaut das Tier traurig und meldet sich
const uint8_t TOO_LOW = 15;               // Darunter spielt es nicht mehr
const uint16_t RUNAWAY_SECONDS = 7200;    // So lange hungrig oder gelangweilt bei 0, dann läuft es weg. 0 = nie

const uint32_t LIGHT_MS = 120000;         // Licht aus nach 2 Minuten ohne Druck
const uint16_t MESSAGE_MS = 2500;
const uint8_t HATCH_PRESSES = 5;

// Spielstand im internen EEPROM. Ab Adresse 16, vorne liegt die Bestzeit von reaction-duel.
const int EEPROM_ADDR = 16;
const uint16_t EEPROM_MAGIC = 0x7A3A;
const uint32_t SAVE_MS = 900000;          // Alle 15 Minuten, das schont das EEPROM
const uint16_t SAVE_AFTER_ACTION_MS = 10000;

enum { EGG, AWAKE, ASLEEP, GONE };
enum { FEED, PLAY, SLEEP, ACTION_COUNT };
enum { NO_PRESS, SHORT_PRESS, LONG_PRESS };
enum { HAPPY, NEUTRAL, SAD, OPEN };       // Mundformen

struct Pet {
  uint8_t state;
  uint8_t fed;
  uint8_t mood;
  uint8_t energy;
  uint16_t neglect;                       // Sekunden, in denen Satt oder Laune auf 0 steht
  uint32_t age;                           // Sekunden, zählt nur bei eingeschaltetem Arduino
  uint32_t best;                          // Höchstes Alter aller Tiere
};
Pet pet;

// Tonfolgen: Frequenz in Hz (0 = Pause) und Dauer in ms, eine Dauer von 0 beendet die Folge
struct Note {
  uint16_t frequency;
  uint16_t ms;
};
const Note CLICK_SOUND[] PROGMEM = {{1500, 20}, {0, 0}};
const Note HATCH_SOUND[] PROGMEM = {{523, 120}, {659, 120}, {784, 120}, {1047, 250}, {0, 0}};
const Note EAT_SOUND[] PROGMEM = {{400, 60}, {0, 90}, {500, 60}, {0, 90}, {400, 60}, {0, 90}, {600, 100}, {0, 0}};
const Note PLAY_SOUND[] PROGMEM = {{784, 80}, {988, 80}, {1175, 80}, {988, 80}, {1175, 80}, {1568, 160}, {0, 0}};
const Note NO_SOUND[] PROGMEM = {{300, 120}, {0, 50}, {220, 220}, {0, 0}};
const Note SLEEP_SOUND[] PROGMEM = {{784, 200}, {659, 200}, {523, 400}, {0, 0}};
const Note WAKE_SOUND[] PROGMEM = {{523, 120}, {784, 200}, {0, 0}};
const Note CALL_SOUND[] PROGMEM = {{1200, 100}, {0, 80}, {1200, 100}, {0, 80}, {1600, 180}, {0, 0}};
const Note GONE_SOUND[] PROGMEM = {{523, 250}, {494, 250}, {440, 250}, {330, 600}, {0, 0}};

const Note *melody = nullptr;             // Nächster Ton, nullptr = Stille
uint32_t noteAt = 0;
uint16_t noteMs = 0;

// Das Tier ist 15x16 Pixel groß und belegt 3x2 Zeichen (0 bis 5). Bit 14 ist die linke Spalte.
const uint8_t SPRITE_ROWS = 15;
const uint16_t BODY[SPRITE_ROWS] PROGMEM = {
  0b001000000000100,
  0b011100000001110,
  0b010111111111010,
  0b010000000000010,
  0b100000000000001,
  0b100000000000001,
  0b100000000000001,
  0b100000000000001,
  0b100000000000001,
  0b100000000000001,
  0b100000000000001,
  0b010000000000010,
  0b001111111111100,
  0b000000000000000,                      // Die Füße zeichnet drawPet()
  0b000000000000000,
};
const uint16_t EGG_SHAPE[SPRITE_ROWS] PROGMEM = {
  0b000001111100000,
  0b000010000010000,
  0b000100000001000,
  0b000100000001000,
  0b001000110000100,
  0b001000110000100,
  0b001000000000100,
  0b010000000011010,
  0b010000000011010,
  0b010011000000010,
  0b010011000000010,
  0b010000000000010,
  0b001000000000100,
  0b000100000001000,
  0b000011111110000,
};
const uint8_t PET_GLYPHS = 6;
const uint8_t FULL_GLYPH = 6;
const uint8_t HALF_GLYPH = 7;
uint8_t glyphs[PET_GLYPHS][8];
uint8_t shownGlyphs[PET_GLYPHS][8];

// Bildspeicher: Der Sketch zeichnet hier hinein, flushOne() überträgt nur die Unterschiede.
class Canvas : public Print {
 public:
  char cells[ROWS][COLS];
  void clear() { memset(cells, ' ', sizeof(cells)); }
  Canvas &at(uint8_t newCol, uint8_t newRow) {
    col = newCol;
    row = newRow;
    return *this;
  }
  size_t write(uint8_t c) override {
    if (col >= COLS || row >= ROWS) return 0;
    cells[row][col++] = c;
    return 1;
  }
  using Print::write;

 private:
  uint8_t col = 0;
  uint8_t row = 0;
};
Canvas canvas;
char shownCells[ROWS][COLS];

uint8_t selected = FEED;
uint8_t hatchCount = 0;

const __FlashStringHelper *message = nullptr;
uint32_t messageAt = 0;
uint8_t activity = ACTION_COUNT;          // Laufende Animation: FEED, PLAY oder ACTION_COUNT für keine

const uint8_t MAX_X = 5;                  // Laufbereich: Spalten 0 bis 7
uint8_t petX = 2;
int8_t direction = 1;
uint32_t steppedAt = 0;

bool lightOn = true;
uint32_t lightAt = 0;
bool wasLow = false;

uint32_t tickedAt = 0;
uint32_t savedAt = 0;
uint32_t saveDelay = SAVE_MS;

bool buttonHeld = false;
bool pressDone = false;                   // Der aktuelle Druck ist schon ausgewertet
uint32_t pressedAt = 0;
uint32_t lastDownAt = 0;

void setup() {
  Serial.begin(9600);
  pinMode(BUTTON_PIN, BUTTON_TO_GND ? INPUT_PULLUP : INPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  randomSeed(analogRead(A0));

  lcd.init();
  lcd.backlight();
  uint8_t full[8] = {0, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0};
  uint8_t half[8] = {0, 0x1C, 0x1C, 0x1C, 0x1C, 0x1C, 0x1C, 0};
  lcd.createChar(FULL_GLYPH, full);
  lcd.createChar(HALF_GLYPH, half);
  memset(shownGlyphs, 0xFF, sizeof(shownGlyphs)); // Kein Zeichen passt, also werden alle übertragen
  memset(shownCells, ' ', sizeof(shownCells));    // So sieht das LCD nach lcd.init() aus

  loadPet();
  if (heldAtStart()) newEgg();

  tickedAt = savedAt = lightAt = millis();
}

void loop() {
  uint8_t press = readPress();
  if (press != NO_PRESS) handlePress(press);

  const uint16_t tickMs = 1000 / TIME_FACTOR;
  while (millis() - tickedAt >= tickMs) {
    tickedAt += tickMs;
    tickSecond();
  }

  updateLight();
  updateSound();
  updateLed();
  if (millis() - savedAt >= saveDelay) savePet();

  if (message != nullptr && millis() - messageAt >= MESSAGE_MS) {
    message = nullptr;
    activity = ACTION_COUNT;
  }
  movePet();
  draw();
  flushOne();
}

// ---------- Leben des Tiers ----------

void tickSecond() {
  if (pet.state != AWAKE && pet.state != ASLEEP) return;
  pet.age++;

  if (pet.state == AWAKE) {
    if (pet.age % FED_SECONDS == 0) change(pet.fed, -1);
    if (pet.age % MOOD_SECONDS == 0) change(pet.mood, -1);
    if (pet.age % ENERGY_SECONDS == 0) change(pet.energy, -1);
    if (pet.energy == 0) {
      say(F("Gaehn..."));
      play(SLEEP_SOUND);
      setState(ASLEEP);
    }
  } else {
    if (pet.age % (FED_SECONDS * 2) == 0) change(pet.fed, -1);
    if (pet.age % SLEEP_SECONDS == 0) change(pet.energy, 1);
    if (pet.energy == 100) {
      say(F("Morgen!"));
      play(WAKE_SOUND);
      setState(AWAKE);
    }
  }

  if (pet.fed > 0 && pet.mood > 0) {
    pet.neglect = 0;
  } else if (RUNAWAY_SECONDS > 0 && ++pet.neglect >= RUNAWAY_SECONDS) {
    if (pet.age > pet.best) pet.best = pet.age;
    play(GONE_SOUND);
    setState(GONE);
  }
}

void handlePress(uint8_t press) {
  if (pet.state == EGG) {
    play(CLICK_SOUND);
    if (++hatchCount >= HATCH_PRESSES) hatch();
  } else if (pet.state == GONE) {
    if (press == LONG_PRESS) newEgg();
  } else if (press == SHORT_PRESS) {
    selected = (selected + 1) % ACTION_COUNT;
    play(CLICK_SOUND);
  } else {
    runAction();
    saveSoon();
  }
}

void runAction() {
  activity = ACTION_COUNT;
  if (selected == SLEEP) {
    if (pet.state == ASLEEP) {
      // Zu früh geweckt, das gefällt ihm nicht
      change(pet.mood, -10);
      say(F("Menno!"));
      play(NO_SOUND);
      setState(AWAKE);
    } else if (pet.energy > 80) {
      say(F("Hellwach"));
      play(NO_SOUND);
    } else {
      say(F("Nacht!"));
      play(SLEEP_SOUND);
      setState(ASLEEP);
    }
  } else if (pet.state == ASLEEP) {
    say(F("Pssst!"));
    play(NO_SOUND);
  } else if (selected == FEED) {
    if (pet.fed > 90) {
      say(F("Bin satt"));
      play(NO_SOUND);
    } else {
      change(pet.fed, 20);
      say(F("Mampf!"));
      play(EAT_SOUND);
      activity = FEED;
    }
  } else {
    if (pet.energy < TOO_LOW) {
      say(F("Zu muede"));
      play(NO_SOUND);
    } else if (pet.fed < TOO_LOW) {
      say(F("Hunger!"));
      play(NO_SOUND);
    } else {
      change(pet.mood, 20);
      change(pet.energy, -8);
      change(pet.fed, -5);
      say(F("Juhu!"));
      play(PLAY_SOUND);
      activity = PLAY;
    }
  }
}

void newEgg() {
  pet.state = EGG;
  hatchCount = 0;
  petX = 2;
  message = nullptr;
  activity = ACTION_COUNT;
  savePet();
}

void hatch() {
  pet.fed = 60;
  pet.mood = 80;
  pet.energy = 100;
  pet.neglect = 0;
  pet.age = 0;
  selected = FEED;
  say(F("Hallo!"));
  play(HATCH_SOUND);
  setState(AWAKE);
}

void setState(uint8_t state) {
  pet.state = state;
  saveSoon();
  Serial.print(F("Zustand "));
  Serial.print(state);
  Serial.print(F(", Alter "));
  printAge(Serial, pet.age);
  Serial.println();
}

// Ändert einen Wert und hält ihn zwischen 0 und 100
void change(uint8_t &value, int8_t delta) {
  value = constrain((int)value + delta, 0, 100);
}

uint8_t lowestValue() {
  return min(pet.fed, min(pet.mood, pet.energy));
}

// ---------- Taster ----------

bool buttonDown() {
  return digitalRead(BUTTON_PIN) == (BUTTON_TO_GND ? LOW : HIGH);
}

// Kurz zählt beim Loslassen, lang schon während des Haltens.
// Ist das Licht aus, schaltet der Druck nur das Licht ein.
uint8_t readPress() {
  uint32_t now = millis();
  if (buttonDown()) {
    lastDownAt = now;
    if (!buttonHeld) {
      buttonHeld = true;
      pressedAt = now;
      pressDone = !lightOn;
      wakeLight();
    } else if (!pressDone && now - pressedAt >= LONG_MS) {
      pressDone = true;
      return LONG_PRESS;
    }
  } else if (buttonHeld && now - lastDownAt >= DEBOUNCE_MS) {
    buttonHeld = false;
    lightAt = now;
    if (!pressDone) return SHORT_PRESS;
  }
  return NO_PRESS;
}

// Prüft, ob der Taster beim Einschalten RESET_MS lang gehalten wird
bool heldAtStart() {
  uint32_t start = millis();
  while (buttonDown()) {
    if (millis() - start >= RESET_MS) {
      buttonHeld = pressDone = true;      // Dieser Druck soll nicht auch noch das Ei anstupsen
      return true;
    }
  }
  return false;
}

// ---------- Licht ----------

void wakeLight() {
  lightAt = millis();
  if (lightOn) return;
  lightOn = true;
  lcd.backlight();
}

// Sinkt ein Wert unter LOW_VALUE, geht das Licht einmal an und das Tier ruft
void updateLight() {
  bool isLow = pet.state == AWAKE && lowestValue() < LOW_VALUE;
  if (isLow && !wasLow) {
    wakeLight();
    play(CALL_SOUND);
  }
  wasLow = isLow;

  if (lightOn && millis() - lightAt >= LIGHT_MS) {
    lightOn = false;
    lcd.noBacklight();
  }
}

// Die LED atmet im Schlaf, blitzt doppelt bei einem Wunsch und flackert beim Spielen.
void updateLed() {
  uint32_t now = millis();
  uint8_t level = 0;
  if (pet.state == ASLEEP) {
    uint16_t phase = now / 8 % 512;       // Ein Atemzug dauert rund 4 Sekunden
    if (phase > 255) phase = 511 - phase;
    level = phase * phase / 255;          // Quadratisch, das wirkt für das Auge gleichmäßiger
  } else if (pet.state == AWAKE) {
    if (activity == PLAY) level = now / 100 % 2 ? 255 : 0;
    else if (wasLow) level = now % 2000 < 80 || (now % 2000 >= 200 && now % 2000 < 280) ? 255 : 0;
  }

  analogWrite(LED_PIN, level);
}

// ---------- Ton ----------

void play(const Note *notes) {
  if (VOLUME == 0) return;
  melody = notes;
  startNote();
}

void startNote() {
  Note note;
  memcpy_P(&note, melody, sizeof(note));
  if (note.frequency > 0) startTone(note.frequency);
  else stopTone();
  noteAt = millis();
  noteMs = note.ms;
  if (note.ms == 0) melody = nullptr;
}

// Schaltet zum nächsten Ton weiter, ohne den Rest des Sketches anzuhalten
void updateSound() {
  if (melody == nullptr || millis() - noteAt < noteMs) return;
  melody++;
  startNote();
}

// Ersatz für tone(), das keine Lautstärke kennt und mit Timer 2 das Dimmen an D3 stört.
// Timer 1 zählt in Schritten von 0,5 µs: Vergleich A beginnt einen Impuls, Vergleich B beendet ihn.
void startTone(uint16_t frequency) {
  stopTone();
  uint16_t period = F_CPU / 8 / frequency;
  TCCR1A = 0;
  TCNT1 = 0;
  OCR1A = period - 1;
  OCR1B = (uint32_t)period * VOLUME / 100;
  TIFR1 = _BV(OCF1A) | _BV(OCF1B);        // Alte Ereignisse verwerfen
  TIMSK1 = _BV(OCIE1A) | _BV(OCIE1B);
  TCCR1B = _BV(WGM12) | _BV(CS11);        // CTC bis OCR1A, Takt durch 8
}

void stopTone() {
  TIMSK1 = 0;
  TCCR1B = 0;
  digitalWrite(BUZZER_PIN, LOW);
}

ISR(TIMER1_COMPA_vect) {
  digitalWrite(BUZZER_PIN, HIGH);
}

ISR(TIMER1_COMPB_vect) {
  digitalWrite(BUZZER_PIN, LOW);
}

// ---------- Anzeige ----------

void say(const __FlashStringHelper *text) {
  message = text;
  messageAt = millis();
}

// Läuft gemütlich hin und her, beim Spielen schneller. Ein müdes oder trauriges Tier bleibt stehen.
void movePet() {
  if (pet.state != AWAKE || activity == FEED) return;
  if (activity != PLAY && lowestValue() < LOW_VALUE) return;
  if (millis() - steppedAt < (activity == PLAY ? 300 : 900)) return;
  steppedAt = millis();
  if (activity != PLAY && random(3) == 0) return;
  if (random(6) == 0) direction = -direction;
  if (petX == 0) direction = 1;
  if (petX >= MAX_X) direction = -1;
  petX += direction;
}

void draw() {
  canvas.clear();
  if (pet.state == GONE) {
    canvas.at(0, 0).print(F("Dein Tier ist"));
    canvas.at(0, 1).print(F("weggelaufen."));
    printAge(canvas.at(0, 2), pet.age);
    canvas.print(F(" Best "));
    printAge(canvas, pet.best);
    canvas.at(0, 3).print(F("Lang: neues Ei"));
    return;
  }

  drawPet();
  for (uint8_t i = 0; i < PET_GLYPHS; i++) canvas.at(petX + i % 3, i / 3).write(i);

  if (pet.state == EGG) {
    canvas.at(9, 0).print(F("Ein Ei!"));
    canvas.at(9, 1).print(F("Stups es an"));
    canvas.at(9, 2).print(hatchCount);
    canvas.print('/');
    canvas.print(HATCH_PRESSES);
    return;
  }

  if (pet.state == ASLEEP) canvas.at(petX + 3, 0).write(millis() / 800 % 2 ? 'Z' : 'z');
  drawStatus();
  drawBar(0, F("Satt"), pet.fed);
  drawBar(1, F("Laune"), pet.mood);
  drawBar(2, F("Wach"), pet.energy);

  canvas.at(1, 3).print(F("Essen Spiel "));
  canvas.print(pet.state == ASLEEP ? F("Wecken") : F("Schlaf"));
  canvas.at(selected * 6, 3).write('>');
}

// Links in Zeile 3: Meldung, sonst im Wechsel das Alter und der dringendste Wunsch
void drawStatus() {
  canvas.at(0, 2);
  if (message != nullptr) {
    canvas.print(message);
  } else if (pet.state == ASLEEP || lowestValue() >= LOW_VALUE || millis() / 2000 % 2 == 0) {
    printAge(canvas, pet.age);
  } else if (pet.fed == lowestValue()) {
    canvas.print(F("Hunger!"));
  } else if (pet.energy == lowestValue()) {
    canvas.print(F("Muede..."));
  } else {
    canvas.print(F("Spielen?"));
  }
}

// Fünf Zeichen breit, jedes halbe Zeichen steht für 10 Punkte
void drawBar(uint8_t row, const __FlashStringHelper *label, uint8_t value) {
  canvas.at(9, row).print(label);
  canvas.at(15, row);
  uint8_t halves = (value + 9) / 10;
  for (uint8_t i = 0; i < 5; i++) {
    if (halves >= 2 * i + 2) canvas.write(FULL_GLYPH);
    else if (halves == 2 * i + 1) canvas.write(HALF_GLYPH);
    else canvas.write('.');
  }
}

void printAge(Print &out, uint32_t seconds) {
  uint8_t minutes = seconds / 60 % 60;
  out.print(seconds / 3600);
  out.print('h');
  if (minutes < 10) out.print('0');
  out.print(minutes);
  out.print('m');
}

// Setzt das Tier aus Körper, Füßen und Gesicht zusammen und zerlegt es in sechs LCD-Zeichen
void drawPet() {
  uint16_t rows[SPRITE_ROWS];
  bool frame = millis() / 300 % 2;
  uint8_t top = 1;                        // Leere Pixelzeilen über dem Tier

  if (pet.state == EGG) {
    memcpy_P(rows, EGG_SHAPE, sizeof(rows));
    if (hatchCount > 0 && frame) {
      for (uint8_t i = 0; i < SPRITE_ROWS / 2; i++) rows[i] >>= 1; // Die obere Hälfte wackelt
    }
  } else {
    memcpy_P(rows, BODY, sizeof(rows));
    rows[13] |= 0b000100000001000;
    rows[14] |= frame && pet.state == AWAKE ? 0b000110000011000 : 0b001100000001100;

    bool blink = millis() / 200 % 20 == 0;
    if (pet.state == ASLEEP || blink) {
      rows[6] |= 0b001110000011100;
    } else {
      rows[5] |= 0b000110000011000;
      rows[6] |= 0b000110000011000;
    }

    uint8_t mouth = NEUTRAL;
    if (pet.state == AWAKE) {
      if (activity == FEED) mouth = frame ? OPEN : NEUTRAL;
      else if (activity == PLAY || lowestValue() > 60) mouth = HAPPY;
      else if (lowestValue() < LOW_VALUE) mouth = SAD;
    }
    if (mouth == HAPPY) {
      rows[8] |= 0b000001000100000;
      rows[9] |= 0b000000111000000;
    } else if (mouth == SAD) {
      rows[8] |= 0b000000111000000;
      rows[9] |= 0b000001000100000;
    } else if (mouth == OPEN) {
      rows[8] |= 0b000000111000000;
      rows[9] |= 0b000000101000000;
      rows[10] |= 0b000000111000000;
    } else {
      rows[9] |= 0b000000111000000;
    }
    if (activity == PLAY && frame) top = 0; // Hüpfen
  }

  memset(glyphs, 0, sizeof(glyphs));
  for (uint8_t i = 0; i < SPRITE_ROWS; i++) {
    uint8_t y = i + top;
    uint8_t first = y / 8 * 3;
    glyphs[first][y % 8] = rows[i] >> 10 & 0x1F;
    glyphs[first + 1][y % 8] = rows[i] >> 5 & 0x1F;
    glyphs[first + 2][y % 8] = rows[i] & 0x1F;
  }
}

// Überträgt höchstens ein geändertes Zeichen pro Aufruf. Der I2C-Bus ist langsam,
// so bleibt zwischen den Übertragungen Zeit, den Taster abzufragen.
void flushOne() {
  for (uint8_t i = 0; i < PET_GLYPHS; i++) {
    if (memcmp(glyphs[i], shownGlyphs[i], 8) != 0) {
      memcpy(shownGlyphs[i], glyphs[i], 8);
      lcd.createChar(i, glyphs[i]);
      return;
    }
  }
  for (uint8_t row = 0; row < ROWS; row++) {
    for (uint8_t col = 0; col < COLS; col++) {
      char c = canvas.cells[row][col];
      if (c != shownCells[row][col]) {
        shownCells[row][col] = c;
        lcd.setCursor(col, row);
        lcd.write((uint8_t)c);
        return;
      }
    }
  }
}

// ---------- Spielstand ----------

void loadPet() {
  uint16_t magic;
  EEPROM.get(EEPROM_ADDR, magic);
  if (magic == EEPROM_MAGIC) EEPROM.get(EEPROM_ADDR + sizeof(magic), pet);
  // Ohne gültigen Spielstand bleibt pet leer, und das ist ein neues Ei (EGG = 0)
}

// EEPROM.put schreibt nur Bytes, die sich geändert haben
void savePet() {
  EEPROM.put(EEPROM_ADDR, EEPROM_MAGIC);
  EEPROM.put(EEPROM_ADDR + sizeof(EEPROM_MAGIC), pet);
  savedAt = millis();
  saveDelay = SAVE_MS;
}

void saveSoon() {
  savedAt = millis();
  saveDelay = SAVE_AFTER_ACTION_MS;
}
