# led-matrix-duo: So funktioniert der Code

Der Sketch zeigt abwechselnd Namen, Füllmuster, einen Smiley und Laufschrift auf zwei LED-Matrizen, einer
großen HT1632-Matrix mit 24x16 LEDs und einer kleinen 8x8-Matrix. Bedienung und Verkabelung beschreibt
[led-matrix-duo.md](led-matrix-duo.md).

## Überblick

Jeder Arduino-Sketch hat zwei Pflichtfunktionen. `setup()` läuft einmal nach dem Einschalten oder einem Reset.
`loop()` läuft danach immer wieder. Eine Funktion ist ein benannter Block aus Anweisungen, den andere Stellen
im Programm mit seinem Namen aufrufen.

`setup()` startet beide Matrizen und lässt die große einmal kurz aufleuchten. `loop()` ruft nacheinander
`big()` für die große und `small()` für die kleine Matrix auf. Beide Funktionen arbeiten ihr Programm mit
Pausen ab, danach beginnt `loop()` von vorn.

## Bibliotheken und Einstellungen

```cpp
#include <Adafruit_HT1632.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_LEDBackpack.h>
```

`#include` bindet eine Bibliothek ein, also fertigen Code für eine bestimmte Aufgabe:

| Bibliothek | Aufgabe |
|---|---|
| `Adafruit_HT1632.h` | große Matrix mit dem Steuerchip HT1632 |
| `Wire.h` | I2C-Bus für die kleine Matrix |
| `Adafruit_GFX.h` | Grafikfunktionen wie Text, Punkte und Bitmaps für beide Matrizen |
| `Adafruit_LEDBackpack.h` | 8x8-Matrix mit Adafruit LED Backpack |

I2C ist eine Verbindung über zwei Leitungen (SDA für Daten, SCL für den Takt). Mehrere Bausteine hängen
parallel daran und unterscheiden sich über ihre Adresse.

```cpp
#define HT_DATA 2
#define HT_WR   3
#define HT_CS   4
#define HT_CS2  5
```

`#define` gibt einem festen Wert einen Namen. Vor dem Übersetzen ersetzt der Compiler jedes `HT_DATA` durch
`2`. Die große Matrix braucht drei Pins. DATA überträgt die Daten, WR gibt den Schreibtakt vor, und CS (Chip Select)
wählt den Chip aus. `HT_CS2` wäre der Auswahl-Pin für eine zweite große Matrix. Der Sketch benutzt ihn nicht.

## Der Smiley als Bitmap

```cpp
static const uint8_t PROGMEM
  smile_bmp[] =
  { B00111100,
    B01000010,
    ...
    B00111100 };
```

`smile_bmp` ist ein Array aus acht Zahlen. Ein Array ist eine Reihe von Werten gleichen Typs. `uint8_t` ist
eine ganze Zahl mit 8 Bit, also genau eine Zeile der 8x8-Matrix. Die Schreibweise `B00111100` ist eine
Binärzahl. Jede 1 steht für eine leuchtende LED, jede 0 für eine dunkle. Liest man die acht Zeilen
untereinander, erkennt man das Gesicht.

`const` heißt, dass sich die Werte nicht ändern. `PROGMEM` legt das Array im Flash-Speicher ab, in dem auch
das Programm liegt. Der Arbeitsspeicher (RAM) des Uno hat nur 2 KB und bleibt so frei.

## Globale Objekte

```cpp
Adafruit_HT1632LEDMatrix matrix = Adafruit_HT1632LEDMatrix(HT_DATA, HT_WR, HT_CS);
Adafruit_8x8matrix matrix8 = Adafruit_8x8matrix();
```

Die beiden Zeilen legen Objekte an. Ein Objekt fasst Daten und Funktionen für ein Gerät zusammen. `matrix`
steht für die große Matrix und bekommt die drei Pins. `matrix8` steht für die kleine Matrix, die über I2C
angeschlossen ist und keine eigenen Pins braucht.

Beide Objekte zeichnen zuerst in einen Zwischenspeicher im Arduino. Erst `writeScreen()` bzw.
`writeDisplay()` schickt diesen Inhalt an die Matrix. So entsteht ein Bild erst vollständig und wird dann auf
einmal angezeigt.

## setup()

```cpp
Serial.begin(9600);
matrix.begin(ADA_HT1632_COMMON_16NMOS);
matrix.fillScreen();
delay(500);
matrix.clearScreen();
matrix.setTextWrap(false);

matrix8.begin(0x70);
```

`Serial.begin(9600)` startet die serielle Schnittstelle. Der Sketch sendet darüber nichts.

`matrix.begin()` startet die große Matrix. `ADA_HT1632_COMMON_16NMOS` beschreibt, wie die LEDs auf dieser
Platine verschaltet sind. `fillScreen()` schaltet alle LEDs ein, `delay(500)` wartet 500 Millisekunden, und
`clearScreen()` schaltet sie wieder aus. Beide Funktionen schicken das Bild sofort an die Matrix. So sieht man
beim Start, ob alle LEDs funktionieren.

