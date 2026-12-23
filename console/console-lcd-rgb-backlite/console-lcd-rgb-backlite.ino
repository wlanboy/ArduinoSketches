#include <Wire.h>
#include "rgb_lcd.h"

const uint8_t COLS = 16;
const uint8_t ROWS = 2;

// Farben für die Ziffern 0 bis 9 (Rot, Grün, Blau)
const uint8_t COLORS[10][3] = {
  {0, 0, 0},       // 0 Licht aus
  {255, 0, 0},     // 1 Rot
  {0, 255, 0},     // 2 Grün
  {0, 0, 255},     // 3 Blau
  {255, 160, 0},   // 4 Gelb
  {0, 255, 255},   // 5 Cyan
  {255, 0, 255},   // 6 Magenta
  {255, 60, 0},    // 7 Orange
  {100, 0, 255},   // 8 Violett
  {255, 255, 255}  // 9 Weiß
};

rgb_lcd lcd;

// Platz für '#', Farbziffer, je ein Leerzeichen, 32 Zeichen Text und '\0'. Der Rest einer längeren Zeile entfällt.
char line[COLS * ROWS + 5];
uint8_t length = 0;
bool blinking = false;

void setup() {
  Serial.begin(9600);
  lcd.begin(COLS, ROWS);
  lcd.noBlinkLED(); // Nach einem Reset des Arduino kann das LCD noch blinken
  lcd.print(F("Bereit"));
  Serial.println(F("Bereit. Eingabe: [#]<Farbe 0-9><Text>, z. B. 1Hallo, # = Blinken an/aus"));
}

void loop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      // Leere Zeilen übergehen, damit "\r\n" nur einmal zählt
      if (length > 0) {
        line[length] = '\0';
        length = 0;
        handleLine(line);
      }
    } else if (length < sizeof(line) - 1) {
      line[length++] = c;
    }
  }
}

void handleLine(const char *text) {
  if (text[0] == '#') {
    toggleBlink();
    text++;
    if (*text == ' ') text++;
    // Nur '#': Farbe und Text stehen lassen
    if (*text == '\0') {
      Serial.println(F("OK"));
      return;
    }
  }
  if (text[0] >= '0' && text[0] <= '9') {
    const uint8_t *color = COLORS[text[0] - '0'];
    lcd.setRGB(color[0], color[1], color[2]);
    text++;
    // Nur eine Ziffer: Farbe wechseln, Text stehen lassen
    if (*text == '\0') {
      Serial.println(F("OK"));
      return;
    }
    if (*text == ' ') text++;
  }
  showText(text);
  Serial.println(F("OK"));
}

void toggleBlink() {
  blinking = !blinking;
  if (blinking) {
    lcd.blinkLED();
  } else {
    lcd.noBlinkLED();
  }
}

// Text ab Zeile 1 anzeigen, nach 16 Zeichen geht es in Zeile 2 weiter
void showText(const char *text) {
  lcd.clear();
  for (uint8_t i = 0; i < COLS * ROWS && text[i] != '\0'; i++) {
    if (i % COLS == 0) lcd.setCursor(0, i / COLS);
    lcd.write((uint8_t)text[i]);
  }
}
