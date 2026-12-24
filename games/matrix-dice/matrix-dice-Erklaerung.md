# matrix-dice: So funktioniert der Code

Der Sketch würfelt, wirft eine Münze oder zieht Lottozahlen und zeigt das Ergebnis auf einer 8x8-LED-Matrix
und einem LCD. Bedienung und Verkabelung beschreibt [matrix-dice.md](matrix-dice.md).

## Überblick über den Ablauf

Jeder Arduino-Sketch hat zwei Pflichtfunktionen. `setup()` läuft einmal nach dem Einschalten, `loop()` danach
immer wieder, solange Strom anliegt. Dieser Sketch richtet in `setup()` LCD, Matrix und Zufallsgenerator ein.
In `loop()` fragt er den Taster ab. Meldet der Taster nichts, endet der Durchlauf sofort und `loop()` beginnt
von vorn. Meldet er einen Druck, würfelt der Sketch, wirft die Münze, zieht Lotto oder wechselt den Modus.

Eine Funktion ist ein benannter Block Code, den andere Stellen aufrufen. Der Sketch teilt seine Arbeit auf
viele kleine Funktionen auf. `readButton()` wertet den Taster aus, `rollDice()`, `flipCoin()` und
`drawLotto()` übernehmen die drei Modi, dazu kommen einige Hilfsfunktionen für LCD und Matrix.

## Bibliotheken

```cpp
#include <Wire.h>
#include "rgb_lcd.h"
#include "Adafruit_GFX.h"
#include "Adafruit_LEDBackpack.h"
```

`#include` holt fremden Code in den Sketch. Diese Sammlungen heißen Bibliotheken. Sie enthalten fertige
Funktionen, damit der Sketch die Bauteile nicht selbst Bit für Bit ansteuern muss.

| Bibliothek | Aufgabe |
|---|---|
| `Wire.h` | I2C-Bus. Über zwei Leitungen (SDA und SCL) spricht der Arduino mit mehreren Geräten, jedes hat eine eigene Adresse. |
| `rgb_lcd.h` | Grove-LCD mit farbiger Hintergrundbeleuchtung |
| `Adafruit_GFX.h` | Zeichenfunktionen wie Rechtecke, Linien und Text |
| `Adafruit_LEDBackpack.h` | Ansteuerung der 8x8-Matrix über I2C |

## Einstellungen

```cpp
const uint8_t BUTTON_PIN = 2;
const uint8_t DEBOUNCE_MS = 30;
const uint16_t DOUBLE_PRESS_MS = 400;
const uint16_t LONG_PRESS_MS = 1000;
```

Eine Variable ist ein benannter Speicherplatz für einen Wert. Vor dem Namen steht der Datentyp, er legt fest,
welche Werte hineinpassen:

| Datentyp | Wertebereich |
|---|---|
| `uint8_t` | ganze Zahlen von 0 bis 255 (ein Byte) |
| `uint16_t` | 0 bis 65535 |
| `uint32_t` | 0 bis etwa 4,29 Milliarden |
| `int8_t` | -128 bis 127 |
| `bool` | `true` (wahr) oder `false` (falsch) |

`const` macht aus der Variablen eine Konstante. Ihr Wert steht fest und lässt sich im Programm nicht mehr
ändern. Wer eine Zeit oder einen Pin anpassen will, ändert nur diese eine Zeile am Anfang.

`NOISE_PINS` ist ein Array, eine Liste mehrerer Werte unter einem Namen:

```cpp
const uint8_t NOISE_PINS[] = {A0, A1, A2, A3};
```

`NOISE_PINS[0]` ist `A0`, `NOISE_PINS[3]` ist `A3`. Die Zählung beginnt bei 0.

### Aufzählungen mit enum

```cpp
enum Mode { DICE, COIN, LOTTO, MODE_COUNT };
enum Press { NONE, SHORT, DOUBLE, LONG };
```

