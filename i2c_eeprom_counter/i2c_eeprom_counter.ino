// Speicher, der nichts vergisst: Das I2C-EEPROM behält seinen Inhalt auch ohne Strom.
// Der Sketch zählt, wie oft der Arduino gestartet wurde, und merkt sich einen Namen.
// Drück den Reset-Knopf auf dem Board und schau, wie der Zähler wächst.
// Tipp: Einen Namen in den seriellen Monitor schreiben und mit Enter abschicken.
#include <Wire.h>
#include <I2C_eeprom.h>

I2C_eeprom speicher(0x50);

const int ADR_ZAEHLER = 0;  // Adresse 0 und 1: Zähler (zwei Bytes, bis 65535)
const int ADR_NAME = 10;    // ab Adresse 10: der Name, ein Byte je Buchstabe
const int NAME_LAENGE = 20;

void setup() {
  Serial.begin(9600);
  Wire.begin();
  speicher.begin();

  // Zähler lesen: ein ganz leeres EEPROM enthält überall 255.
  // unsigned int, denn ein normales int reicht auf dem Arduino nur bis 32767.
  unsigned int hoch = speicher.readByte(ADR_ZAEHLER);
  unsigned int tief = speicher.readByte(ADR_ZAEHLER + 1);
  unsigned int starts = hoch * 256 + tief;
  if (starts == 65535) starts = 0;
  starts++;
  speicher.writeByte(ADR_ZAEHLER, starts / 256);
  speicher.writeByte(ADR_ZAEHLER + 1, starts % 256);

  Serial.print("Das ist Start Nummer ");
  Serial.println(starts);

  // Name lesen, Buchstabe für Buchstabe bis zur 0 am Ende
  char name[NAME_LAENGE + 1];
  speicher.readBlock(ADR_NAME, (uint8_t *)name, NAME_LAENGE);
  name[NAME_LAENGE] = 0;
  // 255: noch nie beschrieben, 0: gelöscht, z. B. vom Sketch i2c_eeprom
  if ((uint8_t)name[0] == 255 || name[0] == 0) {
    Serial.println("Ich kenne noch keinen Namen. Wie heißt du?");
  } else {
    Serial.print("Hallo ");
    Serial.print(name);
    Serial.println("! Ich habe dich nicht vergessen.");
  }
}

void loop() {
  if (Serial.available()) {
    String text = Serial.readStringUntil('\n');
    text.trim();
    if (text.length() == 0) return;
    if (text.length() > NAME_LAENGE) text = text.substring(0, NAME_LAENGE);

    // Jeden Buchstaben einzeln speichern, dahinter eine 0 als Ende
    for (unsigned int i = 0; i < text.length(); i++) {
      speicher.writeByte(ADR_NAME + i, text[i]);
    }
    speicher.writeByte(ADR_NAME + text.length(), 0);

    Serial.print("Gespeichert: ");
    Serial.println(text);
    Serial.println("Drück jetzt den Reset-Knopf!");
  }
}
