# i2x-4lcd-button

Ein Taster zählt mit, und ein 20x4-LCD (I2C, Adresse `0x27`) zeigt je nach Stand einen Namen und die Gesamtzahl
der Tastendrücke.

## Funktionsweise

Jeder Druck erhöht zwei Zähler: einen Gesamtzähler und einen Zyklus-Zähler. Das LCD wird bei jedem Druck
gelöscht und zeigt dann:

| Zyklus-Zähler | Anzeige |
|---|---|
| 1 | nur Gesamtzahl |
| 2 und 3 | „JAKOB“ in Zeile 1 |
| 4 | „ANTON“ in Zeile 2 |
| 5 | „PAPA“ in Zeile 3 |
| 6 | nur Gesamtzahl, danach beginnt der Zyklus von vorn |

Die Gesamtzahl steht immer in Zeile 4. Die Hintergrundbeleuchtung geht beim ersten Tastendruck an. Jeder Druck
erzeugt außerdem die serielle Ausgabe „Button pressed!“ (9600 Baud).

## Verkabelung

| Bauteil | Arduino Uno |
|---|---|
| Taster | D4 |
| LCD-I2C-Adapter VCC | 5V |
| LCD-I2C-Adapter GND | GND |
| LCD-I2C-Adapter SDA | A4 (SDA) |
| LCD-I2C-Adapter SCL | A5 (SCL) |

Der Tastereingang hat keinen internen Pull-up und wertet HIGH als gedrückt. Der Taster liegt deshalb zwischen
5V und D4, ein Pull-down-Widerstand (z. B. 10 kΩ) zieht D4 nach GND. Ein Grove-Button-Modul liefert dieses
Signal bereits.
