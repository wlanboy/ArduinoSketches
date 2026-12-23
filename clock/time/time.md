# time

Eine Uhr für den Seeeduino Lotus. Sie liest die Zeit von einer RTC (DS1307) und zeigt Stunde und Minute auf
einem Grove 4-Digit Display (TM1637).

## Funktionsweise

Der Sketch greift nur über die Bibliothek `DS1307.h` auf die RTC zu. Am Ende von `setup()` steht die aktuelle
Uhrzeit schon auf dem Display.

`loop()` liest die RTC alle 200 ms und schreibt die Zeit jede Sekunde auf das Display. So zeigt es auch nach
einem Wackelkontakt schnell wieder etwas an. Datum und Uhrzeit mit Sekunden gehen jede Sekunde seriell mit 9600 Baud raus. Liefert die RTC keine
gültige Zeit, zeigt das Display `----`.

## Uhr neu stellen

1. `settime` auf `true` setzen und den Sketch hochladen. `setup()` stellt die RTC auf Datum und Uhrzeit des
   Kompilierens.
2. `settime` wieder auf `false` setzen und noch einmal hochladen. Sonst stellt jeder Reset die Uhr zurück.

Die Zeit geht um die Dauer des Uploads nach. Die Umstellung auf Sommer- oder Winterzeit läuft genauso.

## Verkabelung

| Bauteil | Grove-Port am Seeeduino Lotus | Pins |
|---|---|---|
| 4-Digit Display | D2 | CLK an D2, DIO an D3 |
| RTC | I2C (einer der beiden) | SDA an A4, SCL an A5 |

Der Port D3 bleibt frei, weil das Display den Pin D3 schon belegt. Die RTC braucht eine Knopfzelle CR1225,
sonst verliert sie ohne Strom die Zeit und läuft eventuell gar nicht an.

Bleibt das Display dunkel, hilft der Sketch [display_scan](../display_scan/display_scan.md) bei der Suche.

## Board

In der IDE *Seeeduino Lotus* wählen. Benötigt werden die Bibliotheken „Grove - RTC DS1307“ und „Grove 4-Digit
Display“ von Seeed Studio.