Ein `enum` gibt Zahlen lesbare Namen. `DICE` steht für 0, `COIN` für 1, `LOTTO` für 2. `MODE_COUNT` ist 3
und damit die Anzahl der Modi. Der Sketch nutzt das beim Moduswechsel. `Press` beschreibt, was der Taster
gemeldet hat: nichts, einen kurzen, einen doppelten oder einen langen Druck.

### Würfelaugen als Bitmuster

```cpp
const uint16_t PIPS[7] = {
  0,
  0b000010000, // 1: Mitte
  ...
  0b101101101  // 6: linke und rechte Spalte
};
```

Ein Würfel hat seine Augen in einem Raster aus 3x3 Plätzen. Jeder Platz ist ein Bit, also eine 1 (Auge da)
oder eine 0 (kein Auge). Das Präfix `0b` kennzeichnet eine Binärzahl. Die neun Ziffern lesen sich Zeile für
Zeile von links oben nach rechts unten. Bei der 6 ergibt `101 101 101` die linke und die rechte Spalte.
`PIPS[0]` ist leer und nur ein Platzhalter, damit `PIPS[3]` zur Augenzahl 3 gehört.

## Globale Variablen

Variablen außerhalb jeder Funktion heißen global. Alle Funktionen können sie lesen und ändern, und sie behalten
ihren Wert zwischen zwei Durchläufen von `loop()`.

| Variable | Inhalt |
|---|---|
| `lcd`, `matrix` | Objekte für LCD und Matrix. Über sie ruft der Sketch die Funktionen der Bibliotheken auf, z. B. `lcd.print()`. |
| `mode` | aktueller Modus |
| `history`, `historyCount` | die letzten vier Ergebnisse, das neueste vorn, und wie viele davon gültig sind |
| `singleCount`, `singleSum`, `doubleCount`, `doubleSum` | Anzahl und Summe der Würfe mit einem und mit zwei Würfeln |
| `heads`, `tails` | wie oft Kopf und Zahl kam |
| `lottoDraws` | Nummer der Lottoziehung |
| `buttonDown` bis `lastChangeAt` | Zustand des Tasters, siehe unten |

## setup()

```cpp
lcd.begin(LCD_COLS, LCD_ROWS);
matrix.begin(0x70);
matrix.setBrightness(8);
```

`Serial.begin(9600)` öffnet die serielle Verbindung zum PC mit 9600 Baud (Bit pro Sekunde). `pinMode(BUTTON_PIN,
INPUT)` macht D2 zu einem Eingang. Danach startet das LCD, dann die Matrix an der I2C-Adresse `0x70`. Die
Reihenfolge ist wichtig: Ältere LCDs hören nach dem Einschalten auch auf `0x70`, und erst `lcd.begin()`
schaltet das ab. `setBrightness(8)` stellt die Matrix auf eine mittlere Helligkeit (0 bis 15).

Zum Schluss ruft `setup()` `seedRandom()` und `enterMode(DICE)` auf und meldet sich seriell.

## loop()

```cpp
uint8_t press = readButton(mode == DICE);
if (press == NONE) return;
```

`readButton()` bekommt `true` übergeben, wenn der Würfel-Modus aktiv ist. Nur dort gibt es den Doppeldruck.
`return` beendet `loop()` sofort, wenn nichts gedrückt wurde.

Nach einem Druck mischt der Sketch den Zufall neu und entscheidet, was zu tun ist:

```cpp
if (press == LONG) {
  enterMode((Mode)((mode + 1) % MODE_COUNT));
  return;
}
switch (mode) {
  case DICE: rollDice(press == DOUBLE ? 2 : 1); break;
  case COIN: flipCoin(); break;
  case LOTTO: drawLotto(); break;
}
```

Der Operator `%` liefert den Rest einer Division. `(mode + 1) % 3` zählt 0, 1, 2 und springt dann wieder
auf 0. So wechselt ein langer Druck reihum zwischen den drei Modi. `switch` wählt anhand von `mode` einen der
`case`-Zweige, `break` beendet den Zweig. Der Ausdruck `press == DOUBLE ? 2 : 1` ist eine Kurzform für
„wenn doppelt, dann 2, sonst 1“.

