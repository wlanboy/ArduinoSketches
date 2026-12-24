# 2buttons-3leds: So funktioniert der Code

Der Sketch schaltet mit zwei Tastern zwischen einer roten, einer grünen und einer blauen LED weiter. Bedienung
und Verkabelung beschreibt [2buttons-3leds.md](2buttons-3leds.md).

## Überblick

Jeder Arduino-Sketch hat zwei Pflichtfunktionen. `setup()` läuft einmal nach dem Einschalten oder einem Reset.
`loop()` läuft danach immer wieder. Eine Funktion ist ein benannter Block aus Anweisungen, den andere Stellen
im Programm mit seinem Namen aufrufen.

`setup()` legt fest, welche Pins Eingänge und welche Ausgänge sind. `loop()` liest alle 100 Millisekunden
beide Taster. Wird ein Taster gerade gedrückt, ändert der Sketch einen Zähler und ruft `checkLED()` auf. Diese
Funktion schaltet je nach Zählerstand eine LED ein und die anderen aus.

## Einstellungen

```cpp
const uint8_t buttonPin = 6;
const uint8_t buttonPin2 = 7;
const uint8_t buzzer = 5;

const uint8_t ledred = 2;
const uint8_t ledgreen = 3;
const uint8_t ledblue = 4;
```

Diese Zeilen geben den Pins Namen. `const` bedeutet, dass sich der Wert im Programm nicht ändert. `uint8_t`
ist eine ganze Zahl ohne Vorzeichen mit 8 Bit, also von 0 bis 255. Im übrigen Code steht dann `ledred` statt
`2`. Wer eine LED an einen anderen Pin steckt, ändert nur diese Zeile.

## Globale Variablen

```cpp
static uint8_t lastBtnState = LOW;
static uint8_t lastBtnState2 = LOW;

uint8_t global = 4;
bool buzzeron = false;
```

Eine Variable ist ein benannter Speicherplatz für einen Wert. Diese hier stehen außerhalb jeder Funktion und
heißen deshalb global. Alle Funktionen können sie lesen und ändern, und sie behalten ihren Wert über alle
Durchläufe von `loop()`. `static` beschränkt die Variable auf diese Datei. Bei einem Sketch aus einer
einzigen Datei ändert das nichts.

`lastBtnState` und `lastBtnState2` merken sich, ob der jeweilige Taster beim letzten Durchlauf gedrückt war.
`LOW` steht für 0 Volt am Pin, `HIGH` für 5 Volt.

`global` ist der Zähler, der bestimmt, welche LED leuchtet. Er startet bei 4. `bool` ist ein Wahrheitswert mit
den Werten `true` (wahr) und `false` (falsch). `buzzeron` legt fest, ob der Buzzer piepen darf. Er steht auf
`false`, der Buzzer bleibt also still.

Die Variablen `red`, `green` und `blue` legt der Sketch an, benutzt sie aber nicht.

## setup()

```cpp
Serial.begin(9600);
pinMode(buttonPin, INPUT);
pinMode(buttonPin2, INPUT);
pinMode(ledred, OUTPUT);
...
```

`Serial.begin(9600)` startet die serielle Schnittstelle mit 9600 Baud. Der Sketch sendet darüber allerdings
nichts.

`pinMode()` legt fest, wie ein Pin arbeitet. Bei `INPUT` liest der Arduino die Spannung am Pin, bei `OUTPUT`
legt er selbst 0 oder 5 Volt an. Die Taster sind Eingänge, LEDs und Buzzer sind Ausgänge.

## loop()

```cpp
uint8_t state = digitalRead(buttonPin);
uint8_t state2 = digitalRead(buttonPin2);

if (state != lastBtnState) {
  lastBtnState = state;
  if (state == HIGH) {
    global++;
    checkLED();
  }
}
```

`digitalRead()` liefert `HIGH`, wenn der Taster gedrückt ist, sonst `LOW`. `state` und `state2` sind lokale
Variablen. Sie gelten nur innerhalb dieses Durchlaufs von `loop()`.

Der Sketch reagiert nicht auf den Zustand „gedrückt“, sondern auf den Wechsel. `!=` heißt „ungleich“. Hat sich
der Zustand seit dem letzten Durchlauf geändert, merkt sich der Sketch den neuen Wert. Ist er `HIGH`, wurde
der Taster gerade gedrückt. Dann erhöht `global++` den Zähler um 1, und `checkLED()` aktualisiert die LEDs.
Hält man den Taster fest, zählt der Sketch trotzdem nur einmal.

Für Taster 2 läuft dasselbe ab, nur verringert `global--` den Zähler um 1. Die Bedingung `global > 0`
verhindert, dass der Zähler unter 0 fällt. Bei einer Zahl ohne Vorzeichen würde 0 minus 1 sonst 255 ergeben.

```cpp
delay(100);
```

`delay(100)` hält das Programm 100 Millisekunden an. Das ist eine einfache Form der Entprellung. Ein
mechanischer Taster schließt nicht sauber, sein Kontakt springt beim Drücken einige Millisekunden lang hin
und her. Ohne Pause würde der Sketch dieses Prellen als mehrere Tastendrücke zählen. Mit 100 ms Abstand
zwischen den Abfragen ist das Prellen beim nächsten Lesen vorbei.

## checkLED()

```cpp
uint8_t mod = global % 4;
if (mod == 0) {
  digitalWrite(ledgreen, HIGH);
}
else {
  digitalWrite(ledgreen, LOW);
}
```

`%` liefert den Rest einer ganzzahligen Division. `global % 4` ergibt immer 0, 1, 2 oder 3, egal wie groß der
Zähler wird. So wiederholt sich die Reihenfolge alle vier Tastendrücke.

`digitalWrite()` legt an einem Ausgang `HIGH` (LED an) oder `LOW` (LED aus) an. Für jede LED entscheidet ein
`if`/`else`, ob sie leuchtet. Bei Rest 0 leuchtet Grün, bei 1 Rot und bei 2 Blau. Bei Rest 3 trifft keine
Bedingung zu, und alle LEDs sind aus.

```cpp
if (buzzeron) {
  digitalWrite(buzzer, HIGH);
  delay(150);
  digitalWrite(buzzer, LOW);
}
```

Dieser Block steht im Zweig für die blaue LED. Wäre `buzzeron` auf `true` gesetzt, würde der Buzzer 150
Millisekunden lang piepen, sobald Blau angeht.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| `setup()` / `loop()` | Pflichtfunktionen jedes Sketches, einmal beim Start bzw. immer wieder |
| Variable | benannter Speicherplatz für einen Wert, global oder lokal |
| `uint8_t` | ganze Zahl von 0 bis 255 |
| `bool` | Wahrheitswert, `true` oder `false` |
| `const` | fester Wert, der sich im Programm nicht ändert |
| HIGH / LOW | Spannung am Pin, etwa 5 V bzw. 0 V |
| `pinMode()` | legt einen Pin als Eingang oder Ausgang fest |
| `digitalRead()` / `digitalWrite()` | liest bzw. setzt den Zustand eines Pins |
| Flankenerkennung | Reaktion auf den Wechsel eines Zustands statt auf den Zustand selbst |
| Entprellen | Prellen eines mechanischen Kontakts ausblenden |
| `%` | Rest einer ganzzahligen Division |
