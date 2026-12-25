// Morser: selbst tasten ODER Text in die Konsole tippen

const int BUZZER = 2;
const int TASTER = 3;
const int EINHEIT = 150;   // Dauer eines Punkts in ms (kleiner = schneller)

const char* BUCHSTABEN[] = {
  ".-",   "-...", "-.-.", "-..",  ".",    "..-.", "--.",  "....", "..",    // A-I
  ".---", "-.-",  ".-..", "--",   "-.",   "---",  ".--.", "--.-", ".-.",   // J-R
  "...",  "-",    "..-",  "...-", ".--",  "-..-", "-.--", "--.."           // S-Z
};

const char* ZIFFERN[] = {
  "-----", ".----", "..---", "...--", "....-",   // 0-4
  ".....", "-....", "--...", "---..", "----."    // 5-9
};

// Zustand beim Tasten
String eingabe = "";                 // bisher getastete Punkte und Striche
bool gedrueckt = false;
unsigned long ereignisAm = 0;        // Zeitpunkt der letzten Flanke
bool wortLueckeGemeldet = true;

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(TASTER, INPUT);            // gedrückt = HIGH
  Serial.begin(9600);
  Serial.println("Morser bereit! Text eintippen oder Taster druecken.");
}

void loop() {
  if (Serial.available() > 0) {
    String text = Serial.readStringUntil('\n');
    morseText(text);
  }
  tasten();
}

// ---------- Ausgabe: Text als Morsezeichen ----------

void signal(int dauer) {
  digitalWrite(LED_BUILTIN, HIGH);
  tone(BUZZER, 700);
  delay(dauer);
  noTone(BUZZER);
  digitalWrite(LED_BUILTIN, LOW);
  delay(EINHEIT);                    // Pause zwischen den Zeichen eines Buchstabens
}

const char* morseCode(char c) {
  c = toupper(c);
  if (c >= 'A' && c <= 'Z') return BUCHSTABEN[c - 'A'];
  if (c >= '0' && c <= '9') return ZIFFERN[c - '0'];
  return NULL;
}

void morseText(String text) {
  text.trim();
  Serial.print("Sende: ");
  Serial.println(text);
  for (unsigned int i = 0; i < text.length(); i++) {
    char c = text[i];
    if (c == ' ') {
      delay(4 * EINHEIT);            // zusammen mit den Pausen davor = 7 Einheiten
      Serial.println();
      continue;
    }
    const char* code = morseCode(c);
    if (code == NULL) continue;      // unbekannte Zeichen überspringen
    Serial.print(code);
    Serial.print(' ');
    for (const char* p = code; *p; p++) {
      signal(*p == '.' ? EINHEIT : 3 * EINHEIT);
    }
    delay(2 * EINHEIT);              // zusammen mit der Pause davor = 3 Einheiten
  }
  Serial.println();
}

// ---------- Eingabe: Taster als Morsetaste ----------

char dekodiere(const String& code) {
  for (int i = 0; i < 26; i++) {
    if (code == BUCHSTABEN[i]) return 'A' + i;
  }
  for (int i = 0; i < 10; i++) {
    if (code == ZIFFERN[i]) return '0' + i;
  }
  return '?';
}

void tasten() {
  bool jetzt = digitalRead(TASTER) == HIGH;
  unsigned long t = millis();

  if (jetzt != gedrueckt) {
    delay(20);                       // entprellen
    if ((digitalRead(TASTER) == HIGH) != jetzt) return;
    if (jetzt) {
      tone(BUZZER, 700);
      digitalWrite(LED_BUILTIN, HIGH);
    } else {
      noTone(BUZZER);
      digitalWrite(LED_BUILTIN, LOW);
      eingabe += (t - ereignisAm < 2 * EINHEIT) ? '.' : '-';
      wortLueckeGemeldet = false;
    }
    gedrueckt = jetzt;
    ereignisAm = t;
    return;
  }

  if (gedrueckt || wortLueckeGemeldet) return;
  unsigned long pause = t - ereignisAm;
  if (eingabe.length() > 0 && pause >= 3 * EINHEIT) {
    Serial.print(dekodiere(eingabe));
    eingabe = "";
  }
  if (eingabe.length() == 0 && pause >= 7 * EINHEIT) {
    Serial.print(' ');
    wortLueckeGemeldet = true;
  }
}
