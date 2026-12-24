# reaction-duel: So funktioniert der Code

Der Sketch misst, wie schnell eine oder zwei Personen auf eine grüne LED reagieren, und speichert die Bestzeit.
Bedienung und Verkabelung beschreibt [reaction-duel.md](reaction-duel.md).

## Überblick über den Ablauf

Jeder Arduino-Sketch hat zwei Pflichtfunktionen. `setup()` läuft einmal nach dem Einschalten, `loop()` danach
immer wieder. In diesem Sketch zeigt jeder Durchlauf von `loop()` das Menü und wartet auf einen Taster. Taster 1
startet `playSolo()`, Taster 2 startet `playDuel()`. Beide Funktionen kehren erst zurück, wenn das Spiel vorbei
ist, und `loop()` zeigt wieder das Menü.

Eine Funktion ist ein benannter Block Code, den andere Stellen aufrufen. Beide Spielmodi nutzen dieselbe
Funktion `playRound()` für eine Runde. Sie schaltet die rote LED ein, wartet eine zufällige Zeit, zeigt
eventuell eine blaue Täuschung und misst nach dem Wechsel auf Grün die Zeit.

```
setup()  ->  loop(): Menü  ->  playSolo() oder playDuel()
                                     |
                                     v
                               playRound()  ->  waitForFalseStart(), waitForPress()
```

## Bibliotheken

```cpp
#include <Wire.h>
#include <EEPROM.h>
#include "rgb_lcd.h"
#include "TM1637.h"
```

`#include` holt fremden Code in den Sketch. Diese Sammlungen heißen Bibliotheken und enthalten fertige
Funktionen für die Bauteile.

| Bibliothek | Aufgabe |
|---|---|
| `Wire.h` | I2C-Bus. Über zwei Leitungen (SDA und SCL) spricht der Arduino mit dem LCD. |
| `EEPROM.h` | Zugriff auf das EEPROM des Uno, einen kleinen Speicher, der seinen Inhalt ohne Strom behält |
| `rgb_lcd.h` | Grove-LCD mit farbiger Hintergrundbeleuchtung |
| `TM1637.h` | 4-stelliges 7-Segment-Display mit dem Chip TM1637 |

## Einstellungen

```cpp
const uint8_t BUTTON1_PIN = 2;
const uint16_t MIN_WAIT_MS = 2000;
const uint16_t MAX_WAIT_MS = 6000;
const uint32_t TIMEOUT_US = 3000000;
```

Eine Variable ist ein benannter Speicherplatz für einen Wert. Vor dem Namen steht der Datentyp, er legt fest,
welche Werte hineinpassen:

| Datentyp | Wertebereich |
|---|---|
| `uint8_t` | ganze Zahlen von 0 bis 255 (ein Byte) |
| `uint16_t` | 0 bis 65535 |
| `uint32_t` | 0 bis etwa 4,29 Milliarden |
| `int8_t` | -128 bis 127 |
| `int` | auf dem Uno -32768 bis 32767 |

`const` macht daraus eine Konstante, deren Wert im Programm fest bleibt. Alle Pins und Zeiten stehen so am
Anfang des Sketches und lassen sich an einer Stelle ändern. Die Endung im Namen zeigt die Einheit. `_MS` steht für
Millisekunden, `_US` für Mikrosekunden. `TIMEOUT_US` ist 3.000.000 µs, also 3 Sekunden, und braucht deshalb den
großen Typ `uint32_t`.

`DECOY_CHANCE = 4` bedeutet, dass im Schnitt jede vierte Runde eine blaue Täuschung bekommt. `WIN_POINTS = 3`
legt fest, wer im Duell gewinnt. `RELEASE_MS` ist die Zeit, die beide Taster losgelassen sein müssen, bevor es
weitergeht.

`NOISE_PINS` ist ein Array, eine Liste mehrerer Werte unter einem Namen. `NOISE_PINS[0]` ist `A1`, die Zählung
beginnt bei 0.

### Wer hat gedrückt?

