#include <Wire.h>
#include "rgb_lcd.h"
#include "Adafruit_GFX.h"
#include "Adafruit_LEDBackpack.h"

const uint8_t BUTTON_PIN = 2;
// Offene Eingänge als Rauschquelle. A4 und A5 fehlen hier, dort liegt der I2C-Bus.
const uint8_t NOISE_PINS[] = {A0, A1, A2, A3};

const uint8_t DEBOUNCE_MS = 30;
const uint16_t DOUBLE_PRESS_MS = 400; // Zweiter Druck innerhalb dieser Zeit würfelt zwei Würfel
const uint16_t LONG_PRESS_MS = 1000;
const uint8_t HISTORY_SIZE = 4;
const uint8_t LCD_COLS = 16;
const uint8_t LCD_ROWS = 2;

enum Mode { DICE, COIN, LOTTO, MODE_COUNT };
enum Press { NONE, SHORT, DOUBLE, LONG };

rgb_lcd lcd;
Adafruit_8x8matrix matrix = Adafruit_8x8matrix();

// Augen eines Würfels in einem 3x3-Raster, von links gelesen: Zeile für Zeile, je 3 Bit von links nach rechts
const uint16_t PIPS[7] = {
  0,
  0b000010000, // 1: Mitte
  0b100000001, // 2: oben links, unten rechts
  0b100010001, // 3
  0b101000101, // 4: vier Ecken
  0b101010101, // 5
  0b101101101  // 6: linke und rechte Spalte
};

Mode mode = DICE;
uint8_t history[HISTORY_SIZE]; // Neuester Wert vorn
uint8_t historyCount = 0;

// Statistik, getrennt nach einem und zwei Würfeln
uint16_t singleCount = 0;
uint32_t singleSum = 0;
uint16_t doubleCount = 0;
uint32_t doubleSum = 0;
uint16_t heads = 0;
uint16_t tails = 0;
uint16_t lottoDraws = 0;

// Zustand des Tasters
bool buttonDown = false;
bool longReported = false;
bool waitingForSecond = false; // Erster Druck ist vorbei, ein zweiter kann noch folgen
bool secondPress = false;      // Der laufende Druck ist der zweite
uint32_t pressedAt = 0;
uint32_t releasedAt = 0;
uint32_t lastChangeAt = 0;

void setup() {
  Serial.begin(9600);
  pinMode(BUTTON_PIN, INPUT);

  // Das LCD muss vor der Matrix starten: Ältere Versionen hören nach dem Einschalten auch auf 0x70, die Adresse
  // der Matrix. lcd.begin() schaltet das ab.
  lcd.begin(LCD_COLS, LCD_ROWS);
  matrix.begin(0x70);
  matrix.setBrightness(8);
  matrix.setTextWrap(false);
  matrix.setTextColor(LED_ON);

  seedRandom();
  enterMode(DICE);
  Serial.println(F("Bereit. Kurz: wuerfeln, zweimal kurz: zwei Wuerfel, lang: Modus wechseln"));
}

void loop() {
  uint8_t press = readButton(mode == DICE);
  if (press == NONE) return;

  // Der Zeitpunkt des Drückens hängt vom Menschen ab und mischt den Zufall bei jedem Wurf neu
  randomSeed(random() ^ micros() ^ analogRead(NOISE_PINS[micros() % 4]));

  if (press == LONG) {
    enterMode((Mode)((mode + 1) % MODE_COUNT));
    return;
  }
  switch (mode) {
    case DICE: rollDice(press == DOUBLE ? 2 : 1); break;
    case COIN: flipCoin(); break;
    case LOTTO: drawLotto(); break;
    default: break;
  }
}

// ---------- Taster ----------

// Liefert NONE, SHORT, DOUBLE oder LONG. Mit allowDouble wartet ein kurzer Druck DOUBLE_PRESS_MS auf einen
// zweiten, sonst zählt er sofort beim Loslassen. Der Taster liefert HIGH, wenn er gedrückt ist.
uint8_t readButton(bool allowDouble) {
  uint32_t now = millis();
  bool down = digitalRead(BUTTON_PIN) == HIGH;

  if (down != buttonDown && now - lastChangeAt >= DEBOUNCE_MS) {
    buttonDown = down;
    lastChangeAt = now;
    if (down) {
      pressedAt = now;
      longReported = false;
      secondPress = waitingForSecond;
      waitingForSecond = false;
    } else if (!longReported) {
      if (secondPress) {
        secondPress = false;
        return DOUBLE;
      }
      if (!allowDouble) return SHORT;
      waitingForSecond = true;
      releasedAt = now;
    }
  }
  if (buttonDown && !longReported && now - pressedAt >= LONG_PRESS_MS) {
    longReported = true;
    secondPress = false;
    return LONG;
  }
  if (waitingForSecond && now - releasedAt > DOUBLE_PRESS_MS) {
    waitingForSecond = false;
    return SHORT;
  }
  return NONE;
}

