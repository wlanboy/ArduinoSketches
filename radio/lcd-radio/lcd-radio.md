# lcd-radio

FM-Radio mit dem Empfängerchip RDA5807. Ein Grove LCD RGB Backlight (16x2) zeigt Frequenz und Lautstärke.
Bedienen lässt es sich am Gerät und vom PC über die serielle Konsole.

## Bedienung

| Element | Wirkung |
|---|---|
| Taster an D2 | sucht den nächsten Sender aufwärts |
| Drehregler an A0 | stellt die Lautstärke in 16 Stufen (0 bis 15) ein |

Nach dem Einschalten ist 104,3 MHz eingestellt. Einen anderen Startwert legt `FREQ_START` fest, in Schritten
von 100 kHz (`1043` steht für 104,3 MHz).

Die Suche läuft von 87,5 bis 108,0 MHz und beginnt danach wieder unten. Der Ton ist so lange stumm. Findet der
Sketch in einer ganzen Runde keinen Sender, zeigt er „Kein Sender“ und bleibt bei der alten Frequenz. Eine
Runde dauert mindestens 17 Sekunden, Taster, Drehregler und Konsole reagieren währenddessen nicht. Bei 96,0 MHz hält die
Suche nie an, weil der Chip dort auch ohne Sender einen Treffer meldet.

## Konsole

Im seriellen Monitor der Arduino IDE 9600 Baud und als Zeilenende *Neue Zeile* einstellen.

| Eingabe | Wirkung |
|---|---|
| `f 104.3` | Frequenz einstellen (87.5 bis 108.0), auch mit Komma |
| `+` oder `-` | 100 kHz hoch oder runter |
| `>` oder `<` | nächsten Sender aufwärts oder abwärts suchen |
| `v 8` | Lautstärke einstellen (0 bis 15) |
| `m` | Ton ausschalten, beim nächsten `m` wieder einschalten |
| `#` | Licht des LCD ausschalten, beim nächsten `#` wieder einschalten |
| `i` | Status anzeigen |
| `h` oder `?` | Hilfe anzeigen |

Nach jeder Änderung an Frequenz, Lautstärke oder Ton schickt der Sketch den Status,
auch wenn sie vom Taster oder Drehregler kommt:

```
104.3 MHz, Lautstaerke 8, Signal 45, Sender
```

Das Signal reicht von 0 bis 127. Eine Lautstärke aus der Konsole gilt, bis der Drehregler eine andere Stufe
erreicht. Der Ton bleibt nach `m` auch bei einer Suche oder neuen Lautstärke aus, das LCD zeigt „Stumm“.

## Verkabelung

| Bauteil | Arduino Uno |
|---|---|
| LCD und Radio SDA | A4 (SDA) |
| LCD und Radio SCL | A5 (SCL) |
| Taster (liefert HIGH, wenn er gedrückt ist) | D2 |
| Drehregler, mittlerer Anschluss | A0 |

Mit einem Grove Base Shield kommen LCD und Radio an die I2C-Ports, der Taster an D2 und der Drehregler an A0.
Ein Taster ohne Grove-Modul braucht einen Pull-down-Widerstand (10 kΩ) von D2 nach GND.

Ein nackter RDA5807 arbeitet mit 3,3 V und verträgt die 5 V des Uno nicht. Er braucht einen Pegelwandler am
I2C-Bus.

Zeigt das LCD „Kein Radio“, antwortet der Chip nicht an Adresse `0x10`. Dann die Verkabelung prüfen und den
Arduino neu starten.

## Board

Benötigt wird die Bibliothek „Grove - LCD RGB Backlight“ von Seeed Studio. Das Radio braucht keine Bibliothek.
