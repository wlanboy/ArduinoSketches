# i2c_eeprom_counter: So funktioniert der Code

Der Sketch zählt die Starts des Arduino und merkt sich einen Namen in einem externen EEPROM. Verkabelung und
Bedienung beschreibt [i2c_eeprom_counter.md](i2c_eeprom_counter.md).

## Überblick

Variablen im Arduino gehen bei einem Reset verloren. Ein EEPROM ist ein Speicherchip, der seinen Inhalt auch
ohne Strom behält. Jedes Byte darin hat eine Adresse, ab 0 gezählt, und enthält eine Zahl von 0 bis 255.

`setup()` erhöht beim Start den Zähler und gibt den Namen aus. `loop()` wartet auf einen
neuen Namen aus dem seriellen Monitor.

## Bibliotheken und Konstanten

```cpp
#include <Wire.h>
#include <I2C_eeprom.h>

I2C_eeprom speicher(0x50);
```

`Wire.h` steuert den I2C-Bus. Das ist eine Verbindung über zwei Leitungen (SDA für Daten, SCL für den Takt),
an der mehrere Bausteine hängen können. `I2C_eeprom.h` kennt die Befehle des EEPROMs. Das Objekt `speicher`
spricht den Baustein an der Adresse `0x50` an.

`ADR_ZAEHLER` und `ADR_NAME` legen fest, wo im EEPROM der Zähler und der Name liegen. `NAME_LAENGE` begrenzt
den Namen auf 20 Zeichen.

## Der Zähler

Ein Byte reicht nur bis 255. Der Zähler belegt deshalb zwei Bytes, das höherwertige zuerst:

```cpp
unsigned int hoch = speicher.readByte(ADR_ZAEHLER);
unsigned int tief = speicher.readByte(ADR_ZAEHLER + 1);
unsigned int starts = hoch * 256 + tief;
```

Bei 3 Starts steht in den beiden Bytes 0 und 3, bei 300 Starts 1 und 44, denn 1 × 256 + 44 ergibt 300.

Die Variablen sind `unsigned int`, ganze Zahlen von 0 bis 65535. Mit einem normalen `int` ginge die Rechnung
schief: Es reicht auf dem Arduino Uno nur bis 32767, und schon 255 × 256 ist größer.

Ein neues EEPROM enthält in jedem Byte 255. Die beiden Bytes ergeben dann 65535, und der Sketch fängt bei 0
an. Nach `starts++` ist der Zähler um eins größer. Zum Zurückschreiben zerlegt der Sketch ihn wieder:
`starts / 256` ist das höherwertige Byte, `starts % 256` der Rest, also das niederwertige.

## Den Namen lesen

```cpp
char name[NAME_LAENGE + 1];
speicher.readBlock(ADR_NAME, (uint8_t *)name, NAME_LAENGE);
name[NAME_LAENGE] = 0;
```

`name` ist ein Feld aus 21 Zeichen. `readBlock()` liest 20 Bytes ab Adresse 10 auf einmal hinein.
`(uint8_t *)` sagt dem Compiler, dass er die Zeichen als Bytes behandeln soll, so erwartet es die Bibliothek.
Ein Text endet in C mit einer 0. Das letzte Zeichen setzt der Sketch deshalb auf 0, damit der Text auch dann
ein Ende hat, wenn im EEPROM keine 0 steht.

Steht am Anfang 255 oder 0, kennt der Sketch noch keinen Namen. 255 heißt, das EEPROM wurde nie beschrieben.
0 heißt, ein anderer Sketch hat den Bereich gelöscht.

## Einen neuen Namen speichern

```cpp
String text = Serial.readStringUntil('\n');
text.trim();
```

`readStringUntil('\n')` liest vom seriellen Monitor bis zum Zeilenende. `trim()` entfernt Leerzeichen und das
Zeichen für den Zeilenumbruch am Anfang und am Ende. Ein leerer Text wird ignoriert, ein zu langer abgeschnitten.

```cpp
for (unsigned int i = 0; i < text.length(); i++) {
  speicher.writeByte(ADR_NAME + i, text[i]);
}
speicher.writeByte(ADR_NAME + text.length(), 0);
```

Die Schleife schreibt jedes Zeichen in ein eigenes Byte, dahinter kommt die 0 als Ende. Nach einem Reset grüßt
der Sketch mit diesem Namen.

Ein EEPROM verträgt nicht beliebig viele Schreibvorgänge, beim 24LC256 sind es laut Hersteller über eine
Million pro Byte. Zwei Bytes pro Start und ein paar Bytes pro Name sind dafür unbedeutend.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| EEPROM | Speicher, der seinen Inhalt ohne Strom behält |
| I2C | Bus mit zwei Leitungen, an dem Bausteine über ihre Adresse angesprochen werden |
| `unsigned int` | ganze Zahl ohne Vorzeichen, von 0 bis 65535 |
| `char name[21]` | Feld aus 21 Zeichen |
| `String` | Arduino-Datentyp für Text, der sich verändern lässt |
| `%` | Rest einer ganzzahligen Division |
