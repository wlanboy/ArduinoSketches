# led-button

Ein Grove LED Button arbeitet als Lichtschalter. Jeder Druck schaltet die LED im Taster ein oder aus.

## Funktionsweise

Der Sketch liest den Taster in jedem Durchlauf von `loop()`. Er wertet einen Druck erst aus, wenn der Taster
50 ms lang ruhig war (`ENTPRELLEN`). So zählt ein prellender Kontakt nur einmal. Nur das Drücken schaltet um,
das Loslassen nicht. Jeder Wechsel erscheint im seriellen Monitor (9600 Baud) als „Licht an“ oder
„Licht aus“.

## Verkabelung

| Bauteil | Grove-Port | Pins |
|---|---|---|
| Grove LED Button (rot, blau oder gelb) | D2 | LED an D2 (gelbes Kabel, SIG1), Taster an D3 (weißes Kabel, SIG2) |

Auf dem Modul sitzt ein Pull-up-Widerstand. Losgelassen liefert der Taster deshalb HIGH, gedrückt LOW. Das ist
anders als beim normalen Grove-Taster, der gedrückt HIGH liefert. Der Port D3 bleibt frei, weil der Taster den
Pin D3 schon belegt.

Der Sketch läuft auf dem Arduino Uno mit Grove Base Shield und auf dem Seeeduino Lotus. Bibliotheken braucht er
keine.