// ---------- Modi ----------

void enterMode(Mode newMode) {
  mode = newMode;
  historyCount = 0;
  lcd.clear();
  lcd.print(modeName());
  lcd.setCursor(0, 1);
  lcd.print(mode == DICE ? F("Kurz 1 doppelt 2") : F("Kurz druecken"));

  matrix.clear();
  matrix.setCursor(2, 0);
  matrix.print(mode == DICE ? 'W' : mode == COIN ? 'M' : 'L');
  matrix.writeDisplay();

  Serial.print(F("Modus: "));
  Serial.println(modeName());
}

const __FlashStringHelper *modeName() {
  if (mode == COIN) return F("Muenzwurf");
  if (mode == LOTTO) return F("Lotto 6 aus 49");
  return F("Wuerfel");
}

// ---------- Würfel ----------

void rollDice(uint8_t count) {
  uint8_t faces[2] = {0, 0};

  // Rollanimation: zufällige Augen, die immer langsamer wechseln
  uint16_t pause = 30;
  for (uint8_t frame = 0; frame < 14; frame++) {
    for (uint8_t i = 0; i < count; i++) faces[i] = otherFace(faces[i]);
    drawDice(faces, count);
    delay(pause);
    pause += pause / 4 + 5;
  }

  // Das Ergebnis ist unabhängig von der Animation
  for (uint8_t i = 0; i < count; i++) faces[i] = random(1, 7);
  drawDice(faces, count);

  uint8_t total = faces[0] + faces[1];
  addHistory(total);
  if (count == 1) {
    singleCount++;
    singleSum += total;
  } else {
    doubleCount++;
    doubleSum += total;
  }

  clearRow(0);
  lcd.print(faces[0]);
  if (count == 2) {
    lcd.print('+');
    lcd.print(faces[1]);
    lcd.print('=');
    lcd.print(total);
  }
  showHistory();

  // Mittelwert der Würfe mit gleicher Würfelzahl, bei einem fairen Würfel 3,5 bzw. 7
  clearRow(1);
  uint16_t n = count == 1 ? singleCount : doubleCount;
  uint32_t sum = count == 1 ? singleSum : doubleSum;
  lcd.print(count);
  lcd.print(F("W "));
  lcd.print(n);
  lcd.print(F("x "));
  lcd.print((float)sum / n, 2);

  Serial.print(F("Wurf "));
  Serial.print(faces[0]);
  if (count == 2) {
    Serial.print(' ');
    Serial.print(faces[1]);
  }
  Serial.println();
}

// Zufällige Augenzahl, die sich von der vorigen unterscheidet, damit die Animation sichtbar wechselt
uint8_t otherFace(uint8_t previous) {
  uint8_t face;
  do {
    face = random(1, 7);
  } while (face == previous);
  return face;
}

// Ein Würfel nutzt die ganze Matrix mit Augen aus 2x2 Punkten.
// Zwei Würfel stehen nebeneinander, je 3 Spalten breit mit Augen aus 1x2 Punkten.
void drawDice(const uint8_t *faces, uint8_t count) {
  matrix.clear();
  if (count == 1) {
    drawFace(faces[0], 0, 3, 2);
  } else {
    drawFace(faces[0], 0, 1, 1);
    drawFace(faces[1], 5, 1, 1);
  }
  matrix.writeDisplay();
}

// Zeichnet die Augen in ein 3x3-Raster. Die Zeilen liegen bei y = 0, 3 und 6, jedes Auge ist 2 Punkte hoch.
void drawFace(uint8_t value, uint8_t x0, uint8_t colStep, uint8_t pipWidth) {
  for (uint8_t bit = 0; bit < 9; bit++) {
    if (PIPS[value] & (1 << (8 - bit))) {
      uint8_t col = bit % 3;
      uint8_t row = bit / 3;
      matrix.fillRect(x0 + col * colStep, row * 3, pipWidth, 2, LED_ON);
    }
  }
}

// ---------- Münze ----------

void flipCoin() {
  // Die Münze dreht sich: Buchstabe, Kante, anderer Buchstabe, Kante, immer langsamer
  uint16_t pause = 40;
  for (uint8_t frame = 0; frame < 12; frame++) {
    matrix.clear();
    if (frame % 2 == 1) {
      matrix.drawFastHLine(0, 3, 8, LED_ON);
      matrix.drawFastHLine(0, 4, 8, LED_ON);
    } else {
      matrix.setCursor(2, 0);
      matrix.print(frame % 4 == 0 ? 'K' : 'Z');
    }
    matrix.writeDisplay();
    delay(pause);
    pause += pause / 5 + 5;
  }

  bool isHeads = random(2) == 0;
  matrix.clear();
  matrix.setCursor(2, 0);
  matrix.print(isHeads ? 'K' : 'Z');
  matrix.writeDisplay();

  if (isHeads) heads++;
  else tails++;
  addHistory(isHeads ? 1 : 0);

  clearRow(0);
  lcd.print(isHeads ? F("Kopf") : F("Zahl"));
  showHistory();
  clearRow(1);
  lcd.print(F("K "));
  lcd.print(heads);
  lcd.print(F("  Z "));
  lcd.print(tails);

  Serial.println(isHeads ? F("Kopf") : F("Zahl"));
}

