# lcd-4lines-serial-button: So funktioniert der Code

Der Sketch schreibt Textzeilen vom PC auf ein 20x4-LCD, zeigt auf Wunsch Datum und Uhrzeit einer RTC und
schaltet die Beleuchtung per Taster. Bedienung und Verkabelung beschreibt
[lcd-4lines-serial-button.md](lcd-4lines-serial-button.md).

## Überblick

Jeder Arduino-Sketch hat zwei Pflichtfunktionen. `setup()` läuft einmal nach dem Einschalten, `loop()` ruft
der Arduino danach immer wieder auf. Eine Funktion ist ein benannter Block aus Befehlen, den andere Stellen im
Code über seinen Namen starten.

Ein Durchlauf von `loop()` macht hier Folgendes:

1. Er liest den Taster.
2. Liegt eine fertige Textzeile vor, wertet er sie aus (`checkLCD()`). Sonst sammelt er die neu angekommenen
   Zeichen von der seriellen Schnittstelle.
3. Hat sich der Taster seit dem letzten Durchlauf geändert und ist jetzt gedrückt, schaltet er zwischen
   „Licht an“ und „LCD löschen, Licht aus“ um.
4. Er wartet 100 ms.

## Bibliotheken und Objekte

```cpp
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "DS1307.h"

LiquidCrystal_I2C lcd(0x27, 20, 4);
DS1307 clock;
```

`#include` bindet eine Bibliothek ein, also fertigen Code von anderen Entwicklern.

* `Wire.h` gehört zum Arduino und spricht den I2C-Bus an. I2C ist eine Verbindung über zwei Leitungen (SDA für
  Daten, SCL für den Takt), an der mehrere Bausteine mit je eigener Adresse hängen. LCD und Uhr teilen sich
  diesen Bus.
* `LiquidCrystal_I2C.h` steuert ein LCD mit I2C-Adapter. `lcd(0x27, 20, 4)` legt ein Objekt für das LCD an der
  Adresse `0x27` (eine Zahl im Hexadezimalsystem) mit 20 Zeichen und 4 Zeilen an.
* `DS1307.h` von Seeed Studio liest die Echtzeituhr DS1307. Eine RTC (Real Time Clock) ist ein Uhrenbaustein
  mit eigener Knopfzelle, der die Zeit auch ohne Strom am Arduino weiterzählt.

Ein Objekt bündelt Daten und Befehle für einen Baustein, aufgerufen mit einem Punkt, zum Beispiel
`lcd.clear()`.

## Globale Variablen

Variablen außerhalb jeder Funktion heißen global, alle Funktionen können sie lesen und ändern.

| Variable | Typ | Inhalt |
|---|---|---|
| `currentLine` | `uint8_t` | LCD-Zeile, in die der nächste Text kommt (0 bis 3) |
| `buttonPin` | `const int` | Pin des Tasters, D4 |
| `lastBtnState` | `uint8_t` | Tasterzustand beim letzten Durchlauf |
| `clicked` | `bool` | `true`, wenn das Licht an sein soll |
| `bufferReady` | `bool` | `true`, wenn eine fertige Zeile auf Auswertung wartet |
| `bufferCounter` | `uint8_t` | Zahl der bisher gesammelten Zeichen |
| `stringbuffer` | `char[21]` | Puffer für eine Zeile, 20 Zeichen plus Endezeichen |

Der Datentyp legt fest, welche Werte in eine Variable passen. `uint8_t` ist eine ganze Zahl von 0 bis 255,
`int` eine ganze Zahl mit Vorzeichen, `bool` kennt nur `true` und `false`. `const` kennzeichnet einen Wert, der
sich nicht ändert. `char` ist ein einzelnes Zeichen, `char[21]` ein Array aus 21 Zeichen. Ein Array ist eine
Reihe von Werten gleichen Typs unter einem Namen, die Plätze haben die Nummern 0 bis 20.

Ein Text endet in C immer mit dem unsichtbaren Zeichen `'\0'`. Deshalb braucht eine LCD-Zeile mit 20 Zeichen
einen Puffer mit 21 Plätzen.

## setup()

