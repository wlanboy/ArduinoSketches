// Stoppuhr: Der erste Taster startet und stoppt, der zweite setzt auf null zurück.
// Bis 99,99 Sekunden zeigt die Anzeige Sekunden und Hundertstel, danach Minuten und Sekunden.
#include "TM1637.h"

const int START_STOPP = 4;  // Grove-Taster am Port D4
const int ZURUECK = 6;      // Grove-Taster am Port D6
const bool TASTER_GEGEN_GND = false;  // true: einfache Taster zwischen Pin und GND, ohne Widerstand

TM1637 anzeige(2, 3);  // Grove-Port D2: CLK an Pin 2, DIO an Pin 3

bool laeuft = false;
unsigned long gestartet = 0;  // millis() beim letzten Start
unsigned long vorher = 0;     // Zeit aus früheren Runden bis zum letzten Stopp
bool startVorher = false;
bool zurueckVorher = false;

// Grove-Taster liefern gedrückt HIGH, Taster gegen GND mit Pull-up liefern gedrückt LOW.
bool gedrueckt(int pin) {
  return digitalRead(pin) == (TASTER_GEGEN_GND ? LOW : HIGH);
}

// Gemessene Zeit in Millisekunden
unsigned long zeit() {
  if (laeuft) return vorher + (millis() - gestartet);
  return vorher;
}

void zeige(unsigned long ms) {
  int links, rechts;
  if (ms < 100000) {
    links = ms / 1000;          // Sekunden
    rechts = (ms / 10) % 100;   // Hundertstel
  } else {
    links = ms / 60000;         // Minuten
    rechts = (ms / 1000) % 60;  // Sekunden
  }
  anzeige.point(POINT_ON);
  anzeige.display(0, (links / 10) % 10);
  anzeige.display(1, links % 10);
  anzeige.display(2, rechts / 10);
  anzeige.display(3, rechts % 10);
}

void setup() {
  pinMode(START_STOPP, TASTER_GEGEN_GND ? INPUT_PULLUP : INPUT);
  pinMode(ZURUECK, TASTER_GEGEN_GND ? INPUT_PULLUP : INPUT);
  anzeige.init();
  anzeige.set(BRIGHT_TYPICAL);
  Serial.begin(9600);
  zeige(0);
}

void loop() {
  bool start = gedrueckt(START_STOPP);
  bool zurueck = gedrueckt(ZURUECK);

  // Nur der Moment des Drückens zählt: eben noch losgelassen, jetzt gedrückt
  if (start && !startVorher) {
    if (laeuft) {
      vorher = zeit();
      laeuft = false;
      Serial.print("Stopp: ");
      Serial.print(vorher / 1000.0, 2);
      Serial.println(" s");
    } else {
      gestartet = millis();
      laeuft = true;
      Serial.println("Start");
    }
  }
  if (zurueck && !zurueckVorher) {
    laeuft = false;
    vorher = 0;
    Serial.println("Zurück auf null");
  }
  startVorher = start;
  zurueckVorher = zurueck;

  zeige(zeit());
  delay(20);  // wartet auch das Prellen der Taster ab
}
