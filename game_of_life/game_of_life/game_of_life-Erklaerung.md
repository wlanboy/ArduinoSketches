# game_of_life: So funktioniert der Code

Der Sketch spielt Conways Game of Life auf einer 8x8-LED-Matrix. Bedienung und Verkabelung beschreibt
[game_of_life.md](game_of_life.md).

## Überblick

Das Game of Life ist eine Simulation ohne Mitspieler. Jede der 64 LEDs ist eine Zelle, die
lebt (LED an) oder tot ist (LED aus). Aus dem aktuellen Feld berechnet der Sketch nach festen Regeln das
nächste Feld, die nächste Generation. Das wiederholt er endlos.

Jeder Arduino-Sketch hat zwei Pflichtfunktionen. `setup()` läuft einmal nach dem Einschalten, `loop()` ruft
der Arduino danach immer wieder auf. Eine Funktion ist ein benannter Block aus Befehlen, den andere Stellen im
Code über seinen Namen starten. Hier läuft es so ab:

1. `setup()` startet die Matrix und erzeugt ein zufälliges Startfeld (`setUpInitialBoard()`).
2. `loop()` zeigt das Feld an (`writeMatrix()`), wartet 250 ms und berechnet die nächste Generation
   (`calculateNewLifeBoard()`).
3. Stirbt dabei die ganze Population, erzeugt der Sketch ein neues Zufallsfeld und zeigt es vier Sekunden lang.

## Bibliotheken und Einstellungen

```cpp
#include <Wire.h>
#include "Adafruit_LEDBackpack.h"

const int NUMROWS = 8;
const int NUMCOLS = 8;
const int RANDOMIZER_ANALOG_PIN = A0;
const int UNCONNECTED_ANALOG_PIN = A3;
```

`#include` bindet eine Bibliothek ein, also fertigen Code von anderen Entwicklern. `Wire.h` gehört zum Arduino
und spricht den I2C-Bus an. I2C ist eine Verbindung über zwei Leitungen (SDA für Daten, SCL für den Takt), an
der mehrere Bausteine mit je eigener Adresse hängen. `Adafruit_LEDBackpack.h` steuert die kleine Platine
(Backpack) hinter der Matrix. Ihr Chip HT16K33 merkt sich, welche LEDs leuchten sollen, und hält sie
eingeschaltet, bis neue Daten kommen.

Die `const`-Zeilen legen Konstanten an, Werte mit Namen, die sich im Programm nicht ändern. `int` ist der
Datentyp, eine ganze Zahl mit Vorzeichen. `NUMROWS` und `NUMCOLS` sind Zeilen- und Spaltenzahl. A0 und A3 sind
Analogeingänge, die der Sketch für den Zufall nutzt.

## Globale Variablen

```cpp
Adafruit_8x8matrix matrix = Adafruit_8x8matrix();

boolean lifeBoard[NUMROWS][NUMCOLS] = {
  { 0, 0, 0, 0, 0, 0, 0, 0 },
  { 0, 0, 1, 1, 0, 0, 0, 0 },
  { 0, 1, 1, 0, 0, 0, 0, 0 },
  { 0, 0, 1, 0, 0, 0, 0, 0 },
  ...
};
boolean newlifeBoard[NUMROWS][NUMCOLS] = { ... };
```

Variablen außerhalb jeder Funktion heißen global, alle Funktionen können sie benutzen.

`matrix` ist ein Objekt. Es bündelt die Daten und Befehle für die LED-Matrix, aufgerufen mit einem Punkt, zum
Beispiel `matrix.clear()`.

`lifeBoard` ist ein zweidimensionales Array. Ein Array ist eine Reihe von Werten gleichen Typs unter einem
Namen. Mit zwei Klammerpaaren wird daraus eine Tabelle mit 8 Zeilen und 8 Spalten. `lifeBoard[2][1]` ist die
Zelle in Zeile 2, Spalte 1, gezählt ab 0. Der Typ `boolean` kennt nur zwei Werte, `true` (1, lebt) und `false`
(0, tot). Die Einsen im Startwert bilden ein R-Pentomino, eine bekannte Startform aus fünf Zellen.

