# umwelt: So funktioniert der Code

Der Sketch misst alle 10 Sekunden Temperatur, Luftdruck und Luftfeuchtigkeit und schickt die Werte an den PC.
Bedienung und Verkabelung beschreibt [umwelt.md](umwelt.md).

## Überblick

Jeder Arduino-Sketch hat zwei Pflichtfunktionen. `setup()` läuft einmal nach dem Einschalten oder einem Reset.
`loop()` ruft der Arduino danach immer wieder auf, so lange er Strom hat. Eine Funktion ist ein benannter Block
aus Befehlen, den andere Stellen im Code über seinen Namen starten.

In diesem Sketch bereitet `setup()` die Sensoren vor und gibt sofort eine erste Messung aus. `loop()` prüft
bei jedem Durchlauf, ob seit der letzten Messung 10 Sekunden vergangen sind. Wenn ja, startet es die nächste
Messung. Die eigentliche Arbeit steckt in vier eigenen Funktionen:

| Funktion | Aufgabe |
|---|---|
| `printValues()` | ruft die drei Messfunktionen nacheinander auf und gibt danach eine Leerzeile aus |
| `printThermistor()` | rechnet den Wert des Temperatursensors an A0 in Grad Celsius um |
| `printBmp()` | liest Temperatur und Luftdruck vom BMP180 |
| `printHumidity()` | liest Luftfeuchtigkeit und Temperatur vom DHT11 |

## Bibliotheken

```cpp
#include <Wire.h>
#include <Adafruit_BMP085.h>
#include "DHT.h"
```

`#include` bindet eine Bibliothek ein. Eine Bibliothek ist fertiger Code, den andere geschrieben haben, damit
nicht jeder Sketch die Ansteuerung eines Bausteins neu programmieren muss.

* `Wire.h` gehört zum Arduino und spricht den I2C-Bus an. I2C ist eine Verbindung über zwei Leitungen (SDA für
  die Daten, SCL für den Takt), an der mehrere Bausteine gleichzeitig hängen können. Jeder Baustein hat eine
  eigene Adresse.
* `Adafruit_BMP085.h` steuert den Luftdrucksensor. Der BMP180 versteht dieselben Befehle wie sein Vorgänger
  BMP085, deshalb passt diese Bibliothek für beide.
* `DHT.h` kommt von Seeed Studio und liest den Feuchtesensor DHT11.

## Einstellungen

```cpp
const uint8_t TEMP_PIN = A0;
const uint8_t DHT_PIN = 2;
const uint8_t DHT_TYPE = DHT11;
const float THERMISTOR_B = 3975;
const unsigned long INTERVAL_MS = 10000;
```

Jede Zeile legt eine Konstante an. Eine Konstante ist ein Wert mit Namen, der sich während des Programms nicht
ändert. Das Wort `const` sorgt dafür, dass der Compiler eine versehentliche Änderung als Fehler meldet. Vor dem
Namen steht der Datentyp, er legt fest, welche Werte hineinpassen:

| Datentyp | Inhalt |
|---|---|
| `uint8_t` | ganze Zahl von 0 bis 255 (1 Byte) |
| `float` | Kommazahl |
| `unsigned long` | ganze Zahl von 0 bis etwa 4,29 Milliarden (4 Byte), ohne Vorzeichen |

`A0` ist der Name des Analogeingangs 0, `2` steht für den Digitalpin D2. `THERMISTOR_B` ist eine Kenngröße des
Temperaturfühlers, die von der Version des Grove-Moduls abhängt. `INTERVAL_MS` ist der Abstand zwischen zwei
Messungen in Millisekunden, 10000 ms sind 10 Sekunden.

## Globale Variablen

```cpp
DHT dht(DHT_PIN, DHT_TYPE);
Adafruit_BMP085 bmp;
unsigned long lastRead = 0;
```

Variablen außerhalb jeder Funktion heißen global, alle Funktionen des Sketches können sie lesen und ändern.

`dht` und `bmp` sind Objekte. Ein Objekt bündelt die Daten und Befehle für einen Baustein. `dht` bekommt beim
Anlegen den Pin und den Sensortyp mit. Später ruft der Code seine Befehle mit einem Punkt auf, zum Beispiel
`dht.begin()`.

`lastRead` speichert, wann die letzte Messung stattfand.

## setup()

```cpp
void setup() {
  Serial.begin(9600);
  Wire.begin();
  dht.begin();
  delay(1000);
  lastRead = millis();
  printValues();
}
```

`Serial.begin(9600)` startet die serielle Schnittstelle. Über sie schickt der Arduino Text per USB an den PC,
wo ihn der serielle Monitor der Arduino IDE anzeigt. 9600 ist die Geschwindigkeit in Baud (Bit pro Sekunde),
Arduino und Monitor müssen denselben Wert benutzen.

`Wire.begin()` startet den I2C-Bus, `dht.begin()` bereitet den Feuchtesensor vor. `delay(1000)` hält das
Programm eine Sekunde an, weil der DHT11 nach dem Einschalten so lange braucht, bis er Werte liefert.

`millis()` gibt die Zeit in Millisekunden seit dem Start des Arduino zurück. Der Sketch merkt sich diesen
Zeitpunkt in `lastRead` und gibt gleich die erste Messung aus.

## loop() und die Zeitsteuerung

```cpp
void loop() {
  if (millis() - lastRead >= INTERVAL_MS) {
    lastRead += INTERVAL_MS;
    printValues();
  }
}
```

