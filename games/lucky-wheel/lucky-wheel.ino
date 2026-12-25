// Glücksrad: Ein Licht kreist über den Stick. Ein Druck auf den LED-Taster bremst es,
// bis es auf einem Feld stehen bleibt. Jedes Feld hat seine eigene Farbe.
// Der Taster leuchtet, solange das Rad auf einen Druck wartet.
#include <Adafruit_NeoPixel.h>

const int PIN = 6;         // RGB-LED-Stick am Grove-Port D6
const int ANZAHL = 10;
const int HELLIGKEIT = 80;
const int TASTER_LED = 2;  // LED-Taster am Grove-Port D2: gelbes Kabel (SIG1)
const int TASTER = 3;      // weißes Kabel (SIG2), gedrückt = LOW
const int SUMMER = 4;      // Buzzer am Grove-Port D4

Adafruit_NeoPixel stick(ANZAHL, PIN, NEO_GRB + NEO_KHZ800);

int feld = 0;      // hier steht das Licht gerade
int pause = 40;    // Millisekunden pro Schritt, wird beim Bremsen länger
bool bremst = false;

// Farbe eines Feldes: die Felder teilen sich den Farbkreis
uint32_t farbe(int nummer) {
  return stick.ColorHSV(nummer * (65536L / ANZAHL));
}

void zeige() {
  stick.clear();
  stick.setPixelColor(feld, farbe(feld));
  stick.show();
}

void setup() {
  pinMode(TASTER_LED, OUTPUT);
  pinMode(TASTER, INPUT);
  stick.begin();
  stick.setBrightness(HELLIGKEIT);
  randomSeed(analogRead(A0));  // offener Pin: Rauschen als Zufall
  Serial.begin(9600);
  Serial.println("Drück den Taster, um das Rad zu bremsen!");
}

void loop() {
  digitalWrite(TASTER_LED, !bremst);

  if (!bremst && digitalRead(TASTER) == LOW) {
    bremst = true;
  }

  // Einen Schritt weiter, nach dem letzten Feld wieder zum ersten
  feld = (feld + 1) % ANZAHL;
  zeige();
  tone(SUMMER, 1500, 5);  // kurzes Klicken
  delay(pause);

  if (bremst) {
    // Jeder Schritt dauert etwas länger, der Zufall macht das Ende unvorhersehbar
    pause = pause + 5 + random(15);
    if (pause > 400) {
      Serial.print("Gewonnen hat Feld ");
      Serial.println(feld + 1);
      tone(SUMMER, 880, 400);
      // Das Gewinnerfeld blinkt
      for (int i = 0; i < 6; i++) {
        stick.clear();
        stick.show();
        delay(200);
        zeige();
        delay(200);
      }
      pause = 40;
      bremst = false;
    }
  }
}