## Der Taster: readButton()

Diese Funktion ist der schwierigste Teil des Sketches. Sie erkennt drei Arten von Druck und darf dabei nie
warten, damit `loop()` schnell weiterläuft.

### Zeit messen mit millis()

`millis()` liefert die Millisekunden seit dem Einschalten. Statt mit `delay()` zu warten, merkt sich der
Sketch Zeitpunkte und vergleicht sie später:

```cpp
if (now - pressedAt >= LONG_PRESS_MS)
```

Die Form „jetzt minus damals“ rechnet auch dann richtig, wenn `millis()` nach etwa 49 Tagen wieder bei 0
beginnt.

### Entprellen

Ein mechanischer Taster schließt nicht sauber. Beim Drücken springt der Kontakt einige Millisekunden lang hin
und her, und der Arduino sähe mehrere Drücke. Der Sketch nimmt deshalb eine Änderung erst an, wenn seit der
letzten Änderung mindestens `DEBOUNCE_MS` (30 ms) vergangen sind:

```cpp
bool down = digitalRead(BUTTON_PIN) == HIGH;
if (down != buttonDown && now - lastChangeAt >= DEBOUNCE_MS) {
  buttonDown = down;
  lastChangeAt = now;
```

`digitalRead()` liefert `HIGH`, wenn am Pin Spannung anliegt, also der Taster gedrückt ist.

### Kurz, doppelt, lang

Die Funktion merkt sich in mehreren `bool`-Variablen, wo sie gerade steht. So ein Aufbau heißt
Zustandsautomat: Das Programm hat einige feste Zustände und wechselt bei bestimmten Ereignissen von einem zum
anderen.

| Ereignis | Reaktion |
|---|---|
| Taster wird gedrückt | Zeitpunkt in `pressedAt` merken. War `waitingForSecond` gesetzt, ist das der zweite Druck (`secondPress`). |
| Taster bleibt 1 s gedrückt | `LONG` melden und `longReported` setzen, damit das Loslassen danach nichts mehr auslöst |
| Taster wird losgelassen, zweiter Druck | `DOUBLE` melden |
| Taster wird losgelassen, ohne Doppeldruck-Modus | sofort `SHORT` melden |
| Taster wird losgelassen, im Würfel-Modus | `waitingForSecond` setzen und Zeitpunkt in `releasedAt` merken |
| 400 ms nach dem Loslassen kein zweiter Druck | `SHORT` melden |

Im Würfel-Modus kommt ein einfacher Druck also erst 0,4 Sekunden nach dem Loslassen an. Die Funktion muss so
lange warten, weil sie sonst einen Doppeldruck nicht von zwei einzelnen Drücken unterscheiden kann.

## Modus wechseln: enterMode()

`enterMode()` setzt `mode`, leert den Verlauf und schreibt Modusname und Hinweis aufs LCD. Die Matrix zeigt den
Anfangsbuchstaben `W`, `M` oder `L`.

```cpp
lcd.print(mode == DICE ? F("Kurz 1 doppelt 2") : F("Kurz druecken"));
```

`F("...")` lässt den Text im Flash-Speicher, wo auch das Programm liegt. Ohne `F()` kopiert der Arduino jeden
Text beim Start in den Arbeitsspeicher (RAM), und davon hat der Uno nur 2 KB. `modeName()` liefert den Namen
des Modus ebenfalls als solchen Flash-Text, der Rückgabetyp `const __FlashStringHelper *` steht genau dafür.

Die Matrix arbeitet mit einem Zwischenspeicher. `matrix.clear()`, `matrix.print()` und `fillRect()` ändern
zunächst nur diesen Speicher. Erst `matrix.writeDisplay()` schickt das fertige Bild über I2C an die LEDs.

## Würfeln: rollDice()

