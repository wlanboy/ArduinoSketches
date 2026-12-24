# console-lcd-rgb-backlite: So funktioniert der Code

Der Sketch empfängt Textzeilen vom PC über die serielle Schnittstelle und zeigt sie auf einem Grove-LCD mit
16 Zeichen und 2 Zeilen. Eine Ziffer am Anfang wählt die Farbe der Beleuchtung, ein `#` schaltet das Blinken
um. Bedienung und Verkabelung beschreibt
[console-lcd-rgb-backlite.md](console-lcd-rgb-backlite.md).

## Überblick

Jeder Arduino-Sketch hat zwei Pflichtfunktionen. `setup()` läuft einmal nach dem Einschalten oder einem Reset.
`loop()` läuft danach immer wieder. Eine Funktion ist ein benannter Block aus Anweisungen, den andere Stellen
im Programm mit seinem Namen aufrufen.

`setup()` startet die serielle Schnittstelle und das LCD. `loop()` sammelt die ankommenden Zeichen, bis ein
Zeilenende kommt. Dann übergibt sie die fertige Zeile an `handleLine()`. Diese Funktion wertet `#` und
Farbziffer aus und ruft für den restlichen Text `showText()` auf.

## Bibliotheken und Einstellungen

```cpp
#include <Wire.h>
#include "rgb_lcd.h"

const uint8_t COLS = 16;
const uint8_t ROWS = 2;
```

`#include` bindet eine Bibliothek ein, also fertigen Code für eine bestimmte Aufgabe. `Wire.h` steuert den
I2C-Bus, eine Verbindung über zwei Leitungen (SDA für Daten, SCL für den Takt). `rgb_lcd.h` ist die
Bibliothek für das Grove-LCD, das über diesen Bus angeschlossen ist.

`const` bedeutet, dass sich der Wert im Programm nicht ändert. `uint8_t` ist eine ganze Zahl ohne Vorzeichen
mit 8 Bit, also von 0 bis 255. Laut `COLS` und `ROWS` hat das LCD 16 Spalten und 2 Zeilen.

```cpp
const uint8_t COLORS[10][3] = {
  {0, 0, 0},       // 0 Licht aus
  {255, 0, 0},     // 1 Rot
  ...
  {255, 255, 255}  // 9 Weiß
};
```

`COLORS` ist ein zweidimensionales Array, eine Tabelle mit 10 Zeilen und 3 Spalten. Ein Array ist eine Reihe
von Werten gleichen Typs, auf die man über ihre Position zugreift. Die Zählung beginnt bei 0. Jede Zeile
gehört zu einer Ziffer von 0 bis 9 und enthält die Helligkeit für Rot, Grün und Blau, jeweils von 0 bis 255.
`COLORS[1]` ist also `{255, 0, 0}`, reines Rot. Der Text hinter `//` ist ein Kommentar, den der Compiler
übergeht.

## Globale Variablen

```cpp
rgb_lcd lcd;
char line[COLS * ROWS + 5];
uint8_t length = 0;
bool blinking = false;
```

Eine Variable ist ein benannter Speicherplatz für einen Wert. Diese hier stehen außerhalb jeder Funktion und
sind deshalb global. Alle Funktionen können sie nutzen, und sie behalten ihren Wert über alle Durchläufe von
`loop()`.

`lcd` ist das Objekt für das LCD. Über es ruft der Sketch Funktionen wie `lcd.print()` oder `lcd.setRGB()`
auf.

`line` ist ein Array aus Zeichen (`char`) für die gerade ankommende Zeile. Die Größe ergibt sich aus 16 mal 2
gleich 32 Zeichen Text plus 5 Zeichen für `#`, Farbziffer, zwei Leerzeichen und das Endezeichen `'\0'`. In C++
endet jeder Text in einem `char`-Array mit diesem unsichtbaren Zeichen, daran erkennen Funktionen das Ende.
`length` zählt, wie viele Zeichen schon im Array stehen.

`bool` ist ein Wahrheitswert mit den Werten `true` (wahr) und `false` (falsch). `blinking` merkt sich, ob die
Beleuchtung gerade blinkt.

## setup()

```cpp
Serial.begin(9600);
lcd.begin(COLS, ROWS);
lcd.noBlinkLED();
lcd.print(F("Bereit"));
```

`Serial.begin(9600)` startet die serielle Schnittstelle mit 9600 Baud (Bit pro Sekunde). Über sie tauschen
Arduino und PC per USB Text aus, auf dem PC zum Beispiel im seriellen Monitor der Arduino IDE.

`lcd.begin()` startet das LCD mit 16 Spalten und 2 Zeilen. Das LCD hat einen eigenen Chip für die
Beleuchtung, der weiterblinkt, wenn nur der Arduino neu startet. `lcd.noBlinkLED()` schaltet das Blinken
deshalb ausdrücklich ab. Danach zeigt das LCD „Bereit“, und der PC bekommt eine kurze Bedienungsanleitung.
`F("...")` legt den Text im Flash-Speicher ab statt im knappen Arbeitsspeicher (RAM).

## loop()

```cpp
while (Serial.available()) {
  char c = Serial.read();
  if (c == '\n' || c == '\r') {
    if (length > 0) {
      line[length] = '\0';
      length = 0;
      handleLine(line);
    }
  } else if (length < sizeof(line) - 1) {
    line[length++] = c;
  }
}
```

