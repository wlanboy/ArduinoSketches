# rgb-stick-light

Ein Grove-Lichtsensor misst die Helligkeit, ein Grove RGB LED Stick zeigt sie als farbigen Balken. Je heller
es ist, desto mehr LEDs leuchten.

## Funktionsweise

Der Sketch liest alle 200 ms den Lichtsensor an A0. Den Messwert von 0 (dunkel) bis 1023 (hell) rechnet er
in 0 bis 10 leuchtende LEDs um. Jede LED hat eine feste Farbe. Die erste leuchtet blau, die Farben gehen über
Cyan und Grün, die letzte leuchtet gelb. Messwert und Zahl der LEDs erscheinen im seriellen Monitor
(9600 Baud).

Alle 10 LEDs leuchten erst beim Höchstwert 1023. Wer den Balken schon bei weniger Licht füllen will, ersetzt
1023 in der Zeile mit `map()` durch einen kleineren Wert.

## Verkabelung

| Bauteil | Grove-Port | Pins |
|---|---|---|
| Grove Light Sensor | A0 | Signal an A0 |
| Grove RGB LED Stick (10 x WS2813) | D6 | Daten an D6 |

Der Sketch läuft auf dem Arduino Uno mit Grove Base Shield und auf dem Seeeduino Lotus.

## Bibliothek

„Adafruit NeoPixel“ von Adafruit, Einstellung `NEO_GRB + NEO_KHZ800`.
