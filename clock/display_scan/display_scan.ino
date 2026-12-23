// Sucht alle 3 Sekunden an D2 bis D9 nach einem TM1637 und schaltet bei einem Treffer alle Segmente ein.
// Kommt ohne Bibliothek aus. Leitungen werden nur auf LOW gezogen, HIGH liefert der Pull-up.

const uint8_t FIRST_PIN = 2;
const uint8_t LAST_PIN = 9;

uint8_t clkPin;
uint8_t dioPin;

void setup() {
  Serial.begin(9600);
}

void loop() {
  scan();
  delay(3000);
}

void scan() {
  uint8_t found = 0;
  for (uint8_t pin = FIRST_PIN; pin < LAST_PIN; pin++) {
    if (probe(pin, pin + 1)) found++;
    if (probe(pin + 1, pin)) found++;
  }
  if (found == 0) Serial.println(F("Kein TM1637 gefunden"));
}

bool probe(uint8_t clk, uint8_t dio) {
  clkPin = clk;
  dioPin = dio;
  release(clkPin);
  release(dioPin);
  // Hängt eine Leitung auf LOW, wäre das ein falsches ACK.
  if (!digitalRead(clkPin) || !digitalRead(dioPin)) {
    Serial.print(digitalRead(clkPin) ? dioPin : clkPin);
    Serial.println(F(": Pin haengt auf LOW"));
    return false;
  }

  start();
  bool ack = writeByte(0x40); // Daten schreiben, Adresse zählt automatisch hoch
  stop();
  if (!ack) return false;

  start();
  ack = writeByte(0xC0); // Ab der ersten Stelle
  for (uint8_t i = 0; i < 4; i++) ack &= writeByte(0xFF);
  stop();
  start();
  ack &= writeByte(0x8F); // Display ein, volle Helligkeit
  stop();
  if (!ack) return false;

  Serial.print(F("Gefunden: CLK an D"));
  Serial.print(clkPin);
  Serial.print(F(", DIO an D"));
  Serial.println(dioPin);
  return true;
}

void pullLow(uint8_t pin) {
  digitalWrite(pin, LOW);
  pinMode(pin, OUTPUT);
  delayMicroseconds(100);
}

void release(uint8_t pin) {
  pinMode(pin, INPUT_PULLUP);
  delayMicroseconds(100);
}

void start() {
  pullLow(dioPin);
  pullLow(clkPin);
}

void stop() {
  pullLow(clkPin);
  pullLow(dioPin);
  release(clkPin);
  release(dioPin);
}

// Liefert true, wenn der TM1637 das Byte bestätigt
bool writeByte(uint8_t value) {
  for (uint8_t i = 0; i < 8; i++) {
    pullLow(clkPin);
    if (value & 1) release(dioPin);
    else pullLow(dioPin);
    release(clkPin);
    value >>= 1;
  }
  pullLow(clkPin);
  release(dioPin);
  release(clkPin);
  bool ack = digitalRead(dioPin) == LOW;
  pullLow(clkPin);
  return ack;
}
