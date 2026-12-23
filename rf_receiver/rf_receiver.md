# rf_receiver

Empfänger für Textnachrichten über ein 433-MHz-Funkmodul. Das Gegenstück ist [rf_sender](../rf_sender/rf_sender.md).

## Funktionsweise

Der Sketch empfängt mit der Bibliothek VirtualWire bei 2000 Bit/s. Jede Nachricht mit gültiger Prüfsumme
schreibt er in die nächste Zeile eines 20x4-LCD (I2C, Adresse `0x27`) und gibt sie zusätzlich seriell mit
9600 Baud aus. Nach Zeile 4 beginnt er wieder bei Zeile 1, ohne das LCD zu löschen.

## Verkabelung

| Bauteil | Arduino Uno |
|---|---|
| 433-MHz-Empfänger DATA | D2 |
| 433-MHz-Empfänger VCC | 5V |
| 433-MHz-Empfänger GND | GND |
| LCD-I2C-Adapter VCC | 5V |
| LCD-I2C-Adapter GND | GND |
| LCD-I2C-Adapter SDA | A4 (SDA) |
| LCD-I2C-Adapter SCL | A5 (SCL) |

Ein Draht von etwa 17 cm Länge am Antennenanschluss des Empfängers verbessert die Reichweite.
