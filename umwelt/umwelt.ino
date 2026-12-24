#include <Wire.h>
#include <Adafruit_BMP085.h>
#include "DHT.h"

const uint8_t TEMP_PIN = A0;
const uint8_t DHT_PIN = 2;
const uint8_t DHT_TYPE = DHT11; // DHT22 für den weißen Grove-Sensor (Pro)

// B-Wert des Thermistors: 3975 für Modulversion 1.0, 4250 für 1.1, 4275 für 1.2
const float THERMISTOR_B = 3975;

// Der DHT liefert höchstens alle 2 Sekunden einen neuen Wert
const unsigned long DHT_PAUSE_MS = 2000;

// Eine komplette Messung. NAN steht für einen Fehler des Sensors.
struct Measurement {
  float thermistorTemp; // °C
  float bmpTemp;        // °C
  float pressure;       // hPa
  float humidity;       // %
  float dhtTemp;        // °C
};

DHT dht(DHT_PIN, DHT_TYPE);
Adafruit_BMP085 bmp; // Gilt auch für den BMP180
float dhtValues[2];  // Feuchte in %, Temperatur in °C
unsigned long lastDhtRead = 0;
Measurement saved; // geht bei einem Reset verloren
bool hasSaved = false;

void setup() {
  Serial.begin(9600);
  Wire.begin();
  dht.begin();
  delay(1000); // Der DHT braucht nach dem Einschalten eine Sekunde
}

void loop() {
  // Alle anderen Zeichen, auch Zeilenenden, werden ignoriert
  switch (Serial.read()) {
    case '#':
      printMeasurement(measure());
      break;
    case '+':
      saveMeasurement();
      break;
    case '-':
      printSaved();
      break;
  }
}

void saveMeasurement() {
  saved = measure();
  hasSaved = true;
  Serial.println(F("Gespeichert:"));
  printMeasurement(saved);
}

void printSaved() {
  if (!hasSaved) {
    Serial.println(F("Nichts gespeichert"));
    Serial.println();
    return;
  }
  Serial.println(F("Gespeicherte Messung:"));
  printMeasurement(saved);
}

Measurement measure() {
  Measurement m;
  m.thermistorTemp = readThermistor();
  readBmp(m);
  readDht(m);
  return m;
}

float readThermistor() {
  int raw = analogRead(TEMP_PIN);
  // An den Grenzen ist die Formel nicht definiert, dort liegt ein Kurzschluss vor
  if (raw <= 0 || raw >= 1023) {
    return NAN;
  }
  // Verhältnis zum Widerstand bei 25 °C (298,15 K)
  float ratio = 1023.0 / raw - 1.0;
  return 1.0 / (log(ratio) / THERMISTOR_B + 1.0 / 298.15) - 273.15;
}

void readBmp(Measurement &m) {
  // Die Lesefunktionen melden keine Fehler. begin() prüft den Sensor jedes Mal neu,
  // so wird er auch nach einem Wackelkontakt wieder erkannt.
  if (!bmp.begin()) {
    m.bmpTemp = NAN;
    m.pressure = NAN;
    return;
  }
  m.bmpTemp = bmp.readTemperature();
  m.pressure = bmp.readPressure() / 100.0;
}

void readDht(Measurement &m) {
  // Fragt man nach einem Lesefehler zu früh erneut, meldet die Bibliothek Erfolg mit
  // falschen Werten. Bis die Pause um ist, gilt deshalb das letzte Ergebnis.
  if (lastDhtRead == 0 || millis() - lastDhtRead >= DHT_PAUSE_MS) {
    if (dht.readTempAndHumidity(dhtValues) != 0) {
      dhtValues[0] = NAN;
      dhtValues[1] = NAN;
    }
    lastDhtRead = millis();
  }
  m.humidity = dhtValues[0];
  m.dhtTemp = dhtValues[1];
}

void printMeasurement(const Measurement &m) {
  Serial.print(F("Temperatur (A0):  "));
  printPart(m.thermistorTemp, F(" C\n"));

  Serial.print(F("BMP180:           "));
  if (printPart(m.bmpTemp, F(" C, "))) {
    printPart(m.pressure, F(" hPa\n"));
  }

  Serial.print(F("Luftfeuchte (D2): "));
  if (printPart(m.humidity, F(" %, "))) {
    printPart(m.dhtTemp, F(" C\n"));
  }
  Serial.println();
}

// Gibt den Wert mit Einheit aus. Bei einem Fehler endet die Zeile und das Ergebnis ist false.
bool printPart(float value, const __FlashStringHelper *unit) {
  if (isnan(value)) {
    Serial.println(F("Fehler"));
    return false;
  }
  Serial.print(value, 1);
  Serial.print(unit);
  return true;
}
