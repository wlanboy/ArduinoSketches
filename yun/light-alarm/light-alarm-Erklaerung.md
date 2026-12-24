# light-alarm: So funktioniert der Code

Der Sketch überwacht die Helligkeit und löst Alarm aus, wenn es hell wird. Bedienung und
Verkabelung beschreibt [light-alarm.md](light-alarm.md).

## Überblick

Der Ablauf in `loop()`:

1. Die Helligkeit 20 Millisekunden lang messen.
2. Die beiden Taster und die serielle Konsole abfragen und bei Bedarf den Zustand wechseln.
3. Ist der Alarm scharf, die Helligkeit mit der Schwelle vergleichen.
4. Die LEDs passend zum Zustand schalten und bei eingeschaltetem Alarm einmal pro Sekunde den
   Lichtwert ausgeben.

## Die vier Zustände

```cpp
enum State : uint8_t { DISARMED, ARMING, ARMED, ALARM };

State state = DISARMED;
```

`enum` legt eine Liste von Namen fest. Die Variable `state` enthält immer genau einen davon. `uint8_t`
bedeutet, dass sie dafür ein Byte Speicher belegt.

| Zustand | Bedeutung | Nächster Zustand |
|---|---|---|
| `DISARMED` | Alarm aus | `ARMING` nach Druck auf D2 oder `#` |
| `ARMING` | 3 Sekunden Wartezeit | `ARMED` nach Ablauf der Zeit |
| `ARMED` | Alarm scharf | `ALARM` ab einem Lichtwert von 100 |
| `ALARM` | Alarm ausgelöst | `ARMED`, wenn der Lichtwert unter 30 fällt |

Der Taster an D3 führt aus jedem Zustand zurück zu `DISARMED`, ebenso das Zeichen `#` über die
serielle Konsole.

## Taster mit Pullup

```cpp
pinMode(ARM_PIN, INPUT_PULLUP);
```

Ein offener Eingang liefert zufällige Werte. `INPUT_PULLUP` verbindet den Pin im Arduino über einen Widerstand
mit 5 Volt, er liest dann `HIGH`. Der gedrückte Taster verbindet den Pin mit GND, dann liest er `LOW`. Deshalb
prüft der Sketch auf `LOW`:

```cpp
bool armPressed = digitalRead(ARM_PIN) == LOW;
bool disarmPressed = digitalRead(DISARM_PIN) == LOW;
```

Beide Variablen sind wahr, solange der jeweilige Taster gedrückt ist. Danach entscheidet der Sketch, ob der
Zustand wechselt:

```cpp
if (disarmPressed || (toggle && state != DISARMED)) {
  if (state != DISARMED) {
    setState(DISARMED);
  }
} else if (state == DISARMED && (toggle || armPressed)) {
  setState(ARMING);
}
```

`toggle` ist wahr, wenn über die serielle Konsole gerade ein `#` angekommen ist:

```cpp
bool toggle = Serial.read() == '#';
```

`Serial.read()` holt ein empfangenes Zeichen ab. Ist der Alarm aus, wirkt `#` wie der Taster an D2, sonst wie
der Taster an D3.

Der Taster zum Ausschalten steht zuerst in der Abfrage und gewinnt, wenn beide gedrückt sind.

Die Kontakte eines Tasters prellen, sie öffnen und schließen beim Drücken einige Male in wenigen
Millisekunden. Der Sketch liest die Taster nur alle 20 Millisekunden und bemerkt das meist nicht. Außerdem führt
jeder Taster nur in einen festen Zustand, und mehrfaches Auslösen ändert daran nichts.

## Licht messen

```cpp
while (millis() - start < MEASURE_MS) {
  sum += analogRead(LIGHT_PIN);
  count++;
}
return sum / count;
```

`analogRead()` macht aus der Spannung am Sensor eine Zahl von 0 (dunkel) bis 1023. `millis()` liefert die
Millisekunden seit dem Start. Die Schleife sammelt 20 Millisekunden lang Messwerte und gibt den Mittelwert
zurück.

