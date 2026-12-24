# waether-oled: So funktioniert der Code

Der Sketch liest alle drei Sekunden drei Sensoren aus und schickt Temperatur, Luftfeuchtigkeit, Luftdruck und
Höhe als Text an den PC. Bedienung und Verkabelung beschreibt [waether-oled.md](waether-oled.md).

## Überblick

Jeder Arduino-Sketch hat zwei Pflichtfunktionen. `setup()` läuft einmal nach dem Einschalten oder einem Reset.
`loop()` läuft danach immer wieder. Eine Funktion ist ein benannter Block aus Anweisungen, den andere Stellen
im Programm mit seinem Namen aufrufen.

`setup()` startet die serielle Schnittstelle und die Sensoren. `loop()` wartet drei Sekunden und ruft dann
`readValues()` auf. Diese Funktion liest nacheinander den DHT11, den Thermistor und den BMP085 und gibt die
Werte aus.

Der Sketch war ursprünglich für ein OLED-Display gedacht. Alle Zeilen dafür stehen hinter `//` und sind damit
Kommentare. Der Compiler übergeht sie, das Display bekommt also nichts.

## Bibliotheken und Einstellungen

```cpp
#include "DHT.h"
#include <math.h>
#define DHTTYPE DHT11
#define DHTPIN 2
DHT dht(DHTPIN, DHTTYPE);
```

`#include` bindet eine Bibliothek ein, also fertigen Code für eine bestimmte Aufgabe. `DHT.h` liest den
Sensor DHT11 für Luftfeuchtigkeit und Temperatur. `math.h` liefert mathematische Funktionen, hier den
Logarithmus `log()`.

`#define` gibt einem festen Wert einen Namen. Vor dem Übersetzen ersetzt der Compiler jedes `DHTPIN` durch
`2`. Die letzte Zeile legt das Objekt `dht` an und übergibt Pin und Sensortyp. Ein Objekt fasst Daten und
Funktionen für ein Gerät zusammen.

```cpp
#include <Adafruit_Sensor.h>
#include <Adafruit_BMP085.h>
Adafruit_BMP085 bmp;

#include <Wire.h>
```

Der BMP085 misst Luftdruck und Temperatur. Er hängt am I2C-Bus, den `Wire.h` steuert. I2C ist eine
Verbindung über zwei Leitungen (SDA für Daten, SCL für den Takt), an der mehrere Bausteine mit eigener
Adresse hängen können.

## Globale Variablen

```cpp
float temperature;
int B = 3975;
float resistance;
int analogtemp;
```

Eine Variable ist ein benannter Speicherplatz für einen Wert. Diese hier stehen außerhalb jeder Funktion und
sind deshalb global. `float` ist eine Kommazahl, `int` eine ganze Zahl (auf dem Uno von -32768 bis 32767).
`B` ist eine Kenngröße des Thermistors, die angibt, wie stark sich sein Widerstand mit der Temperatur ändert.
Die anderen drei Variablen nehmen Zwischenergebnisse der Thermistor-Rechnung auf.

## setup()

```cpp
Serial.begin(9600);
Wire.begin();
dht.begin();
bmp.begin();
```

`Serial.begin(9600)` startet die serielle Schnittstelle mit 9600 Baud. Darüber schickt der Arduino Text per
USB an den PC, der serielle Monitor der Arduino IDE zeigt ihn an. `Wire.begin()` startet den I2C-Bus. Danach
starten die beiden Sensoren.

## loop()

```cpp
void loop() {
  delay(3000);
  readValues();
}
```

`delay(3000)` hält das Programm 3000 Millisekunden an, also drei Sekunden. Danach liest der Sketch die
Sensoren.

## readValues()

### Puffer für die Texte

```cpp
float temp_hum_val[2] = {0};
char bufferZeile1[40];
...
char val1[10];
char val2[10];
```

Die Funktion legt lokale Variablen an. Sie gelten nur innerhalb von `readValues()` und entstehen bei jedem
Aufruf neu. `temp_hum_val` ist ein Array mit zwei Kommazahlen. Ein Array ist eine Reihe von Werten gleichen
Typs, die über ihre Position ab 0 angesprochen werden. `{0}` setzt alle Einträge auf 0. Die `char`-Arrays sind
Platz für Texte, jeweils ein Zeichen pro Eintrag.

### DHT11

