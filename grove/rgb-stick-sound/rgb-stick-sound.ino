// Lautstärke-Anzeige: Der Stick zeigt als Balken, wie laut es ist, von Grün über Gelb nach Rot.
// Der Balken springt sofort hoch und sinkt dann langsam ab, wie bei einer Stereoanlage.
// Zum Ausprobieren in die Hände klatschen oder Musik laufen lassen.
#include <Adafruit_NeoPixel.h>

const int SENSOR = A0;
const int PIN = 6;
const int ANZAHL = 10;
const int HELLIGKEIT = 80;
const int LAUT = 900;     // ab diesem Messwert ist der Balken voll
const int ABFALLEN = 80;  // Millisekunden, bis der Balken eine LED sinkt

const unsigned int GRUEN = 21845;  // Farbtöne im Farbkreis von 0 bis 65535
const unsigned int ROT = 0;

Adafruit_NeoPixel stick(ANZAHL, PIN, NEO_GRB + NEO_KHZ800);

int hoehe = 0;  // wie viele LEDs gerade leuchten
unsigned long zuletzt = 0;

void setup() {
  stick.begin();
  stick.setBrightness(HELLIGKEIT);
  Serial.begin(9600);
}

void loop() {
  int pegel = analogRead(SENSOR);
  int neu = map(constrain(pegel, 0, LAUT), 0, LAUT, 0, ANZAHL);

  if (neu > hoehe) {
    hoehe = neu;  // lauter: sofort hochspringen
    zuletzt = millis();
    Serial.print("Pegel: ");
    Serial.println(pegel);
  } else if (neu < hoehe && millis() - zuletzt > ABFALLEN) {
    hoehe = hoehe - 1;  // leiser: eine LED absinken
    zuletzt = millis();
  }

  stick.clear();
  for (int i = 0; i < hoehe; i++) {
    unsigned int farbton = map(i, 0, ANZAHL - 1, GRUEN, ROT);
    stick.setPixelColor(i, stick.ColorHSV(farbton));
  }
  stick.show();
  delay(10);
}