```cpp
enum { NOBODY = 0, PLAYER1 = 1, PLAYER2 = 2, BOTH = 3 };
```

Ein `enum` gibt Zahlen lesbare Namen. Die Werte sind so gewählt, dass jedes Bit für einen Spieler steht.
Binär geschrieben ist `PLAYER1` 01, `PLAYER2` 10 und `BOTH` 11. Mit dem Operator `|` (bitweises Oder) lassen
sich zwei Spieler zu `BOTH` verbinden, mit `&` (bitweises Und) prüft der Sketch, ob ein bestimmter Spieler
dabei ist:

```cpp
if (choice & PLAYER1) playSolo();
```

Ist in `choice` das Bit von Spieler 1 gesetzt, ergibt `choice & PLAYER1` 1, sonst 0. Eine Zahl ungleich 0 gilt
in einer `if`-Bedingung als wahr.

### Bestzeit im EEPROM

```cpp
const int EEPROM_MAGIC_ADDR = 0;
const int EEPROM_BEST_ADDR = 2;
const uint16_t EEPROM_MAGIC = 0xBE57;
const uint16_t NO_BEST = 0xFFFF;
```

Das EEPROM ist in einzelne Bytes mit Adressen ab 0 aufgeteilt. Der Sketch legt an Adresse 0 eine Kennung ab
und an Adresse 2 die Bestzeit. Jeder Wert ist ein `uint16_t` und belegt zwei Bytes. Die Kennung `0xBE57` ist
eine willkürlich gewählte Zahl, `0x` kennzeichnet die Schreibweise im Sechzehnersystem (hexadezimal). Ein neuer
Uno hat im EEPROM nur `0xFF`-Bytes oder Reste anderer Sketches. Steht dort nicht genau diese Kennung, ignoriert
der Sketch den Inhalt.

`NO_BEST` ist 65535, der größte Wert von `uint16_t`. Er steht für „noch keine Bestzeit“. Jede echte Zeit ist
kleiner, deshalb funktioniert der Vergleich `ms < bestMs` auch beim ersten Mal.

## Globale Variablen

Variablen außerhalb jeder Funktion heißen global. Alle Funktionen können sie lesen und ändern.

| Variable | Inhalt |
|---|---|
| `lcd` | Objekt für das LCD, z. B. `lcd.print()` |
| `tm1637` | Objekt für das 7-Segment-Display, angeschlossen an CLK D7 und DIO D8 |
| `bestMs` | Bestzeit in Millisekunden |

Alle anderen Werte wie der Spielstand leben nur innerhalb der Funktion, die sie braucht. Solche lokalen
Variablen entstehen beim Aufruf und verschwinden danach.

## setup()

`setup()` macht die Taster-Pins mit `pinMode(..., INPUT)` zu Eingängen und die Pins von LEDs und Buzzer mit
`OUTPUT` zu Ausgängen. Dann startet es das 7-Segment-Display mit mittlerer Helligkeit (`BRIGHT_TYPICAL`) und das
LCD mit 16 Spalten und 2 Zeilen. `lcd.noBlinkLED()` schaltet das Blinken der Hintergrundbeleuchtung aus.

Danach ruft `setup()` `seedRandom()` und `loadBest()` auf. Zum Schluss prüft es Taster 1:

```cpp
if (readButtons() & PLAYER1) {
  bestMs = NO_BEST;
  saveBest();
```

Wer beim Einschalten Taster 1 hält, löscht so die gespeicherte Bestzeit.

## loop(): das Menü

```cpp
waitRelease();
uint8_t choice;
do {
  choice = readButtons();
} while (choice == NOBODY);
```

`loop()` schaltet alle LEDs aus, färbt das LCD weiß und zeigt das Menü. Das 7-Segment-Display zeigt die
Bestzeit oder vier Striche, wenn es noch keine gibt.

`waitRelease()` wartet, bis kein Taster mehr gedrückt ist. Ohne diesen Schritt würde ein Taster, der vom
letzten Spiel noch gedrückt ist, sofort das nächste Spiel starten. Die `do ... while`-Schleife liest danach die
Taster so lange, bis einer gedrückt wird.

