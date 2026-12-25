# rgb-stick-rainbow: So funktioniert der Code

Der Sketch lässt einen Regenbogen über den RGB-LED-Stick laufen. Verkabelung und Bibliothek beschreibt
[rgb-stick-rainbow.md](rgb-stick-rainbow.md).

## Überblick

Jede LED auf dem Stick enthält eine rote, eine grüne und eine blaue LED und einen kleinen Chip (WS2813). Alle
Chips hängen hintereinander an einer einzigen Datenleitung. Der Arduino schickt für jede LED drei Zahlen von 0
bis 255 für Rot, Grün und Blau. Der erste Chip behält seine drei Zahlen und reicht den Rest an den nächsten
weiter. So bekommt jede LED ihre eigene Farbe, obwohl nur ein Pin belegt ist.

Das genaue Timing auf der Leitung übernimmt die Bibliothek Adafruit NeoPixel.

## Das Objekt `stick`

```cpp
#include <Adafruit_NeoPixel.h>

Adafruit_NeoPixel stick(ANZAHL, PIN, NEO_GRB + NEO_KHZ800);
```

`#include` bindet die Bibliothek ein. Die nächste Zeile legt das Objekt `stick` an. Ein Objekt fasst Daten und
Funktionen für ein Gerät zusammen. Es bekommt die Zahl der LEDs (10), den Pin (6) und die Bauart.
`NEO_GRB` heißt, dass die Chips die Farben in der Folge Grün, Rot, Blau erwarten. `NEO_KHZ800` ist die
Geschwindigkeit der Datenleitung.

## setup()

`stick.begin()` bereitet den Pin vor. `stick.setBrightness(HELLIGKEIT)` dämpft alle Farben. Bei 80 von 255
leuchten die LEDs mit knapp einem Drittel ihrer Kraft.

## Farbtöne statt Rot, Grün und Blau

Für einen Regenbogen sind Rot-, Grün- und Blauwerte unpraktisch. Der Sketch nutzt deshalb den Farbton.
`stick.ColorHSV(farbton)` rechnet ihn in die drei Werte um. Der Farbton ist eine Zahl von 0 bis 65535 und
läuft einmal um den Farbkreis:

| Farbton | Farbe |
|---|---|
| 0 | Rot |
| 10923 | Gelb |
| 21845 | Grün |
| 32768 | Cyan |
| 43690 | Blau |
| 54613 | Magenta |
| 65535 | fast wieder Rot |

## loop()

```cpp
for (int i = 0; i < ANZAHL; i++) {
  unsigned int farbton = start + i * (65536L / ANZAHL);
  stick.setPixelColor(i, stick.ColorHSV(farbton));
}
stick.show();
```

Die `for`-Schleife zählt `i` von 0 bis 9, einmal für jede LED. Jede LED liegt 6553 Farbton-Schritte hinter der
vorigen, die 10 LEDs teilen sich also den ganzen Farbkreis. Das `L` hinter 65536 sorgt dafür, dass der Arduino
mit großen Zahlen rechnet. Ein normales `int` reicht auf dem Arduino Uno nur bis 32767.

`setPixelColor()` legt die Farbe nur im Speicher des Arduino ab. Erst `stick.show()` schickt alle Farben auf
einmal an den Stick.

Danach wächst `start` um 512. Im nächsten Durchlauf beginnt der Regenbogen deshalb ein Stück weiter. Über
65535 hinaus fängt ein `unsigned int` wieder bei 0 an. Das passt genau zum Farbkreis, auf Rot folgt wieder Rot.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| WS2813 | LED mit eingebautem Chip, die ihre Farbe über eine Datenleitung bekommt |
| Farbton | Position im Farbkreis, hier von 0 bis 65535 |
| `for`-Schleife | wiederholt einen Block und zählt dabei mit |
| `unsigned int` | ganze Zahl ohne Vorzeichen, von 0 bis 65535 |
| `65536L` | Zahl, mit der der Arduino als `long` rechnet, also mit großem Zahlenbereich |
