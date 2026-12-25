// Regenbogen: Die Farben des Regenbogens wandern über den RGB-LED-Stick.
// Jede LED bekommt einen Farbton, und alle Farbtöne rücken Schritt für Schritt weiter.
#include <Adafruit_NeoPixel.h>

const int PIN = 6;
const int ANZAHL = 10;
const int HELLIGKEIT = 80;  // 0 bis 255, volle Helligkeit blendet richtig

Adafruit_NeoPixel stick(ANZAHL, PIN, NEO_GRB + NEO_KHZ800);

unsigned int start = 0;  // Farbton der ersten LED

void setup() {
  stick.begin();
  stick.setBrightness(HELLIGKEIT);
}

void loop() {
  for (int i = 0; i < ANZAHL; i++) {
    // Der Farbkreis reicht von 0 bis 65535: rot, gelb, grün, blau, lila und wieder rot.
    // Auf die 10 LEDs verteilt liegt einmal der ganze Regenbogen.
    unsigned int farbton = start + i * (65536L / ANZAHL);
    stick.setPixelColor(i, stick.ColorHSV(farbton));
  }
  stick.show();  // erst jetzt gehen die Farben an die LEDs

  start = start + 512;  // größer = schneller, negativ = andere Richtung
  delay(20);
}