// ---------- Lotto ----------

void drawLotto() {
  // Ziehen ohne Zurücklegen: die ersten 6 Plätze einer teilweise gemischten Liste
  uint8_t balls[49];
  for (uint8_t i = 0; i < 49; i++) balls[i] = i + 1;
  for (uint8_t i = 0; i < 6; i++) {
    uint8_t j = random(i, 49);
    uint8_t swap = balls[i];
    balls[i] = balls[j];
    balls[j] = swap;
  }
  uint8_t bonus = random(0, 10);
  lottoDraws++;

  // Jede Zahl läuft einmal über die Matrix und erscheint dann auf dem LCD
  lcd.clear();
  for (uint8_t i = 0; i < 6; i++) {
    scrollNumber(balls[i]);
    printBall(i, balls[i]);
  }

  // Zum Schluss sortiert anzeigen
  sortAscending(balls, 6);
  Serial.print(F("Lotto"));
  for (uint8_t i = 0; i < 6; i++) {
    printBall(i, balls[i]);
    Serial.print(' ');
    Serial.print(balls[i]);
  }
  lcd.setCursor(9, 0);
  lcd.print(F("Nr."));
  lcd.print(lottoDraws);
  scrollNumber(bonus);
  lcd.setCursor(9, 1);
  lcd.print(F("SZ "));
  lcd.print(bonus);
  Serial.print(F(", Superzahl "));
  Serial.println(bonus);

  // Die Matrix zeigt am Ende die Superzahl
  matrix.clear();
  matrix.setCursor(2, 0);
  matrix.print(bonus);
  matrix.writeDisplay();
}

// Schreibt eine Lottozahl rechtsbündig auf ihren Platz, drei Zahlen pro LCD-Zeile
void printBall(uint8_t index, uint8_t value) {
  lcd.setCursor(index % 3 * 3, index / 3);
  if (value < 10) lcd.print(' ');
  lcd.print(value);
}

// Lässt eine Zahl von rechts nach links über die Matrix laufen, 6 Punkte pro Ziffer
void scrollNumber(uint8_t value) {
  int8_t width = value >= 10 ? 12 : 6;
  for (int8_t x = 8; x >= -width; x--) {
    matrix.clear();
    matrix.setCursor(x, 0);
    matrix.print(value);
    matrix.writeDisplay();
    delay(35);
  }
}

void sortAscending(uint8_t *values, uint8_t count) {
  for (uint8_t i = 1; i < count; i++) {
    uint8_t value = values[i];
    int8_t j = i - 1;
    while (j >= 0 && values[j] > value) {
      values[j + 1] = values[j];
      j--;
    }
    values[j + 1] = value;
  }
}

// ---------- Verlauf und LCD ----------

void addHistory(uint8_t value) {
  for (uint8_t i = HISTORY_SIZE - 1; i > 0; i--) history[i] = history[i - 1];
  history[0] = value;
  if (historyCount < HISTORY_SIZE) historyCount++;
}

// Hängt die Würfe vor dem aktuellen hinter das Ergebnis, der neueste zuerst, beim Münzwurf als K und Z.
// Der längste Fall "6+6=12 <12 12 12" füllt die 16 Zeichen genau.
void showHistory() {
  if (historyCount < 2) return;
  lcd.print(F(" <"));
  for (uint8_t i = 1; i < historyCount; i++) {
    if (i > 1) lcd.print(' ');
    if (mode == COIN) lcd.print(history[i] ? 'K' : 'Z');
    else lcd.print(history[i]);
  }
}

// Löscht eine Zeile und setzt den Cursor an ihren Anfang
void clearRow(uint8_t row) {
  lcd.setCursor(0, row);
  for (uint8_t i = 0; i < LCD_COLS; i++) lcd.print(' ');
  lcd.setCursor(0, row);
}

// Mischt die unteren Bits der offenen Eingänge mit dem Zeitpunkt der Messung
void seedRandom() {
  uint32_t seed = 0;
  for (uint8_t i = 0; i < 128; i++) {
    seed = (seed << 3 | seed >> 29) ^ analogRead(NOISE_PINS[i % 4]) ^ micros();
  }
  randomSeed(seed);
}
