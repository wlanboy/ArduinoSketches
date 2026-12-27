# led-button: So funktioniert der Code

Der Sketch macht aus einem LED-Taster einen Lichtschalter. Verkabelung und Bedienung beschreibt
[led-button.md](led-button.md).

## Überblick

Jeder Arduino-Sketch hat zwei Pflichtfunktionen. `setup()` läuft einmal nach dem Einschalten oder einem Reset.
`loop()` läuft danach immer wieder, viele tausend Mal pro Sekunde.

Der Sketch soll bei jedem Druck umschalten. Dafür genügt es nicht, in `loop()` zu prüfen, ob der Taster gerade
gedrückt ist. Ein Druck dauert eine Zehntelsekunde oder länger, und in dieser Zeit läuft `loop()` hunderte Male.
Die LED würde also hunderte Male umschalten. Der Sketch muss deshalb den Moment erkennen, in dem der Taster
gedrückt wird.

## Konstanten und Variablen

```cpp
const int LED = 2;
const int TASTER = 3;
const int ENTPRELLEN = 50;
```

`const` heißt, dass sich der Wert nach dem Start nicht mehr ändert. Die Namen machen den Code lesbarer als die
bloßen Zahlen 2 und 3.

| Variable | Bedeutung |
|---|---|
| `an` | Leuchtet die LED gerade? |
| `vorher` | Zustand des Tasters beim letzten Durchlauf, am Anfang `HIGH` (losgelassen) |
| `gewechselt` | Zeitpunkt der letzten Änderung am Taster, in Millisekunden seit dem Start |
| `gezaehlt` | Hat der Sketch die letzte Änderung schon ausgewertet? |

## setup()

`pinMode(LED, OUTPUT)` macht den LED-Pin zum Ausgang. `pinMode(TASTER, INPUT)` macht den Taster-Pin zum
Eingang. Einen Pull-up im Arduino braucht der Sketch nicht, denn der Widerstand sitzt schon auf dem Modul.
`Serial.begin(9600)` startet die Verbindung zum seriellen Monitor.

## loop() und das Entprellen

Ein mechanischer Taster schließt nicht sauber. Beim Drücken springen die Kontakte einige Millisekunden lang hin
und her, der Pin wechselt also mehrmals schnell zwischen `HIGH` und `LOW`. Das nennt man Prellen.

Der Sketch löst das in zwei Schritten. Zuerst merkt er sich bei jeder Änderung die Uhrzeit:

```cpp
if (jetzt != vorher) {
  vorher = jetzt;
  gewechselt = millis();
  gezaehlt = false;
}
```

`millis()` liefert die Millisekunden seit dem Start. Solange der Taster prellt, setzt jede Änderung
`gewechselt` neu.

Im zweiten Schritt wertet er den Taster erst aus, wenn er länger als 50 ms ruhig war:

```cpp
if (!gezaehlt && millis() - gewechselt > ENTPRELLEN) {
  gezaehlt = true;
  if (jetzt == LOW) {
    an = !an;
    digitalWrite(LED, an);
  }
}
```

`gezaehlt` sorgt dafür, dass jede Änderung nur einmal zählt. `jetzt == LOW` prüft, ob der Taster gedrückt
wurde. Beim Loslassen ist der Pin `HIGH`, dann passiert nichts. `an = !an` dreht den Wert um, aus `true` wird
`false` und umgekehrt. `digitalWrite()` schreibt den neuen Wert an die LED.

Der Sketch kommt ohne `delay()` aus. Er könnte deshalb nebenher noch andere Aufgaben erledigen, zum Beispiel
einen zweiten Taster abfragen.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| `const` | Wert, der sich nach dem Start nicht mehr ändert |
| `bool` | Variable mit den Werten `true` und `false` |
| `millis()` | Millisekunden seit dem Start des Arduino |
| `!` | dreht einen Wahrheitswert um |
| Prellen | mehrfaches kurzes Schließen und Öffnen eines Tasters beim Drücken |
| Pull-up | Widerstand, der einen offenen Eingang auf `HIGH` hält |
