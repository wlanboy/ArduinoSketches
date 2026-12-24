#include <Wire.h>
#include <EEPROM.h>
#include "rgb_lcd.h"
#include "TM1637.h"

const uint8_t TM_CLK_PIN = 7;
const uint8_t TM_DIO_PIN = 8;
const uint8_t BUTTON1_PIN = 2;
const uint8_t BUTTON2_PIN = 3;
const uint8_t LED_RED_PIN = 6;
const uint8_t LED_GREEN_PIN = 10;
const uint8_t LED_BLUE_PIN = 11;
const uint8_t BUZZER_PIN = 12;
// Offene Eingänge als Rauschquelle für den Startwert des Zufalls
const uint8_t NOISE_PINS[] = {A1, A2, A3};

const uint16_t MIN_WAIT_MS = 2000;    // Wartezeit zwischen Rot und Grün
const uint16_t MAX_WAIT_MS = 6000;
const uint16_t DECOY_MS = 600;        // So lange leuchtet die blaue Täuschung
const uint8_t DECOY_CHANCE = 4;       // Jede vierte Runde im Schnitt, 0 schaltet die Täuschung ab
const uint32_t TIMEOUT_US = 3000000;  // Ohne Druck nach 3 s endet die Runde
const uint8_t WIN_POINTS = 3;         // Wer zuerst 3 Punkte hat, gewinnt (Best of 5)
const uint16_t RELEASE_MS = 50;       // So lange müssen beide Taster losgelassen sein

// Bestzeit im internen EEPROM, die Kennung zeigt, ob dort schon ein gültiger Wert steht
const int EEPROM_MAGIC_ADDR = 0;
const int EEPROM_BEST_ADDR = 2;
const uint16_t EEPROM_MAGIC = 0xBE57;
const uint16_t NO_BEST = 0xFFFF;

// Ergebnis einer Abfrage beider Taster
enum { NOBODY = 0, PLAYER1 = 1, PLAYER2 = 2, BOTH = 3 };

rgb_lcd lcd;
TM1637 tm1637(TM_CLK_PIN, TM_DIO_PIN);
uint16_t bestMs = NO_BEST;