## Eine Runde: playRound()

```cpp
uint8_t playRound(uint8_t players, uint32_t &reactionUs)
```

`players` sagt, welche Taster zählen. Im Einzelmodus ist das `PLAYER1`, im Duell `BOTH`. Die Funktion gibt zurück, wer
gedrückt hat. Das `&` vor `reactionUs` macht den Parameter zu einer Referenz. Die Funktion schreibt dann direkt
in die Variable des Aufrufers. So liefert sie zwei Ergebnisse, den Spieler als Rückgabewert und die
Reaktionszeit über `reactionUs`. Bei einem Fehlstart bleibt `reactionUs` 0.

### Wartezeit und Täuschung

```cpp
uint16_t waitMs = random(MIN_WAIT_MS, MAX_WAIT_MS + 1);
if (DECOY_CHANCE > 0 && random(DECOY_CHANCE) == 0) {
  uint16_t decoyAt = random(500, waitMs - DECOY_MS);
  early = waitForFalseStart(decoyAt, players);
  ...
```

Nach dem Einschalten der roten LED würfelt der Sketch eine Wartezeit von 2000 bis 6000 ms. `random(a, b)`
liefert eine Zahl von `a` bis `b - 1`, deshalb steht dort `MAX_WAIT_MS + 1`. `random(4)` liefert 0 bis 3 und
ist in einem von vier Fällen 0. Dann teilt der Sketch die Wartezeit für die Täuschung in drei Abschnitte.

| Abschnitt | LED | Dauer |
|---|---|---|
| vor der Täuschung | rot | `decoyAt`, mindestens 500 ms |
| Täuschung | blau | 600 ms |
| nach der Täuschung | rot | Rest der Wartezeit |

Für jeden Abschnitt ruft der Sketch `waitForFalseStart()` auf. Drückt jemand vorher, bricht die Runde ab, und
`playRound()` gibt den Fehlstarter zurück. Die Summe der drei Abschnitte ist wieder `waitMs`, die Täuschung
verlängert die Runde also nicht.

Ohne Fehlstart geht die grüne LED an, und `waitForPress()` misst die Zeit. Zum Schluss mischt
`randomSeed(random() ^ micros())` den Zufall neu. Der Zeitpunkt in Mikrosekunden hängt davon ab, wann der
Mensch gedrückt hat, und ist nicht vorhersagbar.

### waitForFalseStart()

```cpp
uint32_t start = millis();
while (millis() - start < ms) {
  uint8_t who = readButtons() & players;
  if (who != NOBODY) return who;
}
```

`millis()` liefert die Millisekunden seit dem Einschalten. Die Schleife läuft, bis `ms` Millisekunden vergangen
sind, und liest dabei ständig die Taster. Anders als `delay(ms)` kann sie so auf einen Druck reagieren. `&
players` blendet Taster aus, die nicht mitspielen. Im Einzelmodus löst Taster 2 deshalb keinen Fehlstart aus.

Die Form `millis() - start < ms` rechnet auch dann richtig, wenn `millis()` nach etwa 49 Tagen wieder bei 0
beginnt.

### waitForPress()

```cpp
uint32_t start = micros();
while (true) {
  uint8_t who = readButtons() & players;
  uint32_t elapsed = micros() - start;
  if (who != NOBODY) {
    reactionUs = elapsed > 0 ? elapsed : 1;
    return who;
  }
  if (elapsed >= TIMEOUT_US) return NOBODY;
}
```

Hier misst der Sketch mit `micros()` in Mikrosekunden, also tausendmal feiner als mit `millis()`. `while
(true)` läuft endlos, bis ein `return` die Funktion verlässt. Das passiert bei einem Druck oder nach
3 Sekunden ohne Druck.

Ein Durchlauf der Schleife dauert nur wenige Mikrosekunden. `readButtons()` liest beide Taster direkt
nacheinander. Drücken beide Spieler zwischen zwei Durchläufen, ist `who` gleich `BOTH`, und die Runde gilt als
gleichzeitig. Der Ausdruck `elapsed > 0 ? elapsed : 1` sorgt dafür, dass eine gültige Zeit nie 0 ist, denn 0
steht für einen Fehlstart.

