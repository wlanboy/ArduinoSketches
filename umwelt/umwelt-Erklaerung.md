# umwelt: So funktioniert der Code

Der Sketch misst Temperatur, Luftdruck und Luftfeuchtigkeit, sobald der PC ein `#` schickt. Mit `+` speichert er
eine Messung, mit `-` gibt er sie wieder aus.
Bedienung und Verkabelung beschreibt [umwelt.md](umwelt.md).

## Überblick

Jeder Arduino-Sketch hat zwei Pflichtfunktionen. `setup()` läuft einmal nach dem Einschalten oder einem Reset.
`loop()` ruft der Arduino danach immer wieder auf, so lange er Strom hat. Eine Funktion ist ein benannter Block
aus Befehlen, den andere Stellen im Code über seinen Namen starten.

In diesem Sketch bereitet `setup()` die Sensoren vor. `loop()` prüft bei jedem Durchlauf, ob ein Befehl vom PC
angekommen ist, und ruft die passende Funktion auf:

| Funktion | Aufgabe |
|---|---|
| `measure()` | fragt alle Sensoren ab und gibt eine komplette Messung zurück |
| `readThermistor()` | rechnet den Wert des Temperatursensors an A0 in Grad Celsius um |
| `readBmp()` | liest Temperatur und Luftdruck vom BMP180 |
| `readDht()` | liest Luftfeuchtigkeit und Temperatur vom DHT11 |
| `saveMeasurement()` | misst und merkt sich die Messung |
| `printSaved()` | gibt die gespeicherte Messung aus |
| `printMeasurement()` | gibt eine Messung als Text aus |
| `printPart()` | gibt einen einzelnen Wert mit Einheit aus oder `Fehler` |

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
const unsigned long DHT_PAUSE_MS = 2000;
```

Jede Zeile legt eine Konstante an. Eine Konstante ist ein Wert mit Namen, der sich während des Programms nicht
ändert. Das Wort `const` sorgt dafür, dass der Compiler eine versehentliche Änderung als Fehler meldet. Vor dem
Namen steht der Datentyp, er legt fest, welche Werte hineinpassen:

| Datentyp | Inhalt |
|---|---|
| `uint8_t` | ganze Zahl von 0 bis 255 (1 Byte) |
| `int` | ganze Zahl von -32768 bis 32767 (2 Byte) |
| `float` | Kommazahl |
| `unsigned long` | ganze Zahl von 0 bis etwa 4,29 Milliarden (4 Byte), ohne Vorzeichen |

`A0` ist der Name des Analogeingangs 0, `2` steht für den Digitalpin D2. `THERMISTOR_B` ist eine Kenngröße des
Temperaturfühlers, die von der Version des Grove-Moduls abhängt. `DHT_PAUSE_MS` ist der Mindestabstand zwischen
zwei Abfragen des Feuchtesensors in Millisekunden.

## Die Messung als struct

```cpp
struct Measurement {
  float thermistorTemp;
  float bmpTemp;
  float pressure;
  float humidity;
  float dhtTemp;
};
```

Ein `struct` fasst mehrere Werte zu einem eigenen Datentyp zusammen. So kann der Sketch eine ganze Messung auf
einmal zurückgeben, speichern und ausgeben. Auf die Einzelwerte greift er mit einem Punkt zu, zum Beispiel
`m.pressure`. Hat ein Sensor nicht geantwortet, steht an seiner Stelle `NAN` („not a number“, keine Zahl).

## Globale Variablen

```cpp
DHT dht(DHT_PIN, DHT_TYPE);
Adafruit_BMP085 bmp;
float dhtValues[2];
unsigned long lastDhtRead = 0;
Measurement saved;
bool hasSaved = false;
```

Variablen außerhalb jeder Funktion heißen global, alle Funktionen des Sketches können sie lesen und ändern.

`dht` und `bmp` sind Objekte. Ein Objekt bündelt die Daten und Befehle für einen Baustein. `dht` bekommt beim
Anlegen den Pin und den Sensortyp mit. Später ruft der Code seine Befehle mit einem Punkt auf, zum Beispiel
`dht.begin()`.

`float dhtValues[2]` legt ein Array an, eine Reihe von zwei Kommazahlen unter einem Namen. Die Plätze haben die
Nummern 0 und 1. Hier steht das letzte Ergebnis des Feuchtesensors, `lastDhtRead` merkt sich den Zeitpunkt dazu.

`saved` nimmt die gespeicherte Messung auf. `hasSaved` hat den Datentyp `bool`, der nur `true` (wahr) oder
`false` (falsch) kennt, und sagt, ob schon etwas gespeichert ist. Beide liegen im Arbeitsspeicher und gehen bei
einem Reset verloren.

## setup()

```cpp
void setup() {
  Serial.begin(9600);
  Wire.begin();
  dht.begin();
  delay(1000);
}
```

`Serial.begin(9600)` startet die serielle Schnittstelle. Über sie schickt der Arduino Text per USB an den PC,
wo ihn der serielle Monitor der Arduino IDE anzeigt. 9600 ist die Geschwindigkeit in Baud (Bit pro Sekunde),
Arduino und Monitor müssen denselben Wert benutzen.

`Wire.begin()` startet den I2C-Bus, `dht.begin()` bereitet den Feuchtesensor vor. `delay(1000)` hält das
Programm eine Sekunde an, weil der DHT11 nach dem Einschalten so lange braucht, bis er Werte liefert.

## loop() und die Befehle

```cpp
void loop() {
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
```

`Serial.read()` holt das nächste Zeichen, das der PC geschickt hat. Ist keines da, liefert es -1. `switch`
vergleicht das Ergebnis mit den Werten hinter `case` und springt zur passenden Stelle, `break` beendet den Fall.
Passt keiner, passiert nichts. Deshalb stören auch die Zeilenenden nicht, die der serielle Monitor mitschickt.

Kommen während einer Messung weitere Befehle an, sammelt der Arduino sie in einem Puffer (64 Byte) und
arbeitet sie danach ab.

## saveMeasurement() und printSaved()

```cpp
saved = measure();
hasSaved = true;
```

`saveMeasurement()` legt eine neue Messung in `saved` ab und überschreibt damit die alte. `hasSaved` hält fest,
dass es jetzt eine gespeicherte Messung gibt.

`printSaved()` prüft zuerst `hasSaved`. Ist der Wert `false`, meldet der Sketch `Nichts gespeichert`. Sonst gibt
er `saved` aus. Die Variable bleibt dabei unverändert, `-` funktioniert also beliebig oft.

## readThermistor()

```cpp
int raw = analogRead(TEMP_PIN);
if (raw <= 0 || raw >= 1023) {
  return NAN;
}
```

`analogRead()` misst die Spannung an A0 und liefert eine Zahl von 0 (0 V) bis 1023 (5 V). Sie landet in der
Variablen `raw`. Der Grove-Temperatursensor enthält einen Thermistor, einen Widerstand, der sich mit der
Temperatur ändert. Damit ändert sich auch die Spannung an A0.

Bei 0 oder 1023 liegt ein Kurzschluss vor, und die folgende Formel würde kein brauchbares Ergebnis liefern. Die
Funktion gibt dann mit `return` vorzeitig `NAN` zurück. Das Zeichen `||` bedeutet „oder“.

```cpp
float ratio = 1023.0 / raw - 1.0;
return 1.0 / (log(ratio) / THERMISTOR_B + 1.0 / 298.15) - 273.15;
```

`ratio` ist das Verhältnis des aktuellen Widerstands zum Widerstand bei 25 °C. Die zweite Zeile ist die
sogenannte B-Gleichung für Thermistoren. Sie rechnet in Kelvin (25 °C sind 298,15 K), am Ende zieht der Code
273,15 ab und erhält Grad Celsius. `log()` ist der natürliche Logarithmus.

## readBmp()

```cpp
void readBmp(Measurement &m) {
  if (!bmp.begin()) {
    m.bmpTemp = NAN;
    m.pressure = NAN;
    return;
  }
  m.bmpTemp = bmp.readTemperature();
  m.pressure = bmp.readPressure() / 100.0;
}
```

Das `&` vor `m` bedeutet, dass die Funktion mit der Messung des Aufrufers arbeitet und nicht mit einer Kopie. So
kann sie zwei Werte auf einmal eintragen.

`bmp.begin()` sucht den Sensor am I2C-Bus und liefert `true` oder `false` zurück. Das `!` dreht den Wert um,
die Bedingung ist also erfüllt, wenn der Sensor fehlt. Der Sketch ruft `begin()` vor jeder Messung auf, weil
die Lesebefehle selbst keinen Fehler melden. So erkennt er einen abgezogenen Sensor und findet ihn auch wieder,
wenn er neu eingesteckt wird.

`readPressure()` liefert den Luftdruck in Pascal. Geteilt durch 100 ergibt das Hektopascal (hPa), die übliche
Einheit im Wetterbericht.

## readDht()

```cpp
if (lastDhtRead == 0 || millis() - lastDhtRead >= DHT_PAUSE_MS) {
  if (dht.readTempAndHumidity(dhtValues) != 0) {
    dhtValues[0] = NAN;
    dhtValues[1] = NAN;
  }
  lastDhtRead = millis();
}
m.humidity = dhtValues[0];
m.dhtTemp = dhtValues[1];
```

`readTempAndHumidity()` schreibt die Luftfeuchte in `dhtValues[0]` und die Temperatur in `dhtValues[1]`. Gibt die
Funktion etwas anderes als 0 zurück, hat das Lesen nicht funktioniert. `!=` heißt „ungleich“.

Der DHT11 braucht zwischen zwei Messungen eine Pause. Fragt man nach einem Lesefehler zu früh erneut, meldet die
Bibliothek Erfolg und liefert falsche Werte. `millis()` gibt die Zeit in Millisekunden seit dem Start zurück. Der
Sketch rechnet damit aus, wie lange die letzte Abfrage her ist. Sind es weniger als 2 Sekunden, verwendet er das
letzte Ergebnis noch einmal.

## printMeasurement() und printPart()

`printMeasurement()` gibt pro Sensor eine Zeile aus und danach eine Leerzeile. Für jeden Wert ruft es
`printPart()` auf:

```cpp
if (isnan(value)) {
  Serial.println(F("Fehler"));
  return false;
}
Serial.print(value, 1);
Serial.print(unit);
return true;
```

`isnan()` prüft, ob der Wert `NAN` ist. Sonst erscheint er mit einer Nachkommastelle und seiner Einheit. Am
Rückgabewert erkennt `printMeasurement()`, ob es den zweiten Wert des Sensors noch ausgeben soll.

`F("...")` legt den Text im Programmspeicher (Flash) ab statt im knappen Arbeitsspeicher (RAM). Der Arduino Uno
hat nur 2 KB RAM, deshalb lohnt sich das bei festen Texten. `const __FlashStringHelper *` ist der Datentyp für
solche Texte. Das `\n` darin steht für einen Zeilenumbruch.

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
| `NAN` | besonderer `float`-Wert für „keine Zahl“, hier das Zeichen für einen Sensorfehler |
| Objekt | bündelt Daten und Befehle für einen Baustein, Aufruf mit Punkt, z. B. `bmp.begin()` |
| serielle Schnittstelle | Textverbindung zwischen Arduino und PC über USB |
| `struct` | eigener Datentyp, der mehrere Werte zusammenfasst |
