// Leuchtender Schalter: Jeder Druck auf den LED-Taster schaltet sein Licht ein oder aus.
// Der Taster liefert gedrückt LOW, losgelassen HIGH (der Pull-up sitzt auf dem Modul).

const int LED = 2;     // gelbes Kabel (SIG1)
const int TASTER = 3;  // weißes Kabel (SIG2)
const int ENTPRELLEN = 50;  // Millisekunden, die der Taster ruhig sein muss

bool an = false;
int vorher = HIGH;           // Zustand beim letzten Durchlauf
unsigned long gewechselt = 0;  // wann sich der Taster zuletzt bewegt hat
bool gezaehlt = true;        // ist der aktuelle Druck schon verarbeitet?

void setup() {
  pinMode(LED, OUTPUT);
  pinMode(TASTER, INPUT);
  Serial.begin(9600);
  Serial.println("Drück den Taster!");
}

void loop() {
  int jetzt = digitalRead(TASTER);

  // Ein echter Taster prellt: Beim Drücken springt der Kontakt ein paar Mal hin und her.
  // Deshalb merken wir uns nur, wann er sich zuletzt bewegt hat ...
  if (jetzt != vorher) {
    vorher = jetzt;
    gewechselt = millis();
    gezaehlt = false;
  }

  // ... und werten ihn erst aus, wenn er lange genug still war.
  if (!gezaehlt && millis() - gewechselt > ENTPRELLEN) {
    gezaehlt = true;
    if (jetzt == LOW) {  // gedrückt (nicht losgelassen)
      an = !an;
      digitalWrite(LED, an);
      Serial.println(an ? "Licht an" : "Licht aus");
    }
  }
}
