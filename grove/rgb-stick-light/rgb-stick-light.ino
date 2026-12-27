// Lichtstärke-Anzeige: Je heller es ist, desto mehr LEDs auf dem Stick leuchten.
// Die Farbe geht dabei von Blau (dunkel) über Grün nach Gelb (hell).
#include <Adafruit_NeoPixel.h>

const int SENSOR = A0;
const int PIN = 6;
const int ANZAHL = 10;
const int HELLIGKEIT = 80;

const unsigned int BLAU = 43690;  // Farbtöne im Farbkreis von 0 bis 65535
const unsigned int GELB = 10922;

Adafruit_NeoPixel stick(ANZAHL, PIN, NEO_GRB + NEO_KHZ800);

void setup() {
  stick.begin();
  stick.setBrightness(HELLIGKEIT);
  Serial.begin(9600);
}

void loop() {
  int licht = analogRead(SENSOR);  // 0 = ganz dunkel, 1023 = ganz hell
  int leuchten = map(licht, 0, 1023, 0, ANZAHL);

  stick.clear();
  for (int i = 0; i < leuchten; i++) {
    // Jede LED hat ihre feste Farbe: die erste blau, die letzte gelb
    unsigned int farbton = map(i, 0, ANZAHL - 1, BLAU, GELB);
    stick.setPixelColor(i, stick.ColorHSV(farbton));
  }
  stick.show();

  Serial.print("Licht: ");
  Serial.print(licht);
  Serial.print("  LEDs: ");
  Serial.println(leuchten);
  delay(200);
}
