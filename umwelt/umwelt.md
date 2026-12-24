# umwelt

Misst auf Befehl Temperatur, Luftdruck und Luftfeuchtigkeit und gibt die Werte über die serielle Konsole aus.
Eine Messung lässt sich speichern und später wieder anzeigen.

## Befehle

| Zeichen | Wirkung |
|---|---|
| `#` | misst und gibt die Werte aus |
| `+` | misst, speichert die Messung und gibt sie aus. Eine ältere gespeicherte Messung wird überschrieben. |
| `-` | gibt die gespeicherte Messung aus, sie bleibt dabei erhalten |

Andere Zeichen und Zeilenenden ignoriert der Sketch. Ein Befehl wirkt frühestens etwa drei Sekunden nach dem
Start, weil beim Öffnen des seriellen Monitors erst der Bootloader läuft.

Die gespeicherte Messung geht bei einem Reset oder ohne Strom verloren. Auch beim Öffnen des seriellen Monitors
startet der Uno neu, der Monitor muss also zwischen `+` und `-` offen bleiben. Der Feuchtesensor liefert höchstens alle 2 Sekunden einen neuen Wert, bei
schnelleren Abfragen kommt sein letztes Ergebnis noch einmal.

## Ausgabe

Den seriellen Monitor auf 9600 Baud stellen. Eine Messung sieht so aus (Beispielwerte):

```
Temperatur (A0):  21.4 C
BMP180:           21.8 C, 1013.2 hPa
Luftfeuchte (D2): 45.0 %, 22.0 C
```

Bei `+` steht darüber `Gespeichert:`, bei `-` steht dort `Gespeicherte Messung:`. Ist noch nichts gespeichert,
antwortet `-` mit `Nichts gespeichert`.

Der Luftdruck gilt für den Standort und ist nicht auf Meereshöhe umgerechnet. Wetterdienste geben meist den
umgerechneten Wert an, der höher liegt.

Steht in einer Zeile `Fehler`, die Verkabelung dieses Sensors prüfen. Die anderen Sensoren laufen weiter. Der
Temperatursensor meldet nur einen Kurzschluss. Ist A0 offen, zeigt der Sketch einen zufälligen Wert.

## Verkabelung

| Bauteil | Arduino Uno |
|---|---|
| Grove Temperature Sensor, Signal | A0 |
| BMP180 SDA | A4 (SDA) |
| BMP180 SCL | A5 (SCL) |
| DHT11 Daten | D2 |

Mit einem Grove Base Shield kommen die Sensoren von Seeed an die Ports A0 und D2. Alle bekommen GND und VCC vom
Arduino. Das Adafruit-Board mit dem BMP180 wird an `VIN` mit 5 V versorgt, nicht an `3Vo`.

## Anpassen

| Konstante | Bedeutung |
|---|---|
| `DHT_TYPE` | `DHT11` für den blauen Grove-Sensor, `DHT22` für den weißen (Pro) |
| `THERMISTOR_B` | 3975 für Version 1.0 des Temperatursensors, 4250 für 1.1, 4275 für 1.2. Die Version steht auf der Platine. |

## Board

Benötigt werden diese Bibliotheken:

* „Grove Temperature And Humidity Sensor“ von Seeed Studio. Die `DHT.h` von Adafruit passt nicht.
* „Adafruit BMP085 Library“, die auch den BMP180 unterstützt, mit „Adafruit BusIO“
