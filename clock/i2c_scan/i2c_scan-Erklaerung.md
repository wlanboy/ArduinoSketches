# i2c_scan: So funktioniert der Code

Der Sketch fragt alle 3 Sekunden jede mögliche Adresse am I2C-Bus ab und gibt die Adressen der Bausteine aus,
die antworten. Ausgabe und Verkabelung beschreibt [i2c_scan.md](i2c_scan.md).

## Was ist I2C?

I2C ist ein Bus, über den der Arduino mit mehreren Bausteinen über nur zwei Leitungen spricht. SDA trägt die
Daten, SCL den Takt. Jeder Baustein am Bus hat eine feste Adresse, eine Zahl zwischen 0x08 und 0x77. Der
Arduino beginnt jede Übertragung mit einer Adresse, und nur der Baustein mit dieser Adresse antwortet. Die
Echtzeituhr DS1307 hat zum Beispiel die Adresse 0x68.

`0x` kennzeichnet eine Zahl im Sechzehnersystem (hexadezimal). 0x68 ist dezimal 104. Adressen gibt man bei
I2C fast immer hexadezimal an, so stehen sie auch in den Datenblättern.

Im Ruhezustand liegen beide Leitungen auf HIGH. Widerstände, sogenannte Pull-ups, ziehen sie dorthin. Wer
sendet, zieht eine Leitung kurz auf LOW.

## Bibliothek

```cpp
#include <Wire.h>
```

`#include` bindet eine Bibliothek ein. Eine Bibliothek ist fertiger Code, den man nutzt, ohne ihn selbst zu
schreiben. `Wire` gehört zum Arduino-System und übernimmt die Übertragung über I2C.

## `setup()` und `loop()`

```cpp
void setup() {
  Serial.begin(9600);
}

void loop() {
  scan();
  delay(3000);
}
```

`setup()` läuft einmal beim Start. `Serial.begin(9600)` startet die serielle Schnittstelle mit 9600 Baud, das
sind 9600 Bit pro Sekunde oder rund 960 Zeichen. Über die USB-Verbindung schickt der Arduino Text an den
seriellen Monitor der IDE. Dort muss dieselbe Geschwindigkeit eingestellt sein.

`loop()` läuft danach immer wieder. Sie ruft die eigene Funktion `scan()` auf und wartet mit `delay(3000)`
drei Sekunden.

## `scan()`: erst die Leitungen prüfen

Hängt eine Leitung dauerhaft auf LOW, etwa durch einen Kurzschluss, würde die Bibliothek `Wire` beim Senden
endlos darauf warten, dass sie frei wird. Der Sketch bliebe hängen. Deshalb prüft `scan()` die Leitungen zuerst
selbst:

```cpp
Wire.end();
pinMode(SDA, INPUT_PULLUP);
pinMode(SCL, INPUT_PULLUP);
delay(5);
bool sdaHigh = digitalRead(SDA);
bool sclHigh = digitalRead(SCL);
```

`Wire.end()` schaltet die I2C-Hardware ab, damit die beiden Pins wieder normale Eingänge sind. `INPUT_PULLUP`
macht den Pin zum Eingang und schaltet einen eingebauten Pull-up-Widerstand ein. Eine freie Leitung liest
dann HIGH. `SDA` und `SCL` sind feste Namen für die Pins, beim Uno und beim Seeeduino Lotus A4 und A5. Nach
5 Millisekunden Wartezeit liest `digitalRead()` beide Pins.

`bool` ist ein Datentyp mit nur zwei Werten: `true` (wahr, hier HIGH) und `false` (falsch, hier LOW).

```cpp
if (!sdaHigh || !sclHigh) {
  if (!sdaHigh) Serial.println(F("SDA haengt auf LOW"));
  if (!sclHigh) Serial.println(F("SCL haengt auf LOW"));
  return;
}
```

`!` kehrt einen Wahrheitswert um, `||` bedeutet „oder“. Liegt also mindestens eine Leitung auf LOW, meldet der
Sketch welche und verlässt die Funktion mit `return`, ohne zu suchen.

`Serial.println()` gibt Text aus und beginnt danach eine neue Zeile. `F("...")` legt den Text im
Programmspeicher (Flash) ab statt im knappen Arbeitsspeicher. Der Uno hat nur 2 KB Arbeitsspeicher, aber 32 KB
Flash.

## `scan()`: alle Adressen abfragen

```cpp
Wire.begin();
uint8_t found = 0;
for (uint8_t address = 0x08; address < 0x78; address++) {
  Wire.beginTransmission(address);
  if (Wire.endTransmission() == 0) {
    ...
    found++;
  }
}
```

`Wire.begin()` schaltet die I2C-Hardware wieder ein. `found` zählt die gefundenen Bausteine. `uint8_t` ist eine
ganze Zahl von 0 bis 255.

Die `for`-Schleife wiederholt ihren Inhalt für jede Adresse von 0x08 bis 0x77. In den runden Klammern stehen
drei Teile: der Startwert, die Bedingung, unter der die Schleife weiterläuft, und was nach jedem Durchlauf
passiert (`address++` erhöht die Adresse um 1). Die Adressen 0x00 bis 0x07 und 0x78 bis 0x7F sind bei I2C für
Sonderzwecke reserviert, deshalb lässt der Sketch sie aus.

Für jede Adresse beginnt `Wire.beginTransmission()` eine Übertragung, die sofort mit `Wire.endTransmission()`
endet, ohne Daten. Die Funktion liefert 0, wenn ein Baustein seine Adresse bestätigt hat. Andere Werte bedeuten,
dass niemand geantwortet hat oder ein Fehler auftrat.

## Ausgabe

```cpp
Serial.print(F("Gefunden: 0x"));
if (address < 0x10) Serial.print('0');
Serial.println(address, HEX);
```

`Serial.print()` gibt Text ohne Zeilenumbruch aus. `Serial.println(address, HEX)` schreibt die Adresse
hexadezimal. Für Adressen unter 0x10 fügt der Sketch vorher eine `0` ein, damit die Ausgabe immer zweistellig
ist, also `0x08` statt `0x8`.

Steht `found` nach der Schleife noch auf 0, gibt der Sketch `Kein I2C-Baustein gefunden` aus.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| I2C | Bus mit zwei Leitungen (SDA, SCL), an dem mehrere Bausteine mit eigener Adresse hängen |
| Pull-up | Widerstand, der eine Leitung auf HIGH zieht, solange niemand sie auf LOW zieht |
| hexadezimal | Zahlen im Sechzehnersystem, geschrieben mit `0x` davor |
| `#include` | bindet eine Bibliothek ein |
| `bool` | Datentyp mit den Werten `true` und `false` |
| `uint8_t` | ganze Zahl von 0 bis 255 |
| `for`-Schleife | wiederholt Code mit einem Zähler |
| `F("...")` | legt einen Text im Flash statt im Arbeitsspeicher ab |
| `return` | beendet eine Funktion sofort |
