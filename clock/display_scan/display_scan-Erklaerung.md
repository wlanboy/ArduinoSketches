# display_scan: So funktioniert der Code

Der Sketch sucht an den Pins D2 bis D9 nach einem 7-Segment-Display mit dem Steuerchip TM1637 und schaltet
bei einem Treffer alle Segmente ein. Bedienung und Ausgabe beschreibt [display_scan.md](display_scan.md).

## Überblick

Jeder Arduino-Sketch hat zwei Pflichtfunktionen. `setup()` läuft einmal nach dem Einschalten. `loop()` läuft
danach immer wieder. Eine Funktion ist ein benannter Block aus Anweisungen, den andere Stellen im Programm mit
seinem Namen aufrufen.

Hier startet `setup()` nur die serielle Schnittstelle. `loop()` ruft `scan()` auf und wartet dann drei
Sekunden. `scan()` probiert jedes Paar benachbarter Pins in beiden Richtungen aus. Für jedes Paar spricht
`probe()` den TM1637 an und prüft, ob er antwortet.

Der Sketch kommt ohne Bibliothek aus. Er erzeugt die Signale für den TM1637 selbst, Bit für Bit. Das ist
mühsamer als mit einer Bibliothek, aber nur so kann er beliebige Pins ausprobieren und erkennen, ob der Chip
antwortet.

## Wie der TM1637 Daten empfängt

Der TM1637 hat zwei Leitungen. CLK ist der Takt, DIO trägt die Daten. Eine Übertragung läuft so ab:

1. Start: DIO geht auf LOW, während CLK noch HIGH ist.
2. Acht Bits: Für jedes Bit zieht der Arduino CLK auf LOW, legt das Bit auf DIO und lässt CLK wieder auf
   HIGH. Bei der steigenden Flanke von CLK liest der Chip das Bit.
3. Bestätigung (ACK): Nach dem achten Bit zieht der Chip selbst DIO auf LOW. Daran erkennt der Arduino, dass
   jemand zuhört.
4. Stopp: DIO geht auf HIGH, während CLK HIGH ist.

Das Verfahren ähnelt dem I2C-Bus, nur ohne Adresse.

## Einstellungen und globale Variablen

```cpp
const uint8_t FIRST_PIN = 2;
const uint8_t LAST_PIN = 9;

uint8_t clkPin;
uint8_t dioPin;
```

`const` bedeutet, dass der Wert fest ist und sich im Programm nicht ändert. `uint8_t` ist eine ganze Zahl ohne
Vorzeichen mit 8 Bit, also von 0 bis 255. Eine Variable ist ein benannter Speicherplatz für einen Wert. Steht
sie wie `clkPin` und `dioPin` außerhalb jeder Funktion, ist sie global. Alle Funktionen können sie dann lesen
und ändern. Hier merken sich die beiden, welches Pin-Paar gerade getestet wird, damit die Hilfsfunktionen
`start()`, `stop()` und `writeByte()` keine Pins als Parameter brauchen.

## loop() und scan()

```cpp
for (uint8_t pin = FIRST_PIN; pin < LAST_PIN; pin++) {
  if (probe(pin, pin + 1)) found++;
  if (probe(pin + 1, pin)) found++;
}
if (found == 0) Serial.println(F("Kein TM1637 gefunden"));
```

Eine `for`-Schleife wiederholt Anweisungen. Sie besteht aus dem Startwert (`pin = 2`), der Bedingung, unter
der sie weiterläuft (`pin < 9`), und dem Schritt nach jedem Durchlauf (`pin++` erhöht um 1). `pin` läuft also
von 2 bis 8. Mit `pin + 1` als zweitem Pin deckt die Schleife die Paare D2/D3 bis D8/D9 ab. Jedes Paar testet
sie einmal mit dem ersten Pin als CLK und einmal umgekehrt.

`probe()` liefert `true` (wahr) oder `false` (falsch). Bei `true` erhöht `found++` den Zähler der Treffer.
Bleibt er bei 0, meldet der Sketch, dass er nichts gefunden hat. `F("...")` legt den Text im Flash-Speicher ab
statt im knappen Arbeitsspeicher (RAM).

## probe()

```cpp
release(clkPin);
release(dioPin);
if (!digitalRead(clkPin) || !digitalRead(dioPin)) {
  ...
  return false;
}
```

Zuerst lässt die Funktion beide Leitungen los. `digitalRead()` liest, ob an einem Pin HIGH oder LOW anliegt.
`!` kehrt den Wert um, `||` heißt „oder“. Liegt eine Leitung schon auf LOW, obwohl niemand sendet, meldet der
Sketch den betroffenen Pin und bricht ab. Sonst würde er das LOW später fälschlich als Bestätigung lesen.