void setup() {
  Serial.begin(9600);
  pinMode(BUTTON1_PIN, INPUT);
  pinMode(BUTTON2_PIN, INPUT);
  pinMode(LED_RED_PIN, OUTPUT);
  pinMode(LED_GREEN_PIN, OUTPUT);
  pinMode(LED_BLUE_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  tm1637.init();
  tm1637.set(BRIGHT_TYPICAL);
  lcd.begin(16, 2);
  lcd.noBlinkLED();

  seedRandom();
  loadBest();
  // Wer beim Einschalten Taster 1 hält, löscht die Bestzeit
  if (readButtons() & PLAYER1) {
    bestMs = NO_BEST;
    saveBest();
    showLines(F("Bestzeit"), F("geloescht"));
    Serial.println(F("Bestzeit geloescht"));
    delay(1500);
  }
}

void loop() {
  setLeds(LOW, LOW, LOW);
  lcd.setRGB(255, 255, 255);
  showLines(F("Reaktionstest"), F("T1 Einzel T2 Duo"));
  if (bestMs == NO_BEST) showDashes();
  else showNumber(bestMs);

  waitRelease();
  uint8_t choice;
  do {
    choice = readButtons();
  } while (choice == NOBODY);

  if (choice & PLAYER1) playSolo();
  else playDuel();
}

// ---------- Einzelmodus ----------

void playSolo() {
  Serial.println(F("Einzelmodus"));
  while (true) {
    uint32_t reactionUs = 0;
    uint8_t result = playRound(PLAYER1, reactionUs);
    lcd.clear();

    if (result == NOBODY) {
      lcd.setRGB(255, 255, 255);
      lcd.print(F("Zu langsam"));
      showDashes();
    } else if (result == PLAYER1 && reactionUs == 0) {
      lcd.setRGB(255, 0, 0);
      lcd.print(F("Fehlstart"));
      showDashes();
      tone(BUZZER_PIN, 200, 400);
    } else {
      uint16_t ms = reactionUs / 1000;
      showNumber(ms);
      lcd.print(F("Zeit "));
      lcd.print(ms);
      lcd.print(F(" ms"));
      lcd.setCursor(0, 1);
      if (ms < bestMs) {
        bestMs = ms;
        saveBest();
        lcd.setRGB(0, 255, 0);
        lcd.print(F("Neuer Rekord!"));
        playMelody();
      } else {
        lcd.setRGB(255, 255, 255);
        lcd.print(F("Best "));
        lcd.print(bestMs);
        lcd.print(F(" ms"));
      }
      Serial.print(F("Reaktionszeit "));
      Serial.print(ms);
      Serial.println(F(" ms"));
    }

    // Taster 1 startet die nächste Runde, Taster 2 führt zurück ins Menü
    delay(1000);
    lcd.setCursor(0, 1);
    if (result != PLAYER1 || reactionUs == 0) lcd.print(F("T1 neu  T2 Ende"));
    waitRelease();
    uint8_t choice;
    do {
      choice = readButtons();
    } while (choice == NOBODY);
    if (!(choice & PLAYER1)) return;
  }
}

// ---------- Duell ----------

void playDuel() {
  Serial.println(F("Duell"));
  uint8_t score1 = 0;
  uint8_t score2 = 0;
  uint8_t roundNo = 1;

  while (score1 < WIN_POINTS && score2 < WIN_POINTS) {
    showScoreOnLcd(roundNo, score1, score2);
    uint32_t reactionUs = 0;
    uint8_t result = playRound(BOTH, reactionUs);

    lcd.setCursor(0, 1);
    if (result == NOBODY) {
      lcd.print(F("Zu langsam      "));
    } else if (result == BOTH) {
      lcd.print(reactionUs == 0 ? F("Beide Fehlstart ") : F("Gleichzeitig    "));
    } else if (reactionUs == 0) {
      // Fehlstart: Der Punkt geht an den anderen Spieler
      if (result == PLAYER1) score2++;
      else score1++;
      lcd.print(F("Fehlstart S"));
      lcd.print(result);
      lcd.print(F("    "));
      tone(BUZZER_PIN, 200, 400);
    } else {
      if (result == PLAYER1) score1++;
      else score2++;
      uint16_t ms = reactionUs / 1000;
      showNumber(ms);
      lcd.print('S');
      lcd.print(result);
      lcd.print(F(" in "));
      lcd.print(ms);
      lcd.print(F(" ms      "));
      tone(BUZZER_PIN, 1500, 100);
    }
    Serial.print(F("Runde "));
    Serial.print(roundNo);
    Serial.print(F(": "));
    Serial.print(score1);
    Serial.print(':');
    Serial.println(score2);

    showLeaderColor(score1, score2);
    delay(2500);
    roundNo++;
  }

  // Siegerehrung
  uint8_t winner = score1 > score2 ? PLAYER1 : PLAYER2;
  showLeaderColor(score1, score2);
  showScore(score1, score2);
  lcd.clear();
  lcd.print(F("Spieler "));
  lcd.print(winner);
  lcd.print(F(" siegt"));
  lcd.setCursor(0, 1);
  lcd.print(F("Ergebnis "));
  lcd.print(score1);
  lcd.print(':');
  lcd.print(score2);
  playMelody();

  waitRelease();
  while (readButtons() == NOBODY) {
  }
}

void showScoreOnLcd(uint8_t roundNo, uint8_t score1, uint8_t score2) {
  lcd.clear();
  lcd.print(F("Runde "));
  lcd.print(roundNo);
  lcd.setCursor(12, 0);
  lcd.print(score1);
  lcd.print(':');
  lcd.print(score2);
  showScore(score1, score2);
}

// Spieler 1 Cyan, Spieler 2 Magenta, bei Gleichstand Weiß
void showLeaderColor(uint8_t score1, uint8_t score2) {
  if (score1 > score2) lcd.setRGB(0, 255, 255);
  else if (score2 > score1) lcd.setRGB(255, 0, 255);
  else lcd.setRGB(255, 255, 255);
}

// ---------- Eine Runde ----------

// Spielt eine Runde: Rot, zufällige Wartezeit, eventuell blaue Täuschung, dann Grün.
// players gibt an, welche Taster zählen. Rückgabe ist, wer gedrückt hat.
// reactionUs bleibt bei einem Fehlstart 0, sonst steht dort die Reaktionszeit.
uint8_t playRound(uint8_t players, uint32_t &reactionUs) {
  waitRelease();
  reactionUs = 0;
  setLeds(HIGH, LOW, LOW);
  if (players == PLAYER1) showLines(F("Achtung ..."), F(""));
  else {
    lcd.setCursor(0, 1);
    lcd.print(F("Achtung ...     "));
  }

  uint16_t waitMs = random(MIN_WAIT_MS, MAX_WAIT_MS + 1);
  uint8_t early;
  if (DECOY_CHANCE > 0 && random(DECOY_CHANCE) == 0) {
    uint16_t decoyAt = random(500, waitMs - DECOY_MS);
    early = waitForFalseStart(decoyAt, players);
    if (early == NOBODY) {
      setLeds(LOW, LOW, HIGH);
      early = waitForFalseStart(DECOY_MS, players);
      setLeds(HIGH, LOW, LOW);
    }
    if (early == NOBODY) early = waitForFalseStart(waitMs - decoyAt - DECOY_MS, players);
  } else {
    early = waitForFalseStart(waitMs, players);
  }
  if (early != NOBODY) {
    setLeds(LOW, LOW, LOW);
    return early;
  }

  setLeds(LOW, HIGH, LOW);
  uint8_t who = waitForPress(players, reactionUs);
  setLeds(LOW, LOW, LOW);
  // Der Zeitpunkt des Drückens hängt vom Menschen ab und macht den Zufall für die nächste Runde unberechenbarer
  randomSeed(random() ^ micros());
  return who;
}

// Wartet ms Millisekunden. Drückt in der Zeit jemand, kommt er sofort als Fehlstarter zurück.
uint8_t waitForFalseStart(uint16_t ms, uint8_t players) {
  uint32_t start = millis();
  while (millis() - start < ms) {
    uint8_t who = readButtons() & players;
    if (who != NOBODY) return who;
  }
  return NOBODY;
}

// Fragt beide Taster in einer engen Schleife ab. Drücken beide im selben Durchlauf, zählt das als gleichzeitig.
uint8_t waitForPress(uint8_t players, uint32_t &reactionUs) {
  uint32_t start = micros();
  while (true) {
    uint8_t who = readButtons() & players;
    uint32_t elapsed = micros() - start;
    if (who != NOBODY) {
      reactionUs = elapsed > 0 ? elapsed : 1; // 0 ist für Fehlstarts reserviert
      return who;
    }
    if (elapsed >= TIMEOUT_US) return NOBODY;
  }
}

// ---------- Hilfsfunktionen ----------

// Die Taster liefern HIGH, wenn sie gedrückt sind
uint8_t readButtons() {
  uint8_t who = NOBODY;
  if (digitalRead(BUTTON1_PIN) == HIGH) who |= PLAYER1;
  if (digitalRead(BUTTON2_PIN) == HIGH) who |= PLAYER2;
  return who;
}

// Wartet, bis beide Taster RELEASE_MS lang losgelassen sind. Das fängt auch das Prellen ab.
void waitRelease() {
  uint32_t freeSince = millis();
  while (millis() - freeSince < RELEASE_MS) {
    if (readButtons() != NOBODY) freeSince = millis();
  }
}

void setLeds(uint8_t red, uint8_t green, uint8_t blue) {
  digitalWrite(LED_RED_PIN, red);
  digitalWrite(LED_GREEN_PIN, green);
  digitalWrite(LED_BLUE_PIN, blue);
}

void showLines(const __FlashStringHelper *line1, const __FlashStringHelper *line2) {
  lcd.clear();
  lcd.print(line1);
  lcd.setCursor(0, 1);
  lcd.print(line2);
}

// Zahl rechtsbündig ohne führende Nullen, 0x7f lässt eine Stelle dunkel
void showNumber(uint16_t value) {
  if (value > 9999) value = 9999;
  int8_t digits[4];
  for (int8_t i = 3; i >= 0; i--) {
    digits[i] = (value > 0 || i == 3) ? value % 10 : 0x7f;
    value /= 10;
  }
  tm1637.point(POINT_OFF);
  tm1637.display(digits);
}

void showDashes() {
  int8_t digits[4] = {'-', '-', '-', '-'};
  tm1637.point(POINT_OFF);
  tm1637.display(digits);
}

// Spielstand als "1  2" mit Doppelpunkt dazwischen
void showScore(uint8_t score1, uint8_t score2) {
  int8_t digits[4] = {0x7f, (int8_t)score1, (int8_t)score2, 0x7f};
  tm1637.point(POINT_ON);
  tm1637.display(digits);
}

void playMelody() {
  const uint16_t notes[] = {523, 659, 784, 1047};
  for (uint8_t i = 0; i < 4; i++) {
    tone(BUZZER_PIN, notes[i], 120);
    delay(150);
  }
}

// Mischt die unteren Bits der offenen Eingänge mit dem Zeitpunkt der Messung
void seedRandom() {
  uint32_t seed = 0;
  for (uint8_t i = 0; i < 96; i++) {
    seed = (seed << 3 | seed >> 29) ^ analogRead(NOISE_PINS[i % 3]) ^ micros();
  }
  randomSeed(seed);
}

void loadBest() {
  uint16_t magic;
  EEPROM.get(EEPROM_MAGIC_ADDR, magic);
  if (magic == EEPROM_MAGIC) EEPROM.get(EEPROM_BEST_ADDR, bestMs);
  else bestMs = NO_BEST;
}

void saveBest() {
  EEPROM.put(EEPROM_MAGIC_ADDR, EEPROM_MAGIC);
  EEPROM.put(EEPROM_BEST_ADDR, bestMs);
}
