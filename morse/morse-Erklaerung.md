# Morse: So funktioniert der Code

Der Sketch übersetzt Text in Morsezeichen und umgekehrt. Bedienung und Verkabelung beschreibt
[morse.md](morse.md).

## Überblick

Beim Morsen besteht jeder Buchstabe aus kurzen und langen Signalen, Punkten und Strichen. Alle Zeiten leiten
sich aus einer Einheit ab:

| Element | Dauer |
|---|---|
| Punkt | 1 Einheit |
| Strich | 3 Einheiten |
| Pause zwischen Zeichen eines Buchstabens | 1 Einheit |
| Pause zwischen Buchstaben | 3 Einheiten |
| Pause zwischen Wörtern | 7 Einheiten |

`EINHEIT` steht oben im Sketch und ist 150 Millisekunden. Ein kleinerer Wert macht das Morsen schneller.

## Die Tabellen

```cpp
const char* BUCHSTABEN[] = { ".-", "-...", ... };
const char* ZIFFERN[] = { "-----", ".----", ... };
```

Jeder Eintrag ist ein Text aus Punkten und Strichen. `BUCHSTABEN[0]` ist das A, `BUCHSTABEN[1]` das B und so
weiter. Deshalb findet der Sketch den Code für einen Buchstaben mit `c - 'A'`. Ein Zeichen ist in Wahrheit eine
Zahl, und die Buchstaben A bis Z stehen in dieser Zahlenfolge direkt hintereinander. `'C' - 'A'` ergibt 2.
`toupper()` macht aus Kleinbuchstaben vorher Großbuchstaben. Bei den Ziffern funktioniert `c - '0'` genauso.

## Senden: `morseText()`

Die Funktion geht den Text Zeichen für Zeichen durch. Für jedes Zeichen holt `morseCode()` den Code aus der
Tabelle. Für jeden Punkt oder Strich ruft sie `signal()` mit der passenden Dauer auf. `signal()` schaltet
Buzzer und LED ein, wartet, schaltet sie aus und hängt eine Einheit Pause an.

Nach dem Buchstaben fehlen noch zwei Einheiten bis zu den drei Einheiten Pause. Bei einem Leerzeichen kommen
vier Einheiten dazu, denn davor liegen schon drei. Das ergibt zusammen sieben.

`tone(BUZZER, 700)` erzeugt am Pin einen Ton mit 700 Hertz, `noTone()` schaltet ihn ab. Dazu braucht der Sketch
keine eigene Schleife.

## Tasten: `tasten()`

Die Funktion läuft bei jedem Durchlauf von `loop()` und kommt ohne `delay()` aus. Sie merkt sich in
`ereignisAm`, wann sich der Taster zuletzt geändert hat. Dabei hilft `millis()`, die Zeit seit dem Einschalten.

- Ist der Taster gedrückt, gehen Ton und LED an.
- Beim Loslassen misst die Funktion, wie lange er gedrückt war. Unter zwei Einheiten hängt sie einen
  `.` an `eingabe` an, sonst einen `-`.
- Nach drei Einheiten ohne Druck schlägt `dekodiere()` die gesammelten Zeichen in den Tabellen
  nach und gibt den Buchstaben aus. Findet es nichts, erscheint ein `?`. Nach sieben Einheiten folgt ein
  Leerzeichen.

Die 20 Millisekunden `delay(20)` bei einer Änderung entprellen den Taster. Mechanische Taster schließen nicht
sauber, sondern „prellen“ einige Millisekunden lang zwischen an und aus. Ohne die Pause würde ein Druck
mehrfach zählen.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| `const` | Wert, der sich nach dem Start nicht mehr ändert |
| `String` | Arduino-Datentyp für Text, der sich verändern lässt |
| `tone()`, `noTone()` | Ton an einem Pin ein- und ausschalten |
| `Serial.readStringUntil('\n')` | liest Text von der Konsole bis zum Zeilenende |
| Entprellen | kurzes Warten, bis ein Taster nicht mehr zwischen an und aus schwankt |