```cpp
start();
bool ack = writeByte(0x40);
stop();
if (!ack) return false;
```

Das erste Byte `0x40` ist ein Befehl an den TM1637. Er kündigt Daten an, und die Adresse zählt nach jedem Byte
selbst weiter. `0x40` ist eine Hexadezimalzahl, erkennbar am `0x`. Sie entspricht der Dezimalzahl 64.
Bestätigt der Chip das Byte nicht, hängt an diesem Pin-Paar kein TM1637, und die Funktion liefert `false`.

Antwortet er, schickt `probe()` die Startadresse `0xC0` (erste Stelle) und viermal `0xFF`. Bei `0xFF` sind
alle acht Bits gesetzt, also alle Segmente einer Stelle an. Zum Schluss schaltet `0x8F` das Display mit voller
Helligkeit ein. `ack &= ...` verknüpft jede neue Bestätigung mit den bisherigen. Fehlt eine einzige, ist `ack`
danach `false`. Bei Erfolg gibt der Sketch die gefundenen Pins aus.

## Die Leitungen bedienen

```cpp
void pullLow(uint8_t pin) {
  digitalWrite(pin, LOW);
  pinMode(pin, OUTPUT);
  delayMicroseconds(100);
}

void release(uint8_t pin) {
  pinMode(pin, INPUT_PULLUP);
  delayMicroseconds(100);
}
```

Der Sketch treibt eine Leitung nie aktiv auf HIGH. `pullLow()` macht den Pin zum Ausgang und legt ihn auf LOW.
`release()` macht ihn zum Eingang mit eingeschaltetem Pull-up. Ein Pull-up ist ein Widerstand im Chip des
Arduino, der den Pin sanft auf HIGH zieht. So kann der TM1637 dieselbe Leitung auf LOW ziehen, ohne dass es zu
einem Kurzschluss gegen einen HIGH-Ausgang des Arduino kommt. Das ist wichtig, weil der Sketch beim Suchen
nicht weiß, was an einem Pin hängt.

`delayMicroseconds(100)` wartet nach jedem Schritt 100 Mikrosekunden. Das ist viel langsamer als nötig, aber
sicher genug für jedes Kabel.

`start()` zieht erst DIO und dann CLK auf LOW. `stop()` zieht beide auf LOW und lässt dann erst CLK und danach
DIO los. Damit entstehen die Start- und Stopp-Bedingungen aus dem Abschnitt oben.

## writeByte()

```cpp
for (uint8_t i = 0; i < 8; i++) {
  pullLow(clkPin);
  if (value & 1) release(dioPin);
  else pullLow(dioPin);
  release(clkPin);
  value >>= 1;
}
```

Die Schleife schickt die acht Bits, das niedrigste zuerst. `value & 1` prüft mit einer Bit-Verknüpfung, ob das
unterste Bit gesetzt ist. Ist es 1, lässt der Sketch DIO los (HIGH), sonst zieht er DIO auf LOW. Danach lässt
er CLK los, und der Chip liest das Bit. `value >>= 1` schiebt alle Bits um eine Stelle nach rechts, damit im
nächsten Durchlauf das nächste Bit unten steht.

```cpp
pullLow(clkPin);
release(dioPin);
release(clkPin);
bool ack = digitalRead(dioPin) == LOW;
pullLow(clkPin);
return ack;
```

Nach dem achten Bit gibt der Sketch DIO frei und erzeugt einen neunten Takt. Zieht der TM1637 DIO jetzt auf
LOW, hat er das Byte bestätigt, und `ack` wird `true`.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| `setup()` / `loop()` | Pflichtfunktionen jedes Sketches, einmal beim Start bzw. immer wieder |
| `uint8_t` | ganze Zahl von 0 bis 255 |
| `bool` | Wahrheitswert, `true` oder `false` |
| `for`-Schleife | wiederholt Anweisungen mit Startwert, Bedingung und Schritt |
| HIGH / LOW | Spannung am Pin, etwa 5 V bzw. 0 V |
| Pull-up | Widerstand, der einen offenen Eingang auf HIGH zieht |
| Hexadezimalzahl | Zahl zur Basis 16 mit `0x` davor, z. B. `0xFF` = 255 |
| Bit-Operationen | `&` verknüpft Bits, `>>` schiebt sie nach rechts |
| ACK | Bestätigung des Empfängers nach einem Byte |
| `F("...")` | Text im Flash-Speicher statt im RAM |
| serielle Schnittstelle | Textverbindung zwischen Arduino und PC über USB |