```cpp
Serial.begin(9600);
lcd.init();
pinMode(buttonPin, INPUT);

bool settime = false;
clock.begin();
if (settime) {
  clock.fillByYMD(2022, 1, 12);
  clock.fillByHMS(17, 12, 0);
  clock.fillDayOfWeek(WED);
  clock.setTime();
}
```

`Serial.begin(9600)` startet die serielle Schnittstelle zum PC mit 9600 Baud. `lcd.init()` schaltet das LCD
ein, die Beleuchtung bleibt aus. `pinMode(buttonPin, INPUT)` macht D4 zu einem Eingang.

`settime` ist eine lokale Variable, die nur innerhalb von `setup()` existiert. Steht sie auf `true`, schreibt
der Sketch das eingetragene Datum und die Uhrzeit in die RTC. Normalerweise ist sie `false`, und die Uhr läuft
mit der gespeicherten Zeit weiter.

## Zeichen sammeln

```cpp
} else while (Serial.available() && !bufferReady)
  {
    char c = Serial.read();
    bool lineEnd = (c == '\n') || (c == '\r');
    if (lineEnd && bufferCounter == 0) continue;
    if (!lineEnd) stringbuffer[bufferCounter++] = c;
    if (lineEnd || (bufferCounter == sizeof(stringbuffer) - 1))
    {
      ...
      bufferReady = true;
    }
  }
```

`Serial.available()` gibt an, wie viele Zeichen vom PC angekommen und noch nicht gelesen sind. Die
`while`-Schleife läuft, solange Zeichen da sind und noch keine fertige Zeile wartet. `&&` heißt „und“, `!` dreht
einen Wahrheitswert um. `Serial.read()` holt das nächste Zeichen.

`'\n'` und `'\r'` sind die Steuerzeichen für das Zeilenende, die der serielle Monitor beim Abschicken anhängt.
`||` heißt „oder“. Ein Zeilenende ohne vorherige Zeichen überspringt der Code mit `continue`, das beginnt
sofort den nächsten Schleifendurchlauf. So erzeugen leere Zeilen und das zweite Zeichen von `"\r\n"` keine
leere Ausgabe.

Alle anderen Zeichen kommen in den Puffer. `stringbuffer[bufferCounter++] = c` schreibt das Zeichen an die
Stelle `bufferCounter` und erhöht den Zähler danach um 1. `sizeof(stringbuffer)` ist die Größe des Puffers in
Byte, hier 21. Die Zeile ist fertig, wenn ein Zeilenende kommt oder 20 Zeichen beisammen sind.

```cpp
for (int i = bufferCounter; i < sizeof(stringbuffer) - 1; i++) {
  stringbuffer[i] = ' ';
}
stringbuffer[sizeof(stringbuffer) - 1] = '\0';
```

Die `for`-Schleife füllt den Rest des Puffers mit Leerzeichen. Sie zählt `i` von `bufferCounter` bis 19 hoch.
Die Leerzeichen überschreiben auf dem LCD die Reste eines älteren Textes in derselben Zeile. Ganz am Ende steht
das Endezeichen. Danach setzt der Code `bufferCounter` zurück auf 0 und `bufferReady` auf `true`. Weil die
Schleife dann endet, bleibt die fertige Zeile unverändert, bis der nächste Durchlauf von `loop()` sie
auswertet.

## checkLCD()

```cpp
if (stringbuffer[0] == '#') {
  actionTime();
}
else if (stringbuffer[0] == '*') {
  actionDelete();
}
else if (stringbuffer[0] == '+') {
  actionLight();
}
else {
  writeToLCD(stringbuffer, true);
}
```

Das erste Zeichen der Zeile entscheidet, was passiert. `==` vergleicht zwei Werte. Die Kette aus `if`,
`else if` und `else` prüft die Bedingungen der Reihe nach und führt nur den ersten passenden Zweig aus. Fängt
die Zeile mit keinem der drei Steuerzeichen an, kommt sie als Text auf das LCD.

## Die Aktionen

`actionLight()` setzt `clicked` auf `true` und schaltet die Beleuchtung ein.