`newlifeBoard` nimmt die nächste Generation auf. Ein zweites Feld ist nötig, weil alle Zellen gleichzeitig
wechseln sollen. Schriebe der Sketch das Ergebnis gleich in `lifeBoard`, würden die schon geänderten Zellen die
Berechnung ihrer Nachbarn verfälschen.

## setup()

```cpp
void setup() {
  Serial.begin(9600);
  matrix.begin(0x70);
  clearMatrix();
  setUpInitialBoard();
}
```

`Serial.begin(9600)` startet die serielle Schnittstelle zum PC mit 9600 Baud. Der Sketch gibt darüber aber
nichts aus. `matrix.begin(0x70)` meldet die Matrix unter ihrer I2C-Adresse `0x70` an. Das `0x` kennzeichnet eine
Zahl im Hexadezimalsystem, `0x70` ist dezimal 112. `clearMatrix()` schaltet alle LEDs aus, dann folgt das
Startfeld.

## loop()

```cpp
void loop() {
  writeMatrix();
  delay(250);
  calculateNewLifeBoard();
}
```

`delay(250)` hält das Programm 250 Millisekunden an. Weil der Sketch in dieser Zeit sonst nichts zu tun hat,
reicht `delay()` hier aus. Zusammen mit der Rechenzeit entsteht etwa alle Viertelsekunde eine neue Generation.

## writeMatrix()

```cpp
matrix.clear();
for (byte row = 0; row < NUMROWS; row++) {
  for (byte col = 0; col < NUMCOLS; col++) {
    if (lifeBoard[row][col]) {
      matrix.drawPixel(col, row, LED_ON);
    }
  }
}
matrix.writeDisplay();
```

Eine `for`-Schleife wiederholt Befehle mit einem Zähler. `for (byte row = 0; row < NUMROWS; row++)` beginnt bei
`row = 0`, läuft so lange `row` kleiner als 8 ist, und erhöht `row` nach jedem Durchlauf um 1 (`row++`). `byte`
ist eine ganze Zahl von 0 bis 255. Zwei verschachtelte Schleifen gehen so alle 64 Zellen durch.

`matrix.clear()` und `drawPixel()` ändern nur ein Abbild im Speicher des Arduino. `drawPixel()` erwartet zuerst
die Spalte (x) und dann die Zeile (y). Erst `writeDisplay()` schickt das fertige Bild über I2C an die Matrix.
Danach leuchten alle lebenden Zellen gleichzeitig, bis das nächste Bild kommt.

## setUpInitialBoard()

```cpp
int seed = analogRead(UNCONNECTED_ANALOG_PIN);
int randomizerPinValue = analogRead(RANDOMIZER_ANALOG_PIN);
if (randomizerPinValue > 900) {
  randomSeed(seed);
} else if (randomizerPinValue > 300) {
  randomSeed(seed);
}
```

Ein Arduino hat keinen eingebauten Würfel. `random()` rechnet Pseudozufallszahlen aus, die nach jedem Neustart in
derselben Reihenfolge kommen. `randomSeed()` setzt einen anderen Startwert für diese Rechnung. Der Sketch holt
ihn von A3. Ein unbeschalteter Analogeingang liefert schwankende Messwerte, weil er Störungen aus der Umgebung
auffängt.

`analogRead()` misst die Spannung an einem Analogeingang als Zahl von 0 bis 1023. Liegt A0 über 300, setzt der
Sketch den Startwert. Beide Zweige der Abfrage tun dasselbe. Liegt A0 darunter, bleibt der Startwert gleich,
und jedes Spiel nach einem Reset beginnt identisch.

```cpp
int numChanges = random(20, 100);
for (int i = 0; i < numChanges; i++) {
  int row = random(0, NUMROWS);
  int col = random(0, NUMCOLS);
  lifeBoard[row][col] = !lifeBoard[row][col];
}
```

