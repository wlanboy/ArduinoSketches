# lucky-wheel

Ein Glücksrad auf dem Grove RGB LED Stick. Ein Licht kreist über die 10 LEDs, ein Druck auf den Grove LED
Button bremst es, bis es auf einem Feld stehen bleibt.

## Funktionsweise

Die 10 LEDs sind die Felder des Rads, jedes Feld hat eine eigene Farbe aus dem Farbkreis. Das Licht springt
alle 40 ms ein Feld weiter, nach dem letzten Feld wieder zum ersten. Bei jedem Schritt klickt der Buzzer kurz.
Solange das Rad auf einen Druck wartet, leuchtet die LED im Taster.

Nach dem Druck geht die LED im Taster aus, und jeder Schritt dauert 5 bis 19 ms länger als der vorige. Die
Zufallszahl macht das Ende unvorhersehbar. Sobald ein Schritt länger als 400 ms dauern würde, bleibt das Rad
stehen. Bis dahin vergehen rund 30 Schritte. Der Buzzer spielt einen langen Ton, das Gewinnerfeld blinkt
sechsmal, und der serielle Monitor (9600 Baud) meldet zum Beispiel „Gewonnen hat Feld 6“. Danach läuft das Rad
wieder schnell und wartet auf den nächsten Druck.

## Verkabelung

| Bauteil | Grove-Port | Pins |
|---|---|---|
| Grove LED Button | D2 | LED an D2 (gelbes Kabel, SIG1), Taster an D3 (weißes Kabel, SIG2) |
| Grove Buzzer | D4 | Signal an D4 |
| Grove RGB LED Stick (10 x WS2813) | D6 | Daten an D6 |

Der LED Button liefert gedrückt LOW, der Pull-up sitzt auf dem Modul. Die Ports D3, D5 und D7 bleiben frei,
weil ihre Pins zu den belegten Ports gehören. A0 bleibt ebenfalls frei, denn der Sketch liest dort beim Start das
Rauschen des offenen Eingangs als Startwert für den Zufall.

Der Sketch läuft auf dem Arduino Uno mit Grove Base Shield und auf dem Seeeduino Lotus.

## Bibliothek

„Adafruit NeoPixel“ von Adafruit, Einstellung `NEO_GRB + NEO_KHZ800`.
