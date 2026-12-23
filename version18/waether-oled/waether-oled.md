# waether-oled

Eine Wetterstation, die alle drei Sekunden drei Sensoren ausliest und die Werte seriell mit 9600 Baud ausgibt.

## Funktionsweise

Der Sketch liest diese Sensoren:

| Sensor | Werte |
|---|---|
| DHT11 | Luftfeuchtigkeit und Temperatur |
| Thermistor (Grove Temperature Sensor, B-Wert 3975, 10 kΩ) | Temperatur, berechnet aus dem Widerstand |
| BMP085 | Temperatur, Luftdruck in Pa und berechnete Höhe |

Die Ausgabe auf ein Seeed-OLED ist im Code vorbereitet, aber auskommentiert. Der Sketch zeigt deshalb nichts
auf einem Display an.

## Verkabelung

| Bauteil | Arduino Uno |
|---|---|
| DHT11 Daten | D2 |
| Thermistor-Signal | A0 |
| BMP085 SDA | A4 (SDA) |
| BMP085 SCL | A5 (SCL) |

Alle Sensoren bekommen VCC und GND vom Arduino. Mit einem Grove Base Shield kommt der DHT11 an Port D2, der
Temperatursensor an Port A0 und der BMP085 an einen I2C-Port.