`actionDelete()` setzt `currentLine` auf 0 und `clicked` auf `false`, löscht das LCD und schaltet die
Beleuchtung aus.

`actionTime()` liest die RTC und schreibt Datum und Uhrzeit in zwei Zeilen:

```cpp
clock.getTime();
char datebuffer[16];
sprintf(datebuffer, "%d.%d.%d", days, month, year);
```

`clock.getTime()` holt die aktuelle Zeit aus dem Baustein, danach stehen die Werte in `clock.hour`,
`clock.minute` und so weiter. `sprintf()` baut daraus einen Text. Jedes `%d` im Muster ersetzt die Funktion
durch die nächste Zahl aus der Liste. Das Jahr liefert die Bibliothek zweistellig, führende Nullen gibt es
nicht. Aus dem 5. März 2024 um 9:07 Uhr wird also `5.3.24` und `9:7`.

## writeToLCD()

```cpp
void writeToLCD(String text, bool withserial) {
  if (withserial) {
    Serial.println(text);
  }
  if (currentLine > 3) {
    lcd.clear();
    currentLine = 0;
  }
  lcd.setCursor(0, currentLine);
  lcd.print(text);
  currentLine++;
}
```

Die Funktion bekommt zwei Parameter, den Text als `String` (eine Zeichenkette) und einen Wahrheitswert. Ist
`withserial` gesetzt, geht der Text auch an den PC zurück. Alle Aufrufe im Sketch übergeben `true`.

Sind schon alle vier Zeilen belegt, löscht die Funktion das LCD und beginnt wieder oben. Dann setzt sie den
Cursor an den Anfang der Zeile `currentLine`, schreibt den Text und rückt `currentLine` eine Zeile weiter.

## Der Taster

```cpp
uint8_t state = digitalRead(buttonPin);
...
if (state != lastBtnState) {
  lastBtnState = state;
  if (state == HIGH) {
    clicked = !clicked;
    Serial.println("Button pressed!");
    clearLCD();
  }
}
delay(100);
```

`digitalRead()` liefert `HIGH`, wenn der Taster gedrückt ist, sonst `LOW`. Der Sketch reagiert nur auf den
Wechsel von nicht gedrückt zu gedrückt. Dafür vergleicht er den aktuellen Zustand mit `lastBtnState`. `!=`
heißt „ungleich“. Wer den Taster festhält, löst also nur einen Wechsel aus.

Ein mechanischer Taster prellt. Beim Drücken schließt und öffnet der Kontakt einige Millisekunden lang
mehrmals, bevor er ruhig bleibt. Das `delay(100)` am Ende von `loop()` sorgt dafür, dass der Sketch den Taster
nur alle 100 ms liest. Das Prellen ist bis dahin vorbei, ein Druck zählt also einmal. Diese Art der Entprellung
ist einfach, verzögert aber auch das Lesen der seriellen Zeichen.

`clicked = !clicked` kehrt den Wert um. `clearLCD()` ruft dann `actionLight()` auf, wenn `clicked` jetzt
`true` ist, und sonst `actionDelete()`.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| Array | mehrere Werte gleichen Typs unter einem Namen, angesprochen über eine Nummer ab 0 |
| Entprellen | verhindert, dass das Flattern eines Tasterkontakts als mehrere Drücke zählt |
| Endezeichen `'\0'` | markiert in C das Ende eines Textes |
| Funktion | benannter Block aus Befehlen, der über seinen Namen aufgerufen wird |
| globale Variable | Variable außerhalb jeder Funktion, überall im Sketch sichtbar |
| I2C | Bus mit zwei Leitungen (SDA, SCL) für mehrere Bausteine mit eigener Adresse |
| lokale Variable | Variable innerhalb einer Funktion, nur dort sichtbar |
| Objekt | bündelt Daten und Befehle für einen Baustein, Aufruf mit Punkt |
| RTC | Uhrenbaustein mit Batterie, der die Zeit auch ohne Strom weiterzählt |
| serielle Schnittstelle | Textverbindung zwischen Arduino und PC über USB |
| `sprintf()` | baut aus einem Muster und Werten einen Text |
| `String` | Zeichenkette, die ihre Länge selbst verwaltet |
