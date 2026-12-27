# stopwatch

Eine Stoppuhr für den Seeeduino Lotus mit einem Grove 4-Digit Display (TM1637) und zwei Grove-Tastern.

## Funktionsweise

Der Taster an D4 startet und stoppt die Uhr. Ein neuer Start zählt ab der gestoppten Zeit weiter. Der Taster an
D6 hält die Uhr an und setzt sie auf null.

Bis 99,99 Sekunden zeigt das Display Sekunden und Hundertstel, getrennt durch den Doppelpunkt. Danach zeigt es
Minuten und Sekunden. Nach 99 Minuten und 59 Sekunden beginnen die Minuten wieder bei 00. Der serielle Monitor
(9600 Baud) meldet jeden Start, jeden Stopp mit der gemessenen Zeit und jedes Zurücksetzen.

Die Zeit misst der Sketch mit `millis()`. Eine RTC braucht er nicht.

## Verkabelung

| Bauteil | Grove-Port am Seeeduino Lotus | Pins |
|---|---|---|
| 4-Digit Display | D2 | CLK an D2, DIO an D3 |
| Grove-Taster Start/Stopp | D4 | Signal an D4 |
| Grove-Taster Zurücksetzen | D6 | Signal an D6 |

Die Ports D3, D5 und D7 bleiben frei, weil ihre Pins zu den belegten Ports gehören.

Grove-Taster liefern gedrückt HIGH. Für einfache Taster zwischen Pin und GND steht `TASTER_GEGEN_GND` auf
`true`. Der Sketch schaltet dann die Pull-ups im Arduino ein und wertet LOW als gedrückt.

## Board

In der IDE *Seeeduino Lotus* wählen. Der Sketch läuft auch auf dem Arduino Uno mit Grove Base Shield. Er
braucht die Bibliothek „Grove 4-Digit Display“ von Seeed Studio.
