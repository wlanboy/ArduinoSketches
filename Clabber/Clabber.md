# Clabber

Der Sketch soll Klatschgeräusche erkennen. Er liest dafür ein Mikrofon bzw. einen Geräuschsensor am
Analogeingang A1 aus.

## Funktionsweise

Der Sketch summiert 126 Messwerte von A1 (je 250 µs Pause) zu einem Block. Er merkt sich den höchsten Block
als Hintergrundrauschen und senkt diesen Wert bei leiseren Blöcken um 400. Liegt ein Block mehr als 1400 über
dem Hintergrundrauschen, zählt der Sketch das als Klatscher. Nach dem zweiten Klatscher wartet er eine
Sekunde. Bleibt es bei zwei Klatschern, schaltet er den internen Zustand `isOn` um und pausiert zwei Sekunden.

## Verkabelung

| Bauteil | Arduino |
|---|---|
| Signalausgang des Mikrofon- bzw. Geräuschsensors | A1 |
| VCC des Sensors | 5V |
| GND des Sensors | GND |