`matrix8.begin(0x70)` startet die kleine Matrix an der I2C-Adresse `0x70`. Das ist eine Hexadezimalzahl, also
eine Zahl zur Basis 16, dezimal 112.

## big()

```cpp
matrix.setRotation(0);
matrix.clearScreen();
matrix.setTextWrap(true);
matrix.setCursor(0, 0);
matrix.print("JAKOB");
matrix.writeScreen();
delay(3000);
```

`setRotation(0)` legt die normale Ausrichtung fest. `setTextWrap(true)` lässt zu lange Texte in die nächste
Zeile umbrechen. Ein Zeichen ist 6 Pixel breit, „JAKOB“ passt mit 30 Pixeln also nicht ganz in die 24 Pixel
breite Matrix. `setCursor(0, 0)` setzt die Schreibposition in die linke obere Ecke. `print()` zeichnet den
Text in den Zwischenspeicher, `writeScreen()` zeigt ihn an. Nach drei Sekunden folgt „ANTON“ auf dieselbe
Weise.

```cpp
for (uint8_t y=0; y<matrix.height(); y++) {
  for (uint8_t x=0; x< matrix.width(); x++) {
    matrix.setPixel(x, y);
  }
  matrix.writeScreen();
}
```

Hier stecken zwei `for`-Schleifen ineinander. Eine `for`-Schleife hat einen Startwert, eine Bedingung, unter
der sie weiterläuft, und einen Schritt. `y++` erhöht `y` nach jedem Durchlauf um 1. Die äußere Schleife geht
die 16 Zeilen durch, die innere die 24 Spalten einer Zeile. `setPixel(x, y)` schaltet eine LED im
Zwischenspeicher ein. Nach jeder fertigen Zeile zeigt `writeScreen()` den Stand an. Die Matrix füllt sich so
Zeile für Zeile von oben nach unten. Die zweite Schleife macht dasselbe mit `clrPixel()` und leert die Matrix
wieder.

Um beide Schleifen liegt eine weitere Schleife `for (uint8_t i=0; i<1; i++)`. Sie läuft genau einmal mit
`i = 0` und setzt die Drehung auf 0. Mit einer höheren Grenze würde sie das Füllen in weiteren Drehungen
wiederholen.

## small()

```cpp
matrix8.clear();
matrix8.drawBitmap(0, 0, smile_bmp, 8, 8, LED_ON);
matrix8.writeDisplay();
delay(2000);
```

`clear()` leert den Zwischenspeicher. `drawBitmap()` zeichnet den Smiley ab der linken oberen Ecke, 8 Pixel
breit und 8 Pixel hoch. Die Funktion liest das Array dabei aus dem Flash-Speicher. `writeDisplay()` zeigt das
Bild an, das zwei Sekunden stehen bleibt.

```cpp
matrix8.setTextWrap(false);
for (int8_t x=0; x>=-72; x--) {
  matrix8.clear();
  matrix8.setCursor(x,0);
  matrix8.print("     JAKOB");
  matrix8.writeDisplay();
  delay(100);
}
```

Diese Schleife erzeugt die Laufschrift. `int8_t` ist eine ganze Zahl mit Vorzeichen von -128 bis 127, sie
kann also negativ werden. `x--` verringert `x` nach jedem Durchlauf um 1.

Der Text hat zehn Zeichen zu je 6 Pixeln, also 60 Pixel. In jedem Durchlauf zeichnet der Sketch ihn ein Pixel
weiter links. Bei negativem `x` beginnt der Text links außerhalb der Matrix, und nur ein Ausschnitt von 8
Pixeln ist zu sehen. `setTextWrap(false)` verhindert, dass der Rest in eine neue Zeile rutscht. Die fünf
Leerzeichen am Anfang sorgen dafür, dass der Name von rechts hereinläuft. Nach 73 Schritten zu je 100
Millisekunden ist er links verschwunden.

Nach zwei Sekunden Pause läuft „ANTON“ auf dieselbe Weise durch, diesmal ab `x = 7`. Zum Schluss setzt der
Sketch die Drehung zurück und leert den Zwischenspeicher.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| `setup()` / `loop()` | Pflichtfunktionen jedes Sketches, einmal beim Start bzw. immer wieder |
| `uint8_t`, `int8_t` | ganze Zahl mit 8 Bit ohne Vorzeichen (0 bis 255) bzw. mit Vorzeichen (-128 bis 127) |
| `#define`, `const` | fester Wert mit Namen |
| Array | Reihe von Werten gleichen Typs |
| Binärzahl | Zahl aus Nullen und Einsen, z. B. `B00111100` |
| `PROGMEM` | legt Daten im Flash-Speicher statt im RAM ab |
| Bitmap | Bild aus einzelnen Punkten, hier ein Bit pro LED |
| Zwischenspeicher | Bild im Arduino, das erst `writeScreen()` bzw. `writeDisplay()` anzeigt |
| verschachtelte Schleifen | Schleife in einer Schleife, z. B. für Zeilen und Spalten |
| I2C | Bus mit zwei Leitungen (SDA, SCL) für mehrere Bausteine mit eigener Adresse |