Die einfachste Lösung wäre `delay(10000)` am Ende von `loop()`. Während eines `delay()` kann der Arduino aber
nichts anderes tun. Der Sketch rechnet deshalb aus, wie viel Zeit seit `lastRead` vergangen ist. Erst wenn es
mindestens `INTERVAL_MS` sind, misst er. Alle anderen Durchläufe von `loop()` enden sofort.

Zwei Details sind wichtig:

* `lastRead += INTERVAL_MS` zählt zum alten Zeitpunkt genau 10 Sekunden dazu, statt `millis()` neu zu lesen.
  Dauert eine Messung etwas länger, verschiebt sich der Takt dadurch nicht.
* `millis()` springt nach etwa 49,7 Tagen wieder auf 0, weil `unsigned long` nicht mehr Werte fasst. Die
  Subtraktion `millis() - lastRead` liefert auch über diesen Sprung hinweg die richtige Differenz, weil
  vorzeichenlose Zahlen beim Rechnen genauso umlaufen.

## printThermistor()

```cpp
int raw = analogRead(TEMP_PIN);
if (raw <= 0 || raw >= 1023) {
  Serial.println(F("Fehler"));
  return;
}
```

`analogRead()` misst die Spannung an A0 und liefert eine Zahl von 0 (0 V) bis 1023 (5 V). Sie landet in der
Variablen `raw` vom Typ `int`, einer ganzen Zahl mit Vorzeichen. Der Grove-Temperatursensor enthält einen
Thermistor, einen Widerstand, der sich mit der Temperatur ändert. Damit ändert sich auch die Spannung an A0.

Bei 0 oder 1023 liegt ein Kurzschluss vor, und die folgende Formel würde durch null teilen. Der Sketch gibt
dann `Fehler` aus und verlässt die Funktion mit `return` vorzeitig. Das Zeichen `||` bedeutet „oder“.

`F("...")` legt den Text im Programmspeicher (Flash) ab statt im knappen Arbeitsspeicher (RAM). Der Arduino Uno
hat nur 2 KB RAM, deshalb lohnt sich das bei festen Texten.

```cpp
float ratio = 1023.0 / raw - 1.0;
float celsius = 1.0 / (log(ratio) / THERMISTOR_B + 1.0 / 298.15) - 273.15;
```

`ratio` ist das Verhältnis des aktuellen Widerstands zum Widerstand bei 25 °C. Die zweite Zeile ist die
sogenannte B-Gleichung für Thermistoren. Sie rechnet in Kelvin (25 °C sind 298,15 K), am Ende zieht der Code
273,15 ab und erhält Grad Celsius. `log()` ist der natürliche Logarithmus. `Serial.print(celsius, 1)` gibt den
Wert mit einer Nachkommastelle aus.

## printBmp()

```cpp
if (!bmp.begin()) {
  Serial.println(F("Fehler"));
  return;
}
Serial.print(bmp.readTemperature(), 1);
Serial.print(bmp.readPressure() / 100.0, 1);
```

`bmp.begin()` sucht den Sensor am I2C-Bus und liefert `true` oder `false` zurück. Das `!` dreht den Wert um,
die Bedingung ist also erfüllt, wenn der Sensor fehlt. Der Sketch ruft `begin()` vor jeder Messung auf, weil
die Lesebefehle selbst keinen Fehler melden. So erkennt er einen abgezogenen Sensor und findet ihn auch wieder,
wenn er neu eingesteckt wird.

`readPressure()` liefert den Luftdruck in Pascal. Geteilt durch 100 ergibt das Hektopascal (hPa), die übliche
Einheit im Wetterbericht.

## printHumidity()

```cpp
float values[2];
if (dht.readTempAndHumidity(values) != 0) {
  Serial.println(F("Fehler"));
  return;
}
```

`float values[2]` legt ein Array an, eine Reihe von zwei Kommazahlen unter einem Namen. Die Plätze haben die
Nummern 0 und 1. `readTempAndHumidity()` schreibt die Luftfeuchte in `values[0]` und die Temperatur in
`values[1]`. Gibt die Funktion etwas anderes als 0 zurück, hat das Lesen nicht funktioniert. `!=` heißt
„ungleich“.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| Analogeingang | Pin, der eine Spannung als Zahl von 0 bis 1023 misst |
| Array | mehrere Werte gleichen Typs unter einem Namen, angesprochen über eine Nummer ab 0 |
| Baud | Übertragungsgeschwindigkeit der seriellen Schnittstelle |
| Bibliothek | fertiger Code für einen Baustein oder eine Aufgabe, eingebunden mit `#include` |
| `const` | Kennzeichen für einen Wert, der sich nicht ändert |
| `F("...")` | legt einen festen Text im Flash statt im RAM ab |
| Funktion | benannter Block aus Befehlen, der über seinen Namen aufgerufen wird |
| globale Variable | Variable außerhalb jeder Funktion, überall im Sketch sichtbar |
| I2C | Bus mit zwei Leitungen (SDA, SCL) für mehrere Bausteine mit eigener Adresse |
| `millis()` | Millisekunden seit dem Start, Grundlage für Zeitsteuerung ohne `delay()` |
| Objekt | bündelt Daten und Befehle für einen Baustein, Aufruf mit Punkt, z. B. `bmp.begin()` |
| serielle Schnittstelle | Textverbindung zwischen Arduino und PC über USB |
