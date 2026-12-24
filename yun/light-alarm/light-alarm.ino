const uint8_t ARM_PIN = 2;    // Taster gegen GND, schaltet scharf
const uint8_t DISARM_PIN = 3; // Taster gegen GND, schaltet aus
const uint8_t GREEN_PIN = 5;
const uint8_t RED_PIN = 6;
const uint8_t LIGHT_PIN = A0;

// Ab diesem Lichtwert (0 bis 1023) gilt es als hell, also ab drei Stellen
const int THRESHOLD = 100;

// Unter diesem Lichtwert endet ein ausgelöster Alarm, die Überwachung bleibt scharf
const int DARK_THRESHOLD = 30;

// Zeit nach dem Einschalten, um das Licht auszumachen
const unsigned long ARM_DELAY_MS = 3000;

// Lampen am Stromnetz flackern mit 100 Hz. 20 ms sind zwei volle Perioden.
const unsigned long MEASURE_MS = 20;

const unsigned long BLINK_MS = 250;
const unsigned long PRINT_MS = 1000;

enum State : uint8_t { DISARMED, ARMING, ARMED, ALARM };

State state = DISARMED;
unsigned long stateSince = 0;
unsigned long lastPrint = 0;
bool armWasPressed = false;
bool disarmWasPressed = false;

void setup() {
  pinMode(ARM_PIN, INPUT_PULLUP);
  pinMode(DISARM_PIN, INPUT_PULLUP);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(RED_PIN, OUTPUT);
  Serial.begin(9600); // Nicht auf den Monitor warten, der Alarm läuft auch ohne PC
}

void loop() {
  // Die Messung dauert 20 ms. In diesem Takt werden auch die Taster gelesen,
  // eine eigene Entprellung ist deshalb nicht nötig.
  int light = readLight();

  // '#' schaltet um, alle anderen Zeichen und Zeilenenden werden ignoriert
  bool toggle = Serial.read() == '#';

  bool armPressed = digitalRead(ARM_PIN) == LOW;
  bool disarmPressed = digitalRead(DISARM_PIN) == LOW;
  printButtons(armPressed, disarmPressed);

  // Ausschalten hat Vorrang, falls beide Taster gedrückt sind
  if (disarmPressed || (toggle && state != DISARMED)) {
    if (state != DISARMED) {
      setState(DISARMED);
    }
  } else if (state == DISARMED && (toggle || armPressed)) {
    setState(ARMING);
  }

  if (state == ARMING && millis() - stateSince >= ARM_DELAY_MS) {
    setState(ARMED);
  }
  if (state == ARMED && light >= THRESHOLD) {
    setState(ALARM);
  } else if (state == ALARM && light < DARK_THRESHOLD) {
    Serial.println(F("Licht ist aus, ALARM beendet"));
    setState(ARMED);
  }

  updateLeds();
  printLight(light);
}

// Mittelwert über MEASURE_MS
int readLight() {
  unsigned long sum = 0;
  unsigned int count = 0;
  unsigned long start = millis();
  while (millis() - start < MEASURE_MS) {
    sum += analogRead(LIGHT_PIN);
    count++;
  }
  return sum / count;
}

// Meldet jeden Druck einmal, auch wenn der Taster gehalten wird
void printButtons(bool armPressed, bool disarmPressed) {
  if (armPressed && !armWasPressed) {
    Serial.println(F("Taster D2 (an) gedrueckt"));
  }
  if (disarmPressed && !disarmWasPressed) {
    Serial.println(F("Taster D3 (aus) gedrueckt"));
  }
  armWasPressed = armPressed;
  disarmWasPressed = disarmPressed;
}

void setState(State next) {
  state = next;
  stateSince = millis();
  switch (state) {
    case DISARMED: Serial.println(F("Alarm aus")); break;
    case ARMING:   Serial.println(F("Alarm wird eingeschaltet")); break;
    case ARMED:    Serial.println(F("Alarm an")); break;
    case ALARM:    Serial.println(F("ALARM durch Licht ausgeloest")); break;
  }
}

void updateLeds() {
  bool blinkOn = (millis() - stateSince) / BLINK_MS % 2 == 0;
  digitalWrite(GREEN_PIN, state == ARMED || (state == ARMING && blinkOn));
  digitalWrite(RED_PIN, state == ALARM && blinkOn);
}

// Gibt den Lichtwert nur aus, wenn der Alarm an ist
void printLight(int light) {
  if (state != ARMED && state != ALARM) {
    return;
  }
  if (millis() - lastPrint < PRINT_MS) {
    return;
  }
  lastPrint = millis();
  Serial.print(state == ALARM ? F("ALARM durch Licht, ") : F("Alarm an, "));
  Serial.print(F("Licht: "));
  Serial.println(light);
}