### Animation

```cpp
uint16_t pause = 30;
for (uint8_t frame = 0; frame < 14; frame++) {
  for (uint8_t i = 0; i < count; i++) faces[i] = otherFace(faces[i]);
  drawDice(faces, count);
  delay(pause);
  pause += pause / 4 + 5;
}
```

Eine `for`-Schleife wiederholt ihren Block. Hier läuft `frame` von 0 bis 13, also 14 Bilder. Nach jedem Bild
wächst die Pause um ein Viertel plus 5 ms, der Würfel rollt dadurch langsamer aus. `delay()` hält das Programm
an. Während der Animation ist das in Ordnung, weil der Taster in dieser Zeit ohnehin nichts tun soll.

`otherFace()` würfelt so lange neu, bis eine andere Zahl als vorher kommt. Sonst stünde das Bild manchmal
still. `random(1, 7)` liefert eine Zufallszahl von 1 bis 6, die obere Grenze gehört nicht dazu.

### Ergebnis

Nach der Animation würfelt der Sketch das Ergebnis neu. Es hängt nicht davon ab, welches Bild zuletzt zu sehen
war. Bei einem Würfel bleibt `faces[1]` 0, deshalb stimmt `total = faces[0] + faces[1]` in beiden Fällen. Der
Sketch trägt die Summe in den Verlauf ein und zählt sie zur passenden Statistik.

Zeile 2 des LCD zeigt den Mittelwert:

```cpp
lcd.print((float)sum / n, 2);
```

`sum` und `n` sind ganze Zahlen, und eine Division ganzer Zahlen schneidet die Nachkommastellen ab. `(float)`
wandelt `sum` vorher in eine Kommazahl um. Die `2` legt zwei Nachkommastellen für die Ausgabe fest.

### Augen zeichnen: drawDice() und drawFace()

```cpp
if (PIPS[value] & (1 << (8 - bit))) {
  uint8_t col = bit % 3;
  uint8_t row = bit / 3;
  matrix.fillRect(x0 + col * colStep, row * 3, pipWidth, 2, LED_ON);
}
```

`drawFace()` geht die neun Bits des Musters durch. `1 << (8 - bit)` schiebt eine 1 an die passende Stelle,
`&` prüft, ob das Bit im Muster gesetzt ist. Aus der Nummer des Bits ergeben sich Spalte (`bit % 3`) und
Zeile (`bit / 3`) im 3x3-Raster. `fillRect()` zeichnet dort ein Rechteck aus LEDs.

Die Parameter legen die Größe fest. Ein einzelner Würfel bekommt Augen aus 2x2 Punkten im Abstand von
3 Spalten und füllt die Matrix. Bei zwei Würfeln ist jedes Auge 1 Punkt breit, die Spalten liegen direkt
nebeneinander, und der zweite Würfel beginnt bei x = 5.

## Münzwurf: flipCoin()

Die Animation zeigt abwechselnd einen Buchstaben und zwei waagerechte Linien als Kante der Münze. Bei geraden
Bildern wechselt der Buchstabe zwischen `K` und `Z`:

```cpp
matrix.print(frame % 4 == 0 ? 'K' : 'Z');
```

`random(2)` liefert 0 oder 1, bei 0 ist es Kopf. Im Verlauf speichert der Sketch Kopf als 1 und Zahl als 0,
`showHistory()` macht daraus wieder `K` und `Z`.

## Lotto: drawLotto()

```cpp
uint8_t balls[49];
for (uint8_t i = 0; i < 49; i++) balls[i] = i + 1;
for (uint8_t i = 0; i < 6; i++) {
  uint8_t j = random(i, 49);
  uint8_t swap = balls[i];
  balls[i] = balls[j];
  balls[j] = swap;
}
```