`random(20, 100)` liefert eine Zahl von 20 bis 99. So oft wählt der Sketch eine zufällige Zelle und kehrt ihren
Zustand um. Das `!` macht aus `true` ein `false` und umgekehrt. Eine Zelle kann mehrfach getroffen werden.
Ausgangspunkt ist das Feld, das gerade in `lifeBoard` steht. Beim Start ist das das R-Pentomino, bei einem
Neustart die letzte Generation vor dem Aussterben.

## countNeighbors() und isCellAlive()

```cpp
for (char rowDelta = -1; rowDelta <= 1; rowDelta++) {
  for (char colDelta = -1; colDelta <= 1; colDelta++) {
    if (!(colDelta == 0 && rowDelta == 0)) {
      if (isCellAlive(rowDelta + row, colDelta + col)) {
        count++;
      }
    }
  }
}
```

Jede Zelle hat bis zu acht Nachbarn, auch schräg. Die beiden Schleifen zählen von -1 bis 1 und erreichen so
alle neun Felder im 3x3-Quadrat um die Zelle. Die Mitte, die Zelle selbst, überspringt die Bedingung
`!(colDelta == 0 && rowDelta == 0)`. `&&` heißt „und“, `==` vergleicht zwei Werte. `char` ist hier eine kleine
ganze Zahl mit Vorzeichen, damit auch -1 hineinpasst.

`isCellAlive()` gibt `false` zurück, wenn die Position außerhalb des Felds liegt. Der Rand zählt also als tot.
Sonst liefert die Funktion den Zustand der Zelle. Das Ergebnis von `countNeighbors()` ist die Zahl der
lebenden Nachbarn.

## calculateNewLifeBoard()

Die Funktion geht alle Zellen durch und wendet die Regeln an:

| Zustand jetzt | lebende Nachbarn | nächste Generation |
|---|---|---|
| lebt | weniger als 2 | tot |
| lebt | 2 oder 3 | lebt |
| lebt | mehr als 3 | tot |
| tot | genau 3 | lebt |
| tot | andere Zahl | tot |

Im Code ist das eine Kette aus `if` und `else if`. Der Arduino prüft die Bedingungen der Reihe nach und führt
nur den ersten Zweig aus, der zutrifft. `else` fängt alle übrigen Fälle ab. Nebenbei zählt `countLife`, wie
viele Zellen in der neuen Generation leben.

```cpp
if (countLife > 0)
  ... newlifeBoard nach lifeBoard kopieren ...
else {
  setUpInitialBoard();
  writeMatrix();
  delay(4000);
}
```

Lebt noch mindestens eine Zelle, kopiert der Sketch die neue Generation Zelle für Zelle nach `lifeBoard`. Ist
alles ausgestorben, erzeugt er ein neues Zufallsfeld, zeigt es an und wartet vier Sekunden. Muster, die sich
nicht mehr ändern oder zwischen zwei Formen hin und her wechseln, laufen dagegen endlos weiter.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| Analogeingang | Pin, der eine Spannung als Zahl von 0 bis 1023 misst |
| Array | mehrere Werte gleichen Typs unter einem Namen, mit zwei Klammerpaaren eine Tabelle |
| `boolean` | Datentyp mit den Werten `true` und `false` |
| `const` | Kennzeichen für einen Wert, der sich nicht ändert |
| `for`-Schleife | wiederholt Befehle, während ein Zähler einen Bereich durchläuft |
| Funktion | benannter Block aus Befehlen, der über seinen Namen aufgerufen wird |
| Generation | ein Zustand des Spielfelds, aus dem die Regeln den nächsten berechnen |
| Hexadezimal | Zahlensystem zur Basis 16, im Code mit `0x` geschrieben |
| I2C | Bus mit zwei Leitungen (SDA, SCL) für mehrere Bausteine mit eigener Adresse |
| Objekt | bündelt Daten und Befehle für einen Baustein, Aufruf mit Punkt |
| `randomSeed()` | setzt den Startwert für die Pseudozufallszahlen von `random()` |