## Einzelmodus: playSolo()

`playSolo()` läuft in einer Endlosschleife `while (true)` und spielt Runde für Runde. Nach jeder Runde
unterscheidet es drei Fälle:

| Ergebnis von `playRound()` | Anzeige |
|---|---|
| `NOBODY` | `Zu langsam`, Striche auf dem 7-Segment-Display |
| `PLAYER1` mit `reactionUs == 0` | `Fehlstart`, LCD rot, tiefer Ton |
| `PLAYER1` mit Zeit | Zeit in ms auf beiden Displays |

```cpp
uint16_t ms = reactionUs / 1000;
if (ms < bestMs) {
  bestMs = ms;
  saveBest();
```

Die Division `/ 1000` rechnet Mikrosekunden in Millisekunden um. Ganze Zahlen verlieren dabei die
Nachkommastellen. Ist die Zeit besser als die Bestzeit, speichert der Sketch sie, färbt das LCD grün und spielt
`playMelody()`.

`tone(BUZZER_PIN, 200, 400)` erzeugt am Buzzer einen Ton mit 200 Hz für 400 ms. Die Funktion kehrt sofort
zurück, der Ton läuft im Hintergrund weiter.

Am Ende der Schleife wartet der Sketch auf einen Taster. Ist Taster 1 dabei, beginnt die nächste Runde. Sonst
verlässt `return` die Funktion, und `loop()` zeigt das Menü.

## Duell: playDuel()

```cpp
while (score1 < WIN_POINTS && score2 < WIN_POINTS) {
```

Die Schleife läuft, solange beide Spieler weniger als 3 Punkte haben. `&&` bedeutet „und“: Beide Bedingungen
müssen wahr sein. Jede Runde zeigt zuerst Rundennummer und Spielstand und ruft dann `playRound(BOTH, ...)` auf.

| Ergebnis | Punkt |
|---|---|
| `NOBODY` | keiner |
| `BOTH` | keiner, je nach `reactionUs` gleichzeitig oder beide Fehlstart |
| ein Spieler mit `reactionUs == 0` | der andere Spieler |
| ein Spieler mit Zeit | dieser Spieler |

Nach der Runde färbt `showLeaderColor()` das LCD in der Farbe des Führenden. `lcd.setRGB(rot, grün, blau)`
mischt die Farbe aus drei Anteilen von 0 bis 255. Cyan ist `0, 255, 255`, Magenta `255, 0, 255`. Nach
2,5 Sekunden Pause beginnt die nächste Runde.

Hat jemand 3 Punkte, endet die Schleife. Der Sketch zeigt Sieger und Ergebnis, spielt die Melodie und wartet
auf einen beliebigen Taster.

Einige LCD-Texte enden mit Leerzeichen, z. B. `"Zu langsam      "`. Die Leerzeichen überschreiben Reste des
vorigen, längeren Textes in derselben Zeile.

## Anzeigen auf dem 7-Segment-Display

```cpp
for (int8_t i = 3; i >= 0; i--) {
  digits[i] = (value > 0 || i == 3) ? value % 10 : 0x7f;
  value /= 10;
}
```

`showNumber()` zerlegt eine Zahl in vier Ziffern, von rechts nach links. `value % 10` ist die letzte Ziffer,
`value /= 10` streicht sie. Ist von der Zahl nichts mehr übrig, schreibt der Sketch `0x7f` in die Stelle. Die
TM1637-Bibliothek lässt eine Stelle mit diesem Wert dunkel. So erscheint `250` als ` 250` statt `0250`. Die
rechte Stelle (`i == 3`) zeigt immer eine Ziffer, damit eine 0 sichtbar bleibt. `||` bedeutet „oder“.

`showDashes()` schreibt viermal das Zeichen `'-'`. `showScore()` zeigt die Punkte in den beiden mittleren
Stellen und schaltet mit `tm1637.point(POINT_ON)` den Doppelpunkt dazwischen ein.

