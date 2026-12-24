# i2x-4lcd-button: So funktioniert der Code

Der Sketch zählt Tastendrücke und zeigt je nach Stand einen Namen und die Gesamtzahl auf einem LCD mit 20
Zeichen und 4 Zeilen. Bedienung und Verkabelung beschreibt [i2x-4lcd-button.md](i2x-4lcd-button.md).

## Überblick

Jeder Arduino-Sketch hat zwei Pflichtfunktionen. `setup()` läuft einmal nach dem Einschalten oder einem Reset.
`loop()` läuft danach immer wieder. Eine Funktion ist ein benannter Block aus Anweisungen, den andere Stellen
im Programm mit seinem Namen aufrufen.

`setup()` startet die serielle Schnittstelle und das LCD. `loop()` liest alle 100 Millisekunden den Taster.
Bei jedem neuen Druck erhöht der Sketch zwei Zähler und ruft `checkCounter()` auf, die das LCD neu beschreibt.

## Bibliotheken und Einstellungen

```cpp
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 20, 4);
const int buttonPin = 4;
```

`#include` bindet eine Bibliothek ein, also fertigen Code für eine bestimmte Aufgabe. `Wire.h` steuert den
I2C-Bus. Das ist eine Verbindung über zwei Leitungen (SDA für Daten, SCL für den Takt), an der mehrere
Bausteine mit eigener Adresse hängen können. `LiquidCrystal_I2C.h` steuert ein LCD, das über einen kleinen
I2C-Adapter angeschlossen ist.

Die nächste Zeile legt das Objekt `lcd` an. Ein Objekt fasst Daten und Funktionen für ein Gerät zusammen. Das
LCD hat die I2C-Adresse `0x27` (eine Hexadezimalzahl, dezimal 39), 20 Spalten und 4 Zeilen.

`const` bedeutet, dass sich der Wert im Programm nicht ändert. `int` ist eine ganze Zahl, auf dem Arduino Uno
von -32768 bis 32767. Der Taster hängt an Pin 4.

## Globale Variablen

```cpp
int counter = 0;
int global = 0;
static uint8_t lastBtnState = LOW;
```

Eine Variable ist ein benannter Speicherplatz für einen Wert. Diese hier stehen außerhalb jeder Funktion und
sind deshalb global. Alle Funktionen können sie nutzen, und sie behalten ihren Wert über alle Durchläufe von
`loop()`.

`counter` ist der Zyklus-Zähler, der bestimmt, welcher Name erscheint. `global` zählt alle Tastendrücke seit
dem Start. `lastBtnState` merkt sich, ob der Taster beim letzten Durchlauf gedrückt war. `uint8_t` ist eine
ganze Zahl von 0 bis 255. `LOW` steht für 0 Volt am Pin, `HIGH` für 5 Volt. `static` beschränkt die Variable
auf diese Datei, bei einem Sketch aus einer Datei ändert das nichts.

## setup()

```cpp
Serial.begin(9600);
lcd.init();
pinMode(buttonPin, INPUT);
```

`Serial.begin(9600)` startet die serielle Schnittstelle mit 9600 Baud. Darüber schickt der Arduino Text per
USB an den PC, der serielle Monitor der Arduino IDE zeigt ihn an.

`lcd.init()` startet das LCD. Die Hintergrundbeleuchtung bleibt dabei aus. `pinMode(buttonPin, INPUT)` macht
den Tasterpin zum Eingang, an dem der Arduino die Spannung liest.

## loop()

```cpp
uint8_t state = digitalRead(buttonPin);

if (state != lastBtnState) {
  lastBtnState = state;
  if (state == HIGH) {
    Serial.println("Button pressed!");
    counter++;
    global++;
    checkCounter();
  }
}
delay(100);
```

`digitalRead()` liefert `HIGH`, wenn der Taster gedrückt ist, sonst `LOW`. Der Sketch reagiert nur auf den
Wechsel. `!=` heißt „ungleich“. Hat sich der Zustand geändert und ist er jetzt `HIGH`, wurde der Taster gerade
gedrückt. Dann meldet der Sketch das an den PC, erhöht beide Zähler mit `++` um 1 und ruft `checkCounter()`
auf. Wer den Taster festhält, löst nur einen Zählschritt aus.

`delay(100)` wartet 100 Millisekunden bis zur nächsten Abfrage. Das blendet das Prellen des Tasters aus. Ein
mechanischer Kontakt springt beim Drücken einige Millisekunden hin und her. Ohne Pause würde der Sketch das
als mehrere Drücke zählen.

## checkCounter()

```cpp
lcd.backlight();
lcd.clear();
```

Zuerst schaltet die Funktion die Beleuchtung ein und löscht das LCD. Beim ersten Tastendruck geht damit das
Licht an.

```cpp
if (counter == 1)
{
  lcd.setCursor(0, 0);
}
else if (counter == 2)
{
  lcd.setCursor(0, 0);
  lcd.print("JAKOB");
}
else if (counter == 3)
...
else {
  counter = 0;
}
```

Danach entscheidet `counter`, was erscheint. `lcd.setCursor(spalte, zeile)` setzt die Schreibposition, beide
Werte zählen ab 0. `lcd.print()` schreibt Text ab dieser Position.

| `counter` | Anzeige |
|---|---|
| 1 | kein Name |
| 2 und 3 | „JAKOB“ in Zeile 0 |
| 4 | „ANTON“ in Zeile 1 |
| 5 | „PAPA“ in Zeile 2 |
| 6 | kein Name, `counter` wird auf 0 gesetzt |

Die Prüfungen hängen mit `else if` aneinander. Der Sketch prüft sie der Reihe nach und führt nur den ersten
passenden Zweig aus. Passt keiner, läuft der `else`-Zweig am Ende. Das passiert bei `counter == 6`. Der
Sketch setzt `counter` dann auf 0, beim nächsten Druck wird daraus 1, und der Zyklus beginnt von vorn. Bei
`counter == 1` setzt der Zweig nur die Schreibposition und schreibt keinen Namen.

```cpp
lcd.setCursor(0, 3);
lcd.print(global);
```

Zum Schluss schreibt die Funktion die Gesamtzahl der Tastendrücke in die unterste Zeile.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| `setup()` / `loop()` | Pflichtfunktionen jedes Sketches, einmal beim Start bzw. immer wieder |
| Variable | benannter Speicherplatz für einen Wert |
| `int`, `uint8_t` | ganze Zahl mit 16 Bit mit Vorzeichen bzw. 8 Bit ohne Vorzeichen |
| `const` | fester Wert, der sich im Programm nicht ändert |
| `#include` | bindet eine Bibliothek ein |
| HIGH / LOW | Spannung am Pin, etwa 5 V bzw. 0 V |
| `if` / `else if` / `else` | Verzweigung, nur der erste passende Zweig läuft |
| Entprellen | Prellen eines mechanischen Kontakts ausblenden |
| I2C | Bus mit zwei Leitungen (SDA, SCL) für mehrere Bausteine mit eigener Adresse |
| serielle Schnittstelle | Textverbindung zwischen Arduino und PC über USB |
