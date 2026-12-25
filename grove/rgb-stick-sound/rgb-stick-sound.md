# rgb-stick-sound

Ein Grove-Geräuschsensor misst die Lautstärke, ein Grove RGB LED Stick zeigt sie als Balken von Grün über Gelb
nach Rot.

## Funktionsweise

Der Sketch misst alle 10 ms den Pegel an A0 und rechnet ihn in 0 bis 10 leuchtende LEDs um. Ab dem Messwert 900
(`LAUT`) ist der Balken voll. Die unterste LED leuchtet grün, die oberste rot.

Wird es lauter, springt der Balken sofort auf die neue Höhe. Wird es leiser, sinkt er alle 80 ms
(`ABFALLEN`) um eine LED. So bleibt ein kurzes Klatschen einen Moment lang sichtbar, wie bei der
Pegelanzeige einer Stereoanlage. Jeden Anstieg schreibt der Sketch mit dem Messwert in den seriellen Monitor
(9600 Baud).

Reagiert der Balken zu schwach, hilft ein kleinerer Wert für `LAUT`.

## Verkabelung

| Bauteil | Grove-Port | Pins |
|---|---|---|
| Grove Sound Sensor | A0 | Signal an A0 |
| Grove RGB LED Stick (10 x WS2813) | D6 | Daten an D6 |

Der Sketch läuft auf dem Arduino Uno mit Grove Base Shield und auf dem Seeeduino Lotus.

## Bibliothek

„Adafruit NeoPixel“ von Adafruit, Einstellung `NEO_GRB + NEO_KHZ800`.
