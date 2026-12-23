#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 20, 4);

const uint8_t BUTTON_PIN = 4;
// Offene Eingänge als Rauschquelle. A4 und A5 fehlen hier, dort hängt das LCD am I2C-Bus.
const uint8_t NOISE_PINS[] = {A0, A1, A2, A3};
const uint8_t NOISE_PIN_COUNT = sizeof(NOISE_PINS);

const uint16_t START_ROUNDS = 512; // Messrunden vor dem ersten Passwort
const uint8_t FRESH_ROUNDS = 32;   // Messrunden vor jedem weiteren Passwort
const uint8_t VALID_SECONDS = 60;
const uint8_t DEBOUNCE_MS = 30;

// 32 Zeichen ohne I, O, 0 und 1. Bei 32 Zeichen reichen genau 5 Bit pro Zeichen, alle sind gleich wahrscheinlich.
const char ALPHABET[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
const uint8_t PASSWORD_LENGTH = 10; // Gilt auch für den Token
char password[PASSWORD_LENGTH + 1];
char token[PASSWORD_LENGTH + 1];

// Entropie-Pool: Messwerte kommen in die Wörter 4 bis 11, danach mischt die ChaCha20-Permutation alles durch.
// Die Startwerte sind die ChaCha-Konstanten, denn aus lauter Nullen würden beim Mischen wieder Nullen.
uint32_t pool[16] = {0x61707865, 0x3320646e, 0x79622d32, 0x6b206574};

uint32_t generatedAt = 0;
uint8_t shownSeconds = 0;
bool lightOn = true;

bool buttonHeld = false;
uint32_t lastHighAt = 0;

// Eingabezeile der Konsole. Ein Zeichen mehr als das Passwort, damit zu lange Eingaben auffallen.
char line[PASSWORD_LENGTH + 2];
uint8_t lineLength = 0;

void setup() {
  Serial.begin(9600);
  pinMode(BUTTON_PIN, INPUT);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print(F("OTP Generator"));

  collectNoise(START_ROUNDS);
  newPassword();
  Serial.println(F("Bereit, Passwort eingeben"));
}

void loop() {
  collectNoise(1); // Sammelt auch zwischen zwei Passwörtern weiter

  if (buttonPressed() || millis() - generatedAt >= VALID_SECONDS * 1000UL) {
    newPassword();
  }
  readSerial();
  showRemaining();
}

// Sammelt Zeichen bis zum Zeilenende, Leerzeichen und Groß-/Kleinschreibung sind egal.
// Ein # schaltet sofort das Licht um und gehört nie zum Passwort.
void readSerial() {
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '#') {
      toggleLight();
    } else if (c == '\n' || c == '\r') {
      if (lineLength == 0) continue; // Leere Zeile oder zweites Zeichen von CR+LF
      line[lineLength] = '\0';
      lineLength = 0;
      checkPassword();
    } else if (c != ' ' && lineLength < sizeof(line) - 1) {
      line[lineLength++] = toupper(c);
    }
  }
}

void toggleLight() {
  lightOn = !lightOn;
  if (lightOn) lcd.backlight();
  else lcd.noBacklight();
}

// Bei richtigem Passwort geht der zugehörige Token zurück. Danach sind beide verbraucht und werden ersetzt.
void checkPassword() {
  if (strcmp(line, password) == 0) {
    Serial.print(F("OK "));
    Serial.println(token);
    newPassword();
  } else {
    Serial.println(F("Falsch oder abgelaufen"));
  }
}

// Meldet jeden Druck einmal. Der Taster gilt erst als losgelassen, wenn er DEBOUNCE_MS lang LOW war.
bool buttonPressed() {
  uint32_t now = millis();
  if (digitalRead(BUTTON_PIN) == HIGH) {
    lastHighAt = now;
    if (buttonHeld) return false;
    buttonHeld = true;
    return true;
  }
  if (now - lastHighAt >= DEBOUNCE_MS) buttonHeld = false;
  return false;
}

// Füllt target mit PASSWORD_LENGTH zufälligen Zeichen und mischt den Pool danach für die nächste Entnahme.
void randomText(char *target) {
  for (uint8_t i = 0; i < PASSWORD_LENGTH; i++) {
    // Zwei Zeichen pro Wort, damit das Passwort nur einen Teil des Pools verwendet
    uint8_t index = (pool[4 + i / 2] >> (i % 2 * 5)) & 31;
    target[i] = ALPHABET[index];
  }
  target[PASSWORD_LENGTH] = '\0';
  mixPool();
}

// Erzeugt Passwort und Token gemeinsam und startet die Gültigkeit neu.
void newPassword() {
  collectNoise(FRESH_ROUNDS);
  randomText(password);
  randomText(token);

  lcd.setCursor(0, 1);
  lcd.print(password);
  lcd.setCursor(0, 3);
  lcd.print(F("Token: "));
  lcd.print(token);

  generatedAt = millis();
  shownSeconds = 0; // Erzwingt eine neue Anzeige der Restzeit
}

void showRemaining() {
  uint32_t elapsed = (millis() - generatedAt) / 1000;
  if (elapsed >= VALID_SECONDS) return; // Der nächste Durchlauf erzeugt ein neues Passwort

  uint8_t seconds = VALID_SECONDS - elapsed;
  if (seconds == shownSeconds) return;
  shownSeconds = seconds;

  lcd.setCursor(0, 2);
  lcd.print(F("Restzeit: "));
  if (seconds < 10) lcd.print(' ');
  lcd.print(seconds);
  lcd.print(F(" s"));
}

// Eine Runde liest jeden Pin einmal und nimmt auch den Zeitpunkt der Messung mit auf.
void collectNoise(uint16_t rounds) {
  while (rounds--) {
    for (uint8_t i = 0; i < NOISE_PIN_COUNT; i++) {
      pool[4 + i] ^= analogRead(NOISE_PINS[i]);
      pool[8 + i] ^= micros();
    }
    mixPool();
  }
}

void mixPool() {
  for (uint8_t i = 0; i < 10; i++) {
    quarterRound(0, 4, 8, 12);
    quarterRound(1, 5, 9, 13);
    quarterRound(2, 6, 10, 14);
    quarterRound(3, 7, 11, 15);
    quarterRound(0, 5, 10, 15);
    quarterRound(1, 6, 11, 12);
    quarterRound(2, 7, 8, 13);
    quarterRound(3, 4, 9, 14);
  }
}

void quarterRound(uint8_t a, uint8_t b, uint8_t c, uint8_t d) {
  pool[a] += pool[b]; pool[d] = rotateLeft(pool[d] ^ pool[a], 16);
  pool[c] += pool[d]; pool[b] = rotateLeft(pool[b] ^ pool[c], 12);
  pool[a] += pool[b]; pool[d] = rotateLeft(pool[d] ^ pool[a], 8);
  pool[c] += pool[d]; pool[b] = rotateLeft(pool[b] ^ pool[c], 7);
}

uint32_t rotateLeft(uint32_t value, uint8_t bits) {
  return (value << bits) | (value >> (32 - bits));
}
