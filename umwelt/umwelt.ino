#include <Wire.h>
#include <Adafruit_BMP085.h>
#include "DHT.h"

const uint8_t TEMP_PIN = A0;
const uint8_t DHT_PIN = 2;
const uint8_t DHT_TYPE = DHT11; // DHT22 für den weißen Grove-Sensor (Pro)

// B-Wert des Thermistors: 3975 für Modulversion 1.0, 4250 für 1.1, 4275 für 1.2
const float THERMISTOR_B = 3975;

const unsigned long INTERVAL_MS = 10000;

DHT dht(DHT_PIN, DHT_TYPE);
Adafruit_BMP085 bmp; // Gilt auch für den BMP180
unsigned long lastRead = 0;

void setup() {
  Serial.begin(9600);
  Wire.begin();
  dht.begin();
  delay(1000); // Der DHT braucht nach dem Einschalten eine Sekunde
  lastRead = millis();
  printValues();
}

void loop() {
  if (millis() - lastRead >= INTERVAL_MS) {
    lastRead += INTERVAL_MS;
    printValues();
  }
}

void printValues() {
  printThermistor();
  printBmp();
  printHumidity();
  Serial.println();
}

void printThermistor() {
  Serial.print(F("Temperatur (A0):  "));
  int raw = analogRead(TEMP_PIN);
  // An den Grenzen ist die Formel nicht definiert, dort liegt ein Kurzschluss vor
  if (raw <= 0 || raw >= 1023) {
    Serial.println(F("Fehler"));
    return;
  }
  // Verhältnis zum Widerstand bei 25 °C (298,15 K)
  float ratio = 1023.0 / raw - 1.0;
  float celsius = 1.0 / (log(ratio) / THERMISTOR_B + 1.0 / 298.15) - 273.15;
  Serial.print(celsius, 1);
  Serial.println(F(" C"));
}

void printBmp() {
  Serial.print(F("BMP180:           "));
  // Die Lesefunktionen melden keine Fehler. begin() prüft den Sensor jedes Mal neu,
  // so wird er auch nach einem Wackelkontakt wieder erkannt.
  if (!bmp.begin()) {
    Serial.println(F("Fehler"));
    return;
  }
  Serial.print(bmp.readTemperature(), 1);
  Serial.print(F(" C, "));
  Serial.print(bmp.readPressure() / 100.0, 1);
  Serial.println(F(" hPa"));
}

void printHumidity() {
  Serial.print(F("Luftfeuchte (D2): "));
  float values[2]; // Feuchte in %, Temperatur in °C
  if (dht.readTempAndHumidity(values) != 0) {
    Serial.println(F("Fehler"));
    return;
  }
  Serial.print(values[0], 1);
  Serial.print(F(" %, "));
  Serial.print(values[1], 1);
  Serial.println(F(" C"));
}
