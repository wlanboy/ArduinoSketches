#include <Wire.h>

// Listet alle 3 Sekunden die Adressen aller Bausteine am I2C-Bus auf. Der DS1307 hat 0x68.

void setup() {
  Serial.begin(9600);
}

void loop() {
  scan();
  delay(3000);
}

void scan() {
  // Hängt eine Leitung auf LOW, würde Wire endlos warten. Deshalb vorher prüfen.
  Wire.end();
  pinMode(SDA, INPUT_PULLUP);
  pinMode(SCL, INPUT_PULLUP);
  delay(5);
  bool sdaHigh = digitalRead(SDA);
  bool sclHigh = digitalRead(SCL);
  if (!sdaHigh || !sclHigh) {
    if (!sdaHigh) Serial.println(F("SDA haengt auf LOW"));
    if (!sclHigh) Serial.println(F("SCL haengt auf LOW"));
    return;
  }

  Wire.begin();
  uint8_t found = 0;
  for (uint8_t address = 0x08; address < 0x78; address++) {
    Wire.beginTransmission(address);
    if (Wire.endTransmission() == 0) {
      Serial.print(F("Gefunden: 0x"));
      if (address < 0x10) Serial.print('0');
      Serial.println(address, HEX);
      found++;
    }
  }
  if (found == 0) Serial.println(F("Kein I2C-Baustein gefunden"));
}