## Hilfsfunktionen

`readButtons()` liest beide Taster und setzt für jeden gedrückten das passende Bit:

```cpp
if (digitalRead(BUTTON1_PIN) == HIGH) who |= PLAYER1;
if (digitalRead(BUTTON2_PIN) == HIGH) who |= PLAYER2;
```

`digitalRead()` liefert `HIGH`, wenn am Pin Spannung anliegt, hier also der Taster gedrückt ist.

`waitRelease()` wartet, bis beide Taster 50 ms am Stück losgelassen sind. Jeder Druck setzt die Wartezeit
zurück. Damit fängt die Funktion auch das Prellen ab. Ein mechanischer Taster springt beim Loslassen einige
Millisekunden lang zwischen offen und geschlossen hin und her, und ohne diese Wartezeit sähe der Sketch einen
neuen Druck.

`setLeds()` schaltet die drei LEDs in einem Aufruf. `showLines()` löscht das LCD und schreibt zwei Zeilen.
Die Texte übergibt der Sketch mit `F("...")`. Dann bleiben sie im Flash-Speicher, wo auch das Programm liegt,
und belegen keinen Arbeitsspeicher (RAM), von dem der Uno nur 2 KB hat.

`playMelody()` spielt vier Töne aus einem Array, die Töne C, E, G und das hohe C:

```cpp
const uint16_t notes[] = {523, 659, 784, 1047};
```

## Zufall: seedRandom()

`random()` rechnet Zufallszahlen aus einem Startwert aus. Bei gleichem Startwert käme nach jedem Einschalten
dieselbe Folge von Wartezeiten. `seedRandom()` liest deshalb 96-mal die offenen Eingänge A1 bis A3, an denen
nichts angeschlossen ist und deren Messwerte schwanken, und mischt sie mit `micros()`:

```cpp
seed = (seed << 3 | seed >> 29) ^ analogRead(NOISE_PINS[i % 3]) ^ micros();
```

`seed << 3 | seed >> 29` rotiert die 32 Bit des Startwerts um drei Stellen, `^` (exklusives Oder) mischt die
neuen Werte hinein. `i % 3` ist der Rest der Division durch 3 und wählt reihum A1, A2 und A3.

## loadBest() und saveBest()

```cpp
EEPROM.get(EEPROM_MAGIC_ADDR, magic);
if (magic == EEPROM_MAGIC) EEPROM.get(EEPROM_BEST_ADDR, bestMs);
else bestMs = NO_BEST;
```

`EEPROM.get()` liest so viele Bytes ab der Adresse, wie die Variable groß ist, hier zwei. `EEPROM.put()`
schreibt sie und überspringt Bytes, die schon den richtigen Wert haben. Das schont das EEPROM, das nur etwa
100.000 Schreibvorgänge pro Byte verträgt. `saveBest()` schreibt immer die Kennung und die Bestzeit.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| Array | Liste von Werten gleichen Typs unter einem Namen, Zugriff über die Nummer ab 0 |
| Bit, bitweise Operatoren | kleinste Informationseinheit (0 oder 1); `\|` setzt Bits, `&` prüft sie |
| EEPROM | Speicher im Uno, der Daten ohne Strom behält |
| `enum` | Aufzählung, gibt Zahlen lesbare Namen |
| Fehlstart | Druck, bevor die grüne LED leuchtet |
| I2C | Bus mit zwei Leitungen, über den der Arduino mit dem LCD spricht |
| lokale Variable | Variable innerhalb einer Funktion, existiert nur während des Aufrufs |
| `millis()`, `micros()` | Milli- bzw. Mikrosekunden seit dem Einschalten |
| Prellen | kurzes Hin- und Herspringen des Kontakts in einem mechanischen Taster |
| Referenz (`&` im Parameter) | Parameter, über den eine Funktion die Variable des Aufrufers ändert |
| Startwert (Seed) | Ausgangszahl, aus der `random()` die Zufallsfolge berechnet |
