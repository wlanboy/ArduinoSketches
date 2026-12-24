# Clabber

Der Sketch erkennt Klatschgeräusche und schaltet bei zwei Klatschern die eingebaute LED des Arduino ein oder
aus. Er liest dafür ein Mikrofon bzw. einen Geräuschsensor am Analogeingang A1 aus.

## Funktionsweise

Der Sketch summiert 126 Messwerte von A1 (je 250 µs Pause) zu einem Block. Er merkt sich den höchsten Block
als Hintergrundrauschen und senkt diesen Wert bei leiseren Blöcken um 400. Liegt ein Block mehr als 1400 über
dem Hintergrundrauschen, zählt der Sketch das als Klatscher. Nach dem zweiten Klatscher wartet er eine
Sekunde. Bleibt es bei zwei Klatschern, schaltet er die LED an Pin 13 (`LED_BUILTIN`) um und pausiert zwei
Sekunden. Nach einem einzelnen Klatscher oder nach drei und mehr verwirft er die Klatscher nach vier Sekunden
Stille.

Wie empfindlich der Sketch reagiert, hängt vom Sensor ab. Die Schwelle 1400 steht im Code von `loop()`.

## Verkabelung

| Bauteil | Arduino |
|---|---|
| Signalausgang des Mikrofon- bzw. Geräuschsensors | A1 |
| VCC des Sensors | 5V |
| GND des Sensors | GND |

Die LED an Pin 13 sitzt auf dem Board und braucht keine Verkabelung.
