# Clabber: So funktioniert der Code

Der Sketch hört über einen Geräuschsensor auf zweimaliges Klatschen und schaltet dann die eingebaute LED des
Arduino um. Bedienung und Verkabelung beschreibt [Clabber.md](Clabber.md).

## Überblick

Ein Klatscher ist kurz und laut. Der Sketch kann aber nicht einfach einen festen Wert als „laut“ festlegen,
denn jeder Raum ist unterschiedlich laut. Deshalb merkt er sich laufend, wie laut es im Hintergrund ist, und
wertet nur Geräusche als Klatscher, die deutlich darüber liegen.

Der Ablauf in Kurzform:

1. Viele Messwerte vom Sensor zu einem Block zusammenzählen.
2. Den Block mit dem Hintergrundrauschen vergleichen. Liegt er weit darüber, ist das ein Klatscher.
3. Klatscher zählen und nach dem letzten Klatscher eine Weile warten.
4. Waren es genau zwei, die LED umschalten.

## Einstellungen mit `#define`

```cpp
#define inPin A1
#define outPin LED_BUILTIN
```

`#define` legt einen Namen für einen Wert fest. Vor dem Übersetzen ersetzt der Compiler jedes `inPin` im Code
durch `A1`. Das macht den Code lesbarer. Wer den Sensor an einen anderen Pin hängt, ändert nur diese eine
Zeile. `A1` ist der Analogeingang 1. `LED_BUILTIN` ist ein fester Name aus dem Arduino-System für die LED, die
auf dem Board sitzt. Beim Uno ist das Pin 13.

## Globale Variablen

Eine Variable ist ein benannter Speicherplatz für einen Wert, der sich während des Programms ändern kann. Vor
dem Namen steht der Datentyp. Er legt fest, welche Werte hineinpassen. Variablen, die außerhalb jeder Funktion
stehen, heißen global. Alle Funktionen des Sketches können sie lesen und ändern, und sie behalten ihren Wert
zwischen zwei Durchläufen von `loop()`.

```cpp
uint8_t isOn = false;
unsigned long sensorValue = 0;
unsigned char counter = 0;
unsigned long backgroundNoise = 0;
unsigned char claps = 0;
unsigned long clapAt = 0;
unsigned long waitMs = 0;
```

| Variable | Typ | Inhalt |
|---|---|---|
| `isOn`, `prevIsOn` | `uint8_t` (0 bis 255) | ob die LED an ist, und der Stand davor. `false` entspricht 0, `true` entspricht 1. |
| `sensorValue` | `unsigned long` (0 bis rund 4 Milliarden) | Summe der Messwerte im aktuellen Block |
| `counter` | `unsigned char` (0 bis 255) | wie viele Messwerte schon im Block sind |
| `backgroundNoise` | `unsigned long` | geschätztes Hintergrundrauschen, ebenfalls als Blocksumme |
| `claps` | `unsigned char` | Zahl der Klatscher seit dem letzten Auswerten |
| `clapAt` | `unsigned long` | Zeitpunkt des letzten Klatschers in Millisekunden |
| `waitMs` | `unsigned long` | wie lange nach dem letzten Klatscher gewartet wird, 0 heißt: es läuft keine Wartezeit |

`unsigned` bedeutet „ohne Vorzeichen“, die Variable kann also nicht negativ werden. Für `sensorValue` reicht
ein kleiner Typ nicht. Ein Messwert liegt zwischen 0 und 1023, 126 Messwerte ergeben bis zu 128898.

## `setup()`

Jeder Arduino-Sketch hat zwei Pflichtfunktionen. `setup()` läuft einmal nach dem Einschalten oder einem Reset,
`loop()` läuft danach immer wieder, solange der Arduino Strom hat.

```cpp
pinMode(inPin, INPUT);
pinMode(outPin, OUTPUT);
digitalWrite(outPin, LOW);
```

`pinMode()` legt fest, ob ein Pin etwas einliest (`INPUT`) oder ausgibt (`OUTPUT`). `digitalWrite(outPin, LOW)`
legt 0 Volt an die LED, sie ist also aus.

## `loop()`: Messen in Blöcken

```cpp
sensorValue += analogRead(inPin);
counter++;
```

`analogRead()` misst die Spannung am Analogeingang und liefert eine Zahl von 0 (0 Volt) bis 1023 (5 Volt).
`+=` zählt den Wert zur bisherigen Summe dazu, `counter++` erhöht den Zähler um 1. Danach wartet der Sketch mit
`delayMicroseconds(250)` eine Viertel Millisekunde.

Ein einzelner Messwert sagt wenig, weil das Signal eines Mikrofons schnell schwankt. Erst die Summe vieler
Werte zeigt, wie laut es in diesem Moment ist. Sobald `counter` über 125 steigt, sind 126 Werte beisammen, und
der Sketch wertet den Block aus:

```cpp
if (backgroundNoise > 0 && sensorValue > (backgroundNoise+1400))
{
  claps++;
  clapAt = millis();
  if (claps == 2) waitMs = 1000; else waitMs = 4000;
}
```