```cpp
dht.readTempAndHumidity(temp_hum_val);
dtostrf(temp_hum_val[0], 1, 1, val1);
dtostrf(temp_hum_val[1], 1, 1, val2);
sprintf(bufferZeile1, "H: %s T: %s", val1, val2);
Serial.println(bufferZeile1);
```

`dht.readTempAndHumidity()` schreibt die Luftfeuchtigkeit in `temp_hum_val[0]` und die Temperatur in
`temp_hum_val[1]`.

Für die Ausgabe müssen die Kommazahlen zu Text werden. `sprintf` baut normalerweise Texte nach einer Vorlage
zusammen, auf dem Arduino Uno kann es aber keine Kommazahlen. Deshalb wandelt `dtostrf()` jede Zahl zuerst in
Text um. Die Parameter `1, 1` bedeuten mindestens ein Zeichen breit und eine Nachkommastelle. Danach setzt
`sprintf` die beiden Texte an die Stellen der `%s` in der Vorlage. Die Ausgabe sieht etwa so aus:
`H: 45.0 T: 22.0`.

### Thermistor

```cpp
analogtemp = analogRead(0);
resistance = (float)(1023 - analogtemp) * 10000 / analogtemp;
temperature = 1 / (log(resistance / 10000) / B + 1 / 298.15) - 273.15;
```

Ein Thermistor ist ein Widerstand, dessen Wert von der Temperatur abhängt. Auf dem Grove-Modul bildet er mit
einem festen 10-kΩ-Widerstand einen Spannungsteiler. Die Spannung am Analogeingang A0 hängt damit von der
Temperatur ab.

`analogRead(0)` misst diese Spannung und liefert eine Zahl von 0 (0 V) bis 1023 (5 V). Die zweite Zeile
rechnet daraus den Widerstand des Thermistors in Ohm. `(float)` sorgt dafür, dass der Arduino mit Kommazahlen
rechnet und keine Nachkommastellen verliert.

Die dritte Zeile ist die B-Gleichung für Thermistoren. 298,15 Kelvin sind 25 °C, bei dieser Temperatur hat der
Thermistor 10 kΩ. Das Ergebnis der Formel ist eine Temperatur in Kelvin, minus 273,15 ergibt Grad Celsius. Der
Sketch wandelt sie mit `dtostrf` in Text und gibt sie als `T: ...` aus.

### BMP085

```cpp
dtostrf(bmp.readTemperature(), 1, 1, val1);
dtostrf(bmp.readAltitude(), 1, 1, val2);
sprintf(bufferZeile3, "T: %s, Pa: %ld, Alt: %s", val1, (long)bmp.readPressure(), val2);
```

Der BMP085 liefert die Temperatur in °C, den Luftdruck in Pascal und eine daraus berechnete Höhe in Metern.
Die Bibliothek rechnet die Höhe mit dem Normaldruck auf Meereshöhe (101325 Pa), deshalb weicht sie je nach
Wetter von der echten Höhe ab. Der Druck ist eine ganze Zahl. `%ld` in der Vorlage steht für eine lange ganze
Zahl (`long`, 32 Bit), passend dazu wandelt `(long)` den Wert um.

Zum Schluss gibt der Sketch zwei Leerzeilen aus, damit die einzelnen Messungen im seriellen Monitor
voneinander getrennt sind.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| `setup()` / `loop()` | Pflichtfunktionen jedes Sketches, einmal beim Start bzw. immer wieder |
| Variable | benannter Speicherplatz für einen Wert, global oder lokal |
| `int`, `long` | ganze Zahl mit 16 bzw. 32 Bit |
| `float` | Kommazahl |
| `#define` | fester Wert mit Namen |
| Array | Reihe von Werten gleichen Typs, Zugriff über die Position ab 0 |
| `sprintf` / `dtostrf` | Text nach Vorlage bauen / Kommazahl in Text umwandeln |
| `analogRead()` | misst eine Spannung, Ergebnis 0 bis 1023 |
| Thermistor | Widerstand, dessen Wert von der Temperatur abhängt |
| Kommentar | Text hinter `//`, den der Compiler übergeht |
| I2C | Bus mit zwei Leitungen (SDA, SCL) für mehrere Bausteine mit eigener Adresse |
| serielle Schnittstelle | Textverbindung zwischen Arduino und PC über USB |