Lampen am Stromnetz mit 50 Hz flackern 100-mal pro Sekunde. In 20 Millisekunden passen genau zwei
Schwankungen, die sich im Mittelwert ausgleichen.

## Scharf schalten

```cpp
if (state == ARMING && millis() - stateSince >= ARM_DELAY_MS) {
  setState(ARMED);
}
```

`setState()` speichert bei jedem Wechsel den Zeitpunkt in `stateSince`. Sind seitdem 3 Sekunden vergangen, ist
der Alarm scharf. In der Wartezeit lässt sich das Licht ausmachen.

## Licht prüfen

```cpp
if (state == ARMED && light >= THRESHOLD) {
  setState(ALARM);
} else if (state == ALARM && light < DARK_THRESHOLD) {
  Serial.println(F("Licht ist aus, ALARM beendet"));
  setState(ARMED);
}
```

`THRESHOLD` ist 100. Ist der Alarm scharf und der Lichtwert mindestens so groß, löst der Sketch Alarm aus.
Dunkelheit ergibt kleine Werte und löst nichts aus.

`DARK_THRESHOLD` ist 30. Fällt der Lichtwert bei ausgelöstem Alarm darunter, wechselt der Sketch zurück zu
`ARMED`. Zwischen 30 und 99 bleibt der Zustand, wie er ist. Mit nur einer Schwelle würde der Alarm ständig an-
und ausgehen, wenn der Lichtwert um 100 schwankt.

## LEDs

```cpp
bool blinkOn = (millis() - stateSince) / BLINK_MS % 2 == 0;
digitalWrite(GREEN_PIN, state == ARMED || (state == ARMING && blinkOn));
digitalWrite(RED_PIN, state == ALARM && blinkOn);
```

Die Zeit seit dem letzten Wechsel, geteilt durch 250, zählt die Viertelsekunden. `% 2` ist der Rest beim
Teilen durch 2, also abwechselnd 0 und 1. `blinkOn` wechselt dadurch alle 250 Millisekunden zwischen wahr und
falsch. `||` bedeutet „oder“, `&&` bedeutet „und“.

Der Sketch benutzt kein `delay()`. Er fragt die Taster deshalb auch während des Blinkens ab.

## Meldungen über die serielle Schnittstelle

`setState()` gibt jeden Wechsel des Zustands sofort aus. Ist der Alarm an, schreibt `printLight()` zusätzlich
einmal pro Sekunde den Zustand und den Lichtwert:

```cpp
if (state != ARMED && state != ALARM) {
  return;
}
```

`!=` bedeutet „ungleich“. Ist der Alarm aus oder noch in der Wartezeit, beendet `return` die Funktion, bevor
sie etwas ausgibt. Sonst folgt die Meldung:

```cpp
Serial.print(state == ALARM ? F("ALARM durch Licht, ") : F("Alarm an, "));
```

Der Ausdruck mit `?` und `:` wählt den ersten Text, wenn die Bedingung stimmt, sonst den zweiten. `F()` lässt
den Text im Programmspeicher und spart so Arbeitsspeicher.

Tastendrücke meldet `printButtons()`:

```cpp
if (armPressed && !armWasPressed) {
  Serial.println(F("Taster D2 (an) gedrueckt"));
}
```

`armWasPressed` enthält den Stand aus dem vorigen Durchlauf. Die Meldung erscheint nur, wenn der Taster jetzt
gedrückt ist und vorher nicht gedrückt war. Ohne diesen Vergleich käme sie beim Halten etwa 50-mal pro Sekunde.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| Zustand | die Situation, in der sich das Programm gerade befindet, zum Beispiel `ARMED` |
| Pullup | Widerstand, der einen offenen Eingang auf `HIGH` zieht |
| Schwelle | Lichtwert, bei dem der Alarm auslöst oder endet |
