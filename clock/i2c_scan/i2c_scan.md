# i2c_scan

Sucht alle Bausteine am I2C-Bus und gibt ihre Adressen seriell aus. Damit lässt sich prüfen, ob die RTC
(DS1307) für den Sketch [time](../time/time.md) richtig angeschlossen ist.

## Funktionsweise

Der Sketch fragt alle 3 Sekunden die Adressen `0x08` bis `0x77` ab und gibt jede Adresse aus, die antwortet.
Vor jedem Durchlauf prüft er, ob SDA und SCL im Ruhezustand auf HIGH liegen. Hängt eine Leitung auf LOW,
meldet er das und lässt die Suche aus, weil die Bibliothek `Wire` sonst endlos warten könnte.

## Ausgabe

Den seriellen Monitor auf 9600 Baud stellen.

| Meldung | Bedeutung |
|---|---|
| `Gefunden: 0x68` | An dieser Adresse antwortet ein Baustein. `0x68` ist die Adresse des DS1307. |
| `Kein I2C-Baustein gefunden` | Beide Leitungen sind frei, aber nichts antwortet. Stromversorgung und Anschluss prüfen. |
| `SDA haengt auf LOW`, `SCL haengt auf LOW` | Die Leitung wird auf LOW gezogen, z. B. durch einen Kurzschluss oder einen blockierten Baustein. |

## Verkabelung

| Bauteil | Grove-Port am Seeeduino Lotus | Pins |
|---|---|---|
| RTC oder anderer I2C-Baustein | I2C (einer der beiden) | SDA an A4, SCL an A5 |

## Board

In der IDE *Seeeduino Lotus* wählen. Der Sketch läuft auch auf dem Arduino Uno, dort liegen SDA und SCL auf
denselben Pins. Die Bibliothek `Wire` gehört zum Board-Paket.