`if` prüft eine Bedingung und führt den Block in geschweiften Klammern nur aus, wenn sie zutrifft. `&&`
bedeutet „und“: Beide Teile müssen stimmen. Der erste Teil verhindert, dass schon der allererste Block als
Klatscher zählt, solange noch kein Hintergrundwert bekannt ist.

`millis()` liefert die Millisekunden seit dem Einschalten. Der Sketch merkt sich den Zeitpunkt des Klatschers
in `clapAt` und legt fest, wie lange er danach wartet. Nach dem zweiten Klatscher ist es eine Sekunde, nach dem
ersten und nach jedem weiteren sind es vier Sekunden.

## Das Hintergrundrauschen nachführen

```cpp
if (sensorValue > backgroundNoise) backgroundNoise = sensorValue;
  else if (backgroundNoise > sensorValue && backgroundNoise >= 400) backgroundNoise -= 400;
```

Ist der Block lauter als der bisherige Hintergrund, übernimmt der Sketch ihn als neuen Hintergrund. Ist er
leiser, senkt er den Hintergrund um 400. So steigt der Wert bei Lärm sofort und sinkt danach langsam, bis er
wieder zum Raum passt. Die Bedingung `backgroundNoise >= 400` verhindert, dass der Wert unter 0 fallen würde.
Bei einem `unsigned`-Typ würde er sonst auf eine riesige Zahl umspringen.

Auch ein Klatscher hebt den Hintergrund an. Ein zweiter Klatscher muss also wieder 1400 über diesem erhöhten
Wert liegen. Weil der Hintergrund pro Block um 400 sinkt, ist das nach wenigen Blöcken wieder möglich.

Danach setzt der Sketch `counter` und `sensorValue` auf 0, und der nächste Block beginnt.

## `loop()`: Klatscher auswerten

```cpp
if (waitMs > 0 && millis() - clapAt >= waitMs)
{
  if (claps == 2)
  {
    isOn = !isOn;
    checkNewOn();
  }
  claps = 0;
  waitMs = 0;
}
```

Diese Abfrage läuft bei jedem Durchlauf von `loop()`. Sie prüft, ob seit dem letzten Klatscher die Wartezeit
vergangen ist. `millis() - clapAt` ist die Zeit seit dem Klatscher. Diese Schreibweise rechnet auch dann
richtig, wenn der Zähler von `millis()` nach rund 49 Tagen wieder bei 0 anfängt.

Waren es genau zwei Klatscher, kehrt `!isOn` den Zustand um, aus `false` wird `true` und umgekehrt. Bei einem
Klatscher oder bei drei und mehr passiert nichts. In jedem Fall beginnt das Zählen danach von vorn.

Die Wartezeit sorgt dafür, dass drei schnelle Klatscher nicht als zwei zählen. Nach dem zweiten Klatscher
wartet der Sketch eine Sekunde, ob noch ein dritter kommt. Kommt einer, beginnt eine neue Wartezeit von vier
Sekunden, und die Klatscher verfallen.

## `checkNewOn()`

```cpp
void checkNewOn()
{
  if (isOn != prevIsOn)
  {
    prevIsOn = isOn;
    digitalWrite(outPin, isOn ? HIGH : LOW);
    sensorValue = backgroundNoise = claps = counter = waitMs = 0;
    delay(2000);
  }
}
```

Eine Funktion ist ein benanntes Stück Code, das man an anderer Stelle mit seinem Namen aufruft. `void` heißt,
dass sie kein Ergebnis zurückgibt.

`checkNewOn()` prüft, ob sich der Zustand geändert hat (`!=` heißt „ungleich“). Dann schaltet sie die LED.
Der Ausdruck `isOn ? HIGH : LOW` ist eine Kurzform für „wenn `isOn` wahr ist, dann `HIGH`, sonst `LOW`“.

Danach setzt die Funktion alle Messwerte in einer Zeile auf 0 und wartet mit `delay(2000)` zwei Sekunden. In
dieser Zeit misst der Sketch nicht. Nach der Pause baut er das Hintergrundrauschen neu auf, und der erste Block
legt wieder den Startwert fest.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| `#define` | gibt einem Wert einen Namen, den der Compiler vor dem Übersetzen ersetzt |
| Variable | benannter Speicherplatz für einen Wert |
| Datentyp | legt fest, welche Werte in eine Variable passen, z. B. `unsigned long` für große Zahlen ohne Vorzeichen |
| `setup()`, `loop()` | Pflichtfunktionen: einmal beim Start, danach in Dauerschleife |
| `analogRead()` | misst eine Spannung und liefert 0 bis 1023 |
| `millis()` | Millisekunden seit dem Einschalten, Grundlage für Wartezeiten ohne Anhalten |
| `delay()`, `delayMicroseconds()` | hält das Programm für die angegebene Zeit an |
| Hintergrundrauschen | Grundlautstärke im Raum, an der der Sketch Klatscher misst |