Das Array `balls` enthält zuerst die Zahlen 1 bis 49. Dann tauscht der Sketch Platz 0 mit einem zufälligen
Platz aus dem ganzen Array, Platz 1 mit einem zufälligen Platz ab 1 und so weiter. Nach sechs Tauschen stehen
vorn sechs verschiedene Zufallszahlen. Keine Zahl kann doppelt kommen, weil jeder Tausch nur Plätze bewegt.
Das Verfahren heißt Fisher-Yates-Mischen, hier nur für die ersten sechs Plätze.

Jede Zahl läuft mit `scrollNumber()` einmal über die Matrix und landet mit `printBall()` auf dem LCD.
`scrollNumber()` setzt den Textanfang auf x = 8, also rechts außerhalb der Matrix, und verschiebt ihn alle
35 ms um einen Punkt nach links, bis die Zahl links verschwunden ist.

Danach sortiert `sortAscending()` die sechs Zahlen und schreibt sie erneut aufs LCD. Die Funktion nutzt
Sortieren durch Einfügen: Sie nimmt eine Zahl nach der anderen und schiebt sie nach links, bis links von ihr
keine größere mehr steht.

`printBall()` berechnet den Platz auf dem LCD aus der Nummer der Zahl. `index % 3 * 3` ergibt die Spalte 0, 3
oder 6, `index / 3` die Zeile 0 oder 1. Einstellige Zahlen bekommen ein Leerzeichen davor, damit alle
rechtsbündig stehen.

## Verlauf und LCD-Hilfen

`addHistory()` schiebt alle Einträge um einen Platz nach hinten, der älteste fällt heraus, und schreibt den
neuen Wert auf Platz 0. `showHistory()` hängt die Einträge ab Platz 1 hinter das aktuelle Ergebnis, Platz 0
ist das Ergebnis selbst.

`clearRow()` überschreibt eine Zeile mit 16 Leerzeichen und setzt den Cursor wieder an ihren Anfang. Das ist
schneller und flackert weniger als `lcd.clear()`, das das ganze Display löscht.

## Zufall: seedRandom()

`random()` rechnet Zufallszahlen aus einem Startwert aus. Bei gleichem Startwert kommt jedes Mal dieselbe
Folge. Der Sketch braucht deshalb einen Startwert, der nach jedem Einschalten anders ist.

```cpp
for (uint8_t i = 0; i < 128; i++) {
  seed = (seed << 3 | seed >> 29) ^ analogRead(NOISE_PINS[i % 4]) ^ micros();
}
randomSeed(seed);
```

Ein offener Analogeingang, an dem nichts angeschlossen ist, liefert schwankende Messwerte. `analogRead()` misst
ihn, `micros()` liefert die Mikrosekunden seit dem Start. Der Ausdruck `seed << 3 | seed >> 29` rotiert die
32 Bit des Startwerts um drei Stellen, `^` (exklusives Oder) mischt die neuen Werte hinein. Nach 128 Runden
übergibt `randomSeed()` das Ergebnis an den Zufallsgenerator.

In `loop()` mischt der Sketch bei jedem Tastendruck noch einmal neu. Der genaue Zeitpunkt in Mikrosekunden
hängt vom Menschen am Taster ab.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| Array | Liste von Werten gleichen Typs unter einem Namen, Zugriff über die Nummer ab 0 |
| Bit | kleinste Informationseinheit, 0 oder 1 |
| Entprellen | Ignorieren der kurzen Kontaktsprünge eines mechanischen Tasters |
| `enum` | Aufzählung, gibt Zahlen lesbare Namen |
| Flash-Speicher | Speicher für das Programm, behält seinen Inhalt ohne Strom |
| I2C | Bus mit zwei Leitungen, über den der Arduino mit mehreren Geräten spricht |
| `millis()` | Millisekunden seit dem Einschalten |
| RAM | Arbeitsspeicher für Variablen, beim Uno 2 KB |
| Startwert (Seed) | Ausgangszahl, aus der `random()` die Zufallsfolge berechnet |
| Zustandsautomat | Programmteil mit festen Zuständen, die bei bestimmten Ereignissen wechseln |