`Serial.available()` liefert die Zahl der Zeichen, die vom PC angekommen und noch nicht gelesen sind. Die
`while`-Schleife läuft, solange diese Zahl größer als 0 ist. `Serial.read()` holt jeweils ein Zeichen ab.

`'\n'` (neue Zeile) und `'\r'` (Wagenrücklauf) sind die Zeichen, mit denen der PC das Zeilenende markiert.
`||` heißt „oder“. Kommt eines davon und stehen Zeichen im Puffer, schließt der Sketch den Text mit `'\0'` ab,
setzt `length` für die nächste Zeile auf 0 und ruft `handleLine()` auf. Viele Programme schicken `\r\n`, also
beide Zeichen. Beim zweiten ist `length` schon 0, und die Bedingung `length > 0` verhindert eine zweite, leere
Zeile.

Jedes andere Zeichen hängt der Sketch an. `line[length++] = c` schreibt das Zeichen an Position `length` und
erhöht `length` danach um 1. `sizeof(line)` ist die Größe des Arrays. Ein Platz bleibt immer für `'\0'` frei.
Ist das Array voll, verwirft der Sketch weitere Zeichen bis zum Zeilenende.

## handleLine()

```cpp
void handleLine(const char *text) {
  if (text[0] == '#') {
    toggleBlink();
    text++;
    if (*text == ' ') text++;
    if (*text == '\0') {
      Serial.println(F("OK"));
      return;
    }
  }
  ...
```

Die Funktion bekommt einen Zeiger auf den Text. Ein Zeiger (`char *`) enthält die Speicheradresse eines
Zeichens. `text[0]` ist das erste Zeichen, `*text` das Zeichen, auf das der Zeiger gerade zeigt. `text++`
schiebt den Zeiger ein Zeichen weiter. Der Sketch schneidet so vorn Zeichen ab, ohne den Text zu kopieren.

Beginnt die Zeile mit `#`, schaltet `toggleBlink()` das Blinken um. Danach überspringt der Sketch das `#` und
ein mögliches Leerzeichen. Ist der Rest leer, meldet er `OK` und beendet die Funktion mit `return`. Farbe und
Text bleiben dann unverändert.

```cpp
if (text[0] >= '0' && text[0] <= '9') {
  const uint8_t *color = COLORS[text[0] - '0'];
  lcd.setRGB(color[0], color[1], color[2]);
  text++;
  ...
}
showText(text);
Serial.println(F("OK"));
```

Ist das nächste Zeichen eine Ziffer, wählt sie die Farbe. Zeichen sind intern Zahlen, und die Ziffern `'0'`
bis `'9'` liegen hintereinander. `text[0] - '0'` macht daher aus dem Zeichen `'3'` die Zahl 3. Damit holt der
Sketch die passende Zeile aus `COLORS` und setzt die Farbe mit `lcd.setRGB()`. Steht nach der Ziffer nichts
mehr, bleibt der alte Text stehen. Sonst überspringt der Sketch ein Leerzeichen hinter der Ziffer und zeigt
den Rest mit `showText()` an. Zum Schluss antwortet er mit `OK`.

## toggleBlink()

```cpp
blinking = !blinking;
if (blinking) {
  lcd.blinkLED();
} else {
  lcd.noBlinkLED();
}
```

`!` kehrt einen Wahrheitswert um. Aus `false` wird `true` und umgekehrt. Je nach neuem Wert schaltet der
Sketch das Blinken der Beleuchtung ein oder aus.

## showText()

```cpp
lcd.clear();
for (uint8_t i = 0; i < COLS * ROWS && text[i] != '\0'; i++) {
  if (i % COLS == 0) lcd.setCursor(0, i / COLS);
  lcd.write((uint8_t)text[i]);
}
```

`lcd.clear()` löscht das LCD. Die `for`-Schleife geht den Text Zeichen für Zeichen durch. Sie startet mit
`i = 0`, erhöht `i` nach jedem Durchlauf um 1 und läuft, solange `i` kleiner als 32 ist und das Textende nicht
erreicht ist. `&&` heißt „und“.

`%` liefert den Rest einer Division, `/` bei ganzen Zahlen das Ergebnis ohne Rest. Bei `i = 0` und `i = 16`
ist `i % 16` gleich 0. An diesen Stellen setzt `lcd.setCursor()` die Schreibposition an den Anfang von Zeile
`i / 16`, also Zeile 0 bzw. Zeile 1. `lcd.write()` gibt ein einzelnes Zeichen aus.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| `setup()` / `loop()` | Pflichtfunktionen jedes Sketches, einmal beim Start bzw. immer wieder |
| Variable | benannter Speicherplatz für einen Wert |
| `uint8_t` | ganze Zahl von 0 bis 255 |
| `char` | ein einzelnes Zeichen |
| `bool` | Wahrheitswert, `true` oder `false` |
| `const` | fester Wert, der sich im Programm nicht ändert |
| Array | Reihe von Werten gleichen Typs, Zugriff über die Position ab 0 |
| `'\0'` | Endezeichen eines Textes in einem `char`-Array |
| Zeiger | Variable mit der Speicheradresse eines Wertes |
| `while`- und `for`-Schleife | wiederholen Anweisungen, solange eine Bedingung gilt |
| serielle Schnittstelle | Textverbindung zwischen Arduino und PC über USB |
| I2C | Bus mit zwei Leitungen (SDA, SCL) für mehrere Bausteine mit eigener Adresse |
| `F("...")` | Text im Flash-Speicher statt im RAM |
