# led-matrix-duo

Der Sketch steuert abwechselnd eine große Adafruit-HT1632-Matrix (16x24) und eine 8x8-Matrix mit Adafruit
LED Backpack (I2C, Adresse `0x70`) an.

## Funktionsweise

Beim Start füllt der Sketch die HT1632-Matrix eine halbe Sekunde lang komplett und löscht sie wieder. Danach
läuft in einer Schleife:

1. Die große Matrix zeigt drei Sekunden „JAKOB“, dann drei Sekunden „ANTON“.
2. Die große Matrix füllt sich Zeile für Zeile und leert sich danach wieder Zeile für Zeile.
3. Die 8x8-Matrix zeigt zwei Sekunden einen Smiley.
4. Die 8x8-Matrix lässt „JAKOB“ und danach „ANTON“ als Laufschrift durchlaufen.

## Verkabelung

| Bauteil | Arduino Uno |
|---|---|
| HT1632 DATA | D2 |
| HT1632 WR | D3 |
| HT1632 CS | D4 |
| HT1632 VCC | 5V |
| HT1632 GND | GND |
| 8x8-Backpack VCC | 5V |
| 8x8-Backpack GND | GND |
| 8x8-Backpack SDA (D) | A4 (SDA) |
| 8x8-Backpack SCL (C) | A5 (SCL) |

Im Code ist zusätzlich `HT_CS2` auf D5 definiert, der Sketch verwendet es aber nicht.
