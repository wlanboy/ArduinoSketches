# rgb-stick-rainbow

Die Farben des Regenbogens wandern über einen Grove RGB LED Stick mit 10 LEDs (WS2813).

## Funktionsweise

Jede der 10 LEDs bekommt einen Farbton. Zusammen ergeben sie einmal den ganzen Farbkreis von Rot über Gelb,
Grün, Blau und Lila zurück zu Rot. Alle 20 ms rücken die Farbtöne ein Stück weiter, so dass der Regenbogen über
den Stick läuft. `start = start + 512` legt das Tempo fest. Ein größerer Wert macht ihn schneller, ein negativer
dreht die Richtung um.

Die Helligkeit steht mit `HELLIGKEIT` auf 80 von 255. Volle Helligkeit blendet.

## Verkabelung

| Bauteil | Grove-Port | Pins |
|---|---|---|
| Grove RGB LED Stick (10 x WS2813) | D6 | Daten an D6 |

Der Sketch läuft auf dem Arduino Uno mit Grove Base Shield und auf dem Seeeduino Lotus.

## Bibliothek

„Adafruit NeoPixel“ von Adafruit. Der Stick braucht die Einstellung `NEO_GRB + NEO_KHZ800`, wie im Beispiel
von Seeed Studio.
