# empty: So funktioniert der Code

Der Sketch steuert nichts an. Er enthält nur die zwei Funktionen, die jeder Arduino-Sketch braucht, und ist die
Vorlage für neue Programme. Mehr dazu steht in [empty.md](empty.md).

## Der Code

```cpp
void setup() {
  // put your setup code here, to run once:

}

void loop() {
  // put your main code here, to run repeatedly:

}
```

## Funktionen

Eine Funktion ist ein benanntes Stück Code. Sie beginnt mit dem Typ ihres Ergebnisses, hier `void`. Das
bedeutet, dass die Funktion kein Ergebnis zurückgibt. Danach folgen der Name und ein Paar runder Klammern. In
den Klammern könnten Werte stehen, die die Funktion beim Aufruf bekommt. Hier sind sie leer. Der Inhalt der
Funktion steht zwischen den geschweiften Klammern `{` und `}`.

Zeilen, die mit `//` beginnen, sind Kommentare. Der Compiler überspringt sie, sie sind nur für Menschen
gedacht.

## `setup()` und `loop()`

Ein Arduino-Sketch hat kein `main()` wie ein gewöhnliches C++-Programm. Das Arduino-System bringt sein eigenes
`main()` mit und ruft daraus die beiden Funktionen auf:

| Funktion | Wann sie läuft | Typischer Inhalt |
|---|---|---|
| `setup()` | einmal nach dem Einschalten, nach dem Hochladen und nach einem Reset | Pins einstellen (`pinMode`), die serielle Schnittstelle starten (`Serial.begin`), Displays und Sensoren einrichten |
| `loop()` | danach immer wieder, solange der Arduino Strom hat | Sensoren lesen, Taster abfragen, Ausgaben schalten |

Endet `loop()`, ruft das System sie sofort wieder auf. Fehlt eine der beiden Funktionen, bricht der Compiler mit
einem Fehler ab. Deshalb müssen beide da sein, auch wenn sie leer sind.

## Darauf aufbauen

Ein neuer Sketch füllt die beiden Funktionen. Ein Beispiel, das die eingebaute LED einmal pro Sekunde blinken
lässt:

```cpp
void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
}

void loop() {
  digitalWrite(LED_BUILTIN, HIGH);
  delay(500);
  digitalWrite(LED_BUILTIN, LOW);
  delay(500);
}
```

Bibliotheken bindet man mit `#include` ganz oben ein, noch vor `setup()`. Variablen, die beide Funktionen
brauchen, stehen ebenfalls dort, außerhalb der Funktionen. Eigene Funktionen schreibt man nach demselben Muster
wie `setup()` und `loop()` darunter.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| Sketch | ein Arduino-Programm, gespeichert als `.ino`-Datei in einem gleichnamigen Ordner |
| Funktion | benanntes Stück Code, das man mit seinem Namen aufruft |
| `void` | die Funktion gibt kein Ergebnis zurück |
| Kommentar | Text nach `//`, den der Compiler überspringt |
