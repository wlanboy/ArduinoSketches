# Morse

Der Sketch funkt Morsezeichen in zwei Richtungen. Text aus der seriellen Konsole spielt er als Piepen und
Blinken ab. Ein Taster ist die Morsetaste, die getasteten Zeichen erscheinen als Klartext in der Konsole.

## Funktionsweise

**Senden:** Der Sketch liest eine Zeile von der seriellen Konsole (9600 Baud), gibt sie samt Morsecode aus
und spielt sie über den Buzzer an D2 und die LED an Pin 13 ab. Buchstaben A bis Z und Ziffern 0 bis 9 sind
belegt, andere Zeichen überspringt er. Ein Punkt dauert `EINHEIT` Millisekunden (150), ein Strich drei
Einheiten. Zwischen den Buchstaben liegen drei Einheiten Pause, zwischen den Wörtern sieben.

**Tasten:** Solange der Taster an D3 gedrückt ist, piept der Buzzer. Ein Druck unter zwei Einheiten zählt als
Punkt, ein längerer als Strich. Nach drei Einheiten ohne Druck wertet der Sketch die Zeichen als Buchstaben
aus und schreibt ihn in die Konsole, nach sieben Einheiten folgt ein Leerzeichen.

## Verkabelung

| Bauteil | Arduino |
|---|---|
| Buzzer (aktiv oder passiv) | D2 gegen GND |
| Taster | D3 gegen 5V, gedrückt = HIGH |

Der Pin D3 hat keinen Pull-down. Am echten Aufbau gehört ein Widerstand (10 kΩ) von D3 nach GND dazu,
sonst schwebt der Eingang. Der Sketch lässt sich auch im Online-Simulator mit den Bauteilen Buzzer (D2) und
Taster (D3, gedrückt = HIGH) ausprobieren.
