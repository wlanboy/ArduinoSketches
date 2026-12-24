# lcd-tamagotchi: So funktioniert der Code

Der Sketch hält ein kleines Haustier auf einem 20x4-LCD am Leben, das über einen einzigen Taster gefüttert,
bespielt und schlafen gelegt wird. Bedienung, Werte und Verkabelung beschreibt
[lcd-tamagotchi.md](lcd-tamagotchi.md).

## Überblick

Der Sketch muss viele Dinge gleichzeitig erledigen: den Taster abfragen, die Zeit für das Tier weiterzählen,
Töne spielen, die LED dimmen, das Tier bewegen und das Display neu zeichnen. Ein Arduino kann aber immer nur
einen Befehl nach dem anderen ausführen. Der Trick: Keine Aufgabe wartet. Statt `delay()` zu benutzen, das den
ganzen Arduino anhält, prüft jede Aufgabe mit `millis()`, ob für sie gerade etwas zu tun ist, erledigt das
schnell und gibt die Kontrolle zurück. `loop()` ruft alle Aufgaben nacheinander auf und läuft dadurch viele
hundert Mal pro Sekunde durch.

Der Code ist in Themenblöcke gegliedert, die Kommentare wie `// ---------- Taster ----------` trennen:

| Block | Funktionen | Aufgabe |
|---|---|---|
| Leben des Tiers | `tickSecond`, `handlePress`, `runAction`, `newEgg`, `hatch`, `setState`, `change`, `lowestValue` | Werte, Zustände, Aktionen |
| Taster | `buttonDown`, `readPress`, `heldAtStart` | kurzer und langer Druck, Entprellen |
| Licht | `wakeLight`, `updateLight`, `updateLed` | Hintergrundlicht des LCD und LED |
| Ton | `play`, `startNote`, `updateSound`, `startTone`, `stopTone`, zwei `ISR` | Tonfolgen mit einstellbarer Lautstärke |
| Anzeige | `say`, `movePet`, `draw`, `drawStatus`, `drawBar`, `printAge`, `drawPet`, `flushOne` | Bild aufbauen und zum LCD schicken |
| Spielstand | `loadPet`, `savePet`, `saveSoon` | Speichern im EEPROM |

## Bibliotheken

```cpp
#include <Wire.h>
#include <EEPROM.h>
#include <LiquidCrystal_I2C.h>
```

`#include` bindet eine Bibliothek ein, also fertigen Code, den der Sketch nutzt. `Wire` spricht den I2C-Bus an.
Über diesen Bus mit den zwei Leitungen SDA und SCL ist das LCD angeschlossen. `EEPROM` liest und schreibt den
EEPROM, einen kleinen Speicher im Arduino, der seinen Inhalt auch ohne Strom behält. `LiquidCrystal_I2C` steuert
das LCD über seinen I2C-Adapter.

```cpp
const uint8_t COLS = 20;
const uint8_t ROWS = 4;
LiquidCrystal_I2C lcd(0x27, COLS, ROWS);
```

Diese Zeile legt ein Objekt `lcd` an, über das der Sketch das Display anspricht. `0x27` ist die I2C-Adresse des
Adapters. Das `0x` davor kennzeichnet eine hexadezimale Zahl (Sechzehnersystem).

## Einstellungen als Konstanten

Am Anfang stehen viele Zeilen nach diesem Muster:

```cpp
const uint8_t BUTTON_PIN = 4;
const uint16_t LONG_MS = 700;     // Ab hier zählt ein Druck als lang
const uint32_t LIGHT_MS = 120000; // Licht aus nach 2 Minuten ohne Druck
```

`const` macht aus einer Variablen eine Konstante. Ihr Wert steht fest und lässt sich später im Programm nicht
ändern. Wer etwas anpassen will, ändert nur diese Zeile. Großbuchstaben im Namen sind die übliche Schreibweise
für Konstanten.

Die Datentypen geben an, wie groß eine Zahl werden darf:

| Typ | Bereich | Beispiel im Sketch |
|---|---|---|
| `uint8_t` | 0 bis 255 | Pins, Werte des Tiers von 0 bis 100 |
| `int8_t` | -128 bis 127 | Laufrichtung `direction` (+1 oder -1) |
| `uint16_t` | 0 bis 65535 | Zeiten unter einer Minute, Frequenzen |
| `uint32_t` | 0 bis rund 4,3 Milliarden | Zeitpunkte aus `millis()`, Alter in Sekunden |
| `bool` | `true` oder `false` | `lightOn`, `buttonHeld` |

Das `u` steht für „unsigned“ (ohne Vorzeichen), die Zahl dahinter für die Anzahl der Bits. Kleine Typen sparen
Speicher. Der Arduino Uno hat nur 2 KB Arbeitsspeicher.

Die Werte des Tiers sinken nach einem festen Takt. `FED_SECONDS = 90` bedeutet zum Beispiel, dass das Tier alle
90 Sekunden einen Punkt Sättigung verliert. `TIME_FACTOR` beschleunigt die Zeit zum Testen.

## Aufzählungen mit `enum`

```cpp
enum { EGG, AWAKE, ASLEEP, GONE };
enum { FEED, PLAY, SLEEP, ACTION_COUNT };
enum { NO_PRESS, SHORT_PRESS, LONG_PRESS };
enum { HAPPY, NEUTRAL, SAD, OPEN };
```

Ein `enum` vergibt Namen für fortlaufende Zahlen: `EGG` ist 0, `AWAKE` 1, `ASLEEP` 2, `GONE` 3. Der Code
liest sich so besser als mit nackten Zahlen. `ACTION_COUNT` steht nach den drei
Aktionen, hat deshalb den Wert 3 und entspricht so der Anzahl der Aktionen. Der Sketch benutzt es auch als Wert für
„keine Aktion“.

## Das Tier als `struct`

```cpp
struct Pet {
  uint8_t state;
  uint8_t fed;
  uint8_t mood;
  uint8_t energy;
  uint16_t neglect;
  uint32_t age;
  uint32_t best;
};
Pet pet;
```

Ein `struct` fasst mehrere Variablen unter einem Namen zusammen. `pet.fed` ist die Sättigung, `pet.mood` die
Laune, `pet.energy` die Wachheit, alle von 0 bis 100. `pet.state` ist der Zustand aus dem ersten `enum`.
`pet.neglect` zählt die Sekunden, in denen Sättigung oder Laune auf 0 stehen. `pet.age` ist das Alter in
Sekunden, `pet.best` das höchste Alter aller bisherigen Tiere.

Der Vorteil: Den ganzen Spielstand kann der Sketch mit einem einzigen Befehl im EEPROM speichern und laden.

## Zustandsautomat

Das Tier ist immer in genau einem von vier Zuständen. Ein Programm, das so arbeitet, heißt Zustandsautomat.
Je nach Zustand reagiert der Sketch anders auf den Taster und auf die Zeit.

| Zustand | Bedeutung | Übergang |
|---|---|---|
| `EGG` | ein Ei | nach 5 Drücken zu `AWAKE` (`hatch()`) |
| `AWAKE` | wach | bei Wach 0 oder über die Aktion Schlaf zu `ASLEEP` |
| `ASLEEP` | schläft | bei Wach 100 oder über die Aktion Wecken zu `AWAKE` |
| `GONE` | weggelaufen | nach langem Druck zu `EGG` (`newEgg()`) |

Aus `AWAKE` und `ASLEEP` wird `GONE`, wenn Sättigung oder Laune zu lange auf 0 stehen. Jeder Wechsel läuft über
`setState()`. Die Funktion setzt den Zustand, plant das Speichern ein und schreibt Zustand und Alter auf die
serielle Schnittstelle.

## `setup()`

`setup()` läuft einmal nach dem Einschalten.

```cpp
pinMode(BUTTON_PIN, BUTTON_TO_GND ? INPUT_PULLUP : INPUT);
pinMode(LED_PIN, OUTPUT);
pinMode(BUZZER_PIN, OUTPUT);
randomSeed(analogRead(A0));
```

`pinMode()` legt fest, ob ein Pin liest oder ausgibt. Der Ausdruck `a ? b : c` heißt: wenn `a` wahr ist, dann
`b`, sonst `c`. Ein einfacher Taster gegen GND braucht `INPUT_PULLUP`, einen eingebauten Widerstand, der den
Pin auf HIGH hält, solange der Taster offen ist.

`randomSeed()` legt den Startwert für den Zufallsgenerator fest. Ohne ihn würde `random()` nach jedem
Einschalten dieselbe Zahlenfolge liefern. Der offene Eingang A0 liefert ein leicht schwankendes Rauschen, das
sich als Startwert eignet.

Danach richtet der Sketch das LCD ein und legt zwei eigene Zeichen an, ein volles und ein halbes Kästchen für
die Balken (dazu unten mehr). Dann lädt `loadPet()` den Spielstand. Hält jemand beim Einschalten den Taster
drei Sekunden lang, legt `newEgg()` ein neues Ei. Zum Schluss merkt sich der Sketch den aktuellen Zeitpunkt
als Startwert für alle Zeitmessungen.

## `loop()`

```cpp
void loop() {
  uint8_t press = readPress();
  if (press != NO_PRESS) handlePress(press);

  const uint16_t tickMs = 1000 / TIME_FACTOR;
  while (millis() - tickedAt >= tickMs) {
    tickedAt += tickMs;
    tickSecond();
  }

  updateLight();
  updateSound();
  updateLed();
  if (millis() - savedAt >= saveDelay) savePet();
  ...
  movePet();
  draw();
  flushOne();
}
```

Jeder Durchlauf erledigt alle Aufgaben einmal. Die Zeile mit `while` ist das Herz der Zeitrechnung.
`millis()` liefert die Millisekunden seit dem Einschalten. `millis() - tickedAt` ist die Zeit seit der letzten
Tier-Sekunde. Ist mindestens eine Sekunde vergangen, rückt `tickedAt` um genau eine Sekunde weiter, und
`tickSecond()` lässt das Tier eine Sekunde älter werden. Eine `while`-Schleife wiederholt sich, solange ihre
Bedingung stimmt. Hängt der Sketch einmal etwas hinterher, holt sie verpasste Sekunden nach.

Dieses Muster „Jetzt minus Zeitpunkt größer oder gleich Wartezeit“ taucht im ganzen Sketch auf. Es rechnet
auch dann richtig, wenn der Zähler von `millis()` nach rund 49 Tagen wieder bei 0 beginnt.

Nach `MESSAGE_MS` (2,5 Sekunden) löscht `loop()` eine angezeigte Meldung und beendet die laufende Animation.

## Leben des Tiers

### `tickSecond()`

Die Funktion läuft einmal pro Tier-Sekunde. Für ein Ei oder ein weggelaufenes Tier bricht sie ab. `return`
beendet eine Funktion sofort.

```cpp
if (pet.state == AWAKE) {
  if (pet.age % FED_SECONDS == 0) change(pet.fed, -1);
  if (pet.age % MOOD_SECONDS == 0) change(pet.mood, -1);
  if (pet.age % ENERGY_SECONDS == 0) change(pet.energy, -1);
  ...
```

`%` ist der Rest einer Division. `pet.age % 90 == 0` ist genau dann wahr, wenn das Alter durch 90 teilbar ist,
also alle 90 Sekunden. So sinken die Werte jeweils in ihrem eigenen Takt. Im Schlaf sinkt die Sättigung nur
halb so schnell (`FED_SECONDS * 2`), die Laune bleibt gleich, und die Wachheit steigt alle 6 Sekunden um einen
Punkt. Erreicht die Wachheit 0, schläft das Tier ein. Erreicht sie im Schlaf 100, wacht es auf.

Am Ende prüft die Funktion die Vernachlässigung:

```cpp
if (pet.fed > 0 && pet.mood > 0) {
  pet.neglect = 0;
} else if (RUNAWAY_SECONDS > 0 && ++pet.neglect >= RUNAWAY_SECONDS) {
  if (pet.age > pet.best) pet.best = pet.age;
  play(GONE_SOUND);
  setState(GONE);
}
```

Sind beide Werte über 0, beginnt der Zähler von vorn. Sonst erhöht `++pet.neglect` ihn um 1. Erreicht er
`RUNAWAY_SECONDS` (zwei Stunden), läuft das Tier weg. Vorher übernimmt der Sketch sein Alter als neuen
Bestwert, wenn es älter als alle bisherigen Tiere wurde.

### `change()` und `lowestValue()`

```cpp
void change(uint8_t &value, int8_t delta) {
  value = constrain((int)value + delta, 0, 100);
}
```

Das `&` vor `value` ist wichtig. Normalerweise bekommt eine Funktion nur eine Kopie des Wertes, und eine
Änderung bliebe in der Funktion. Mit `&` (einer Referenz) bekommt sie die Variable selbst. `change(pet.fed, 20)`
ändert also wirklich `pet.fed`. `constrain()` begrenzt das Ergebnis auf 0 bis 100. Die Umwandlung `(int)`
rechnet mit Vorzeichen, damit 5 minus 10 nicht über 0 hinaus auf eine riesige Zahl springt.

`lowestValue()` liefert den kleinsten der drei Werte. Daran entscheidet der Sketch, ob das Tier traurig ist.

### `handlePress()` und `runAction()`

`handlePress()` verteilt einen Tastendruck je nach Zustand. Beim Ei zählt jeder Druck, nach dem fünften
schlüpft das Tier. Beim weggelaufenen Tier legt nur ein langer Druck ein neues Ei. Sonst wählt ein kurzer Druck
die nächste Aktion:

```cpp
selected = (selected + 1) % ACTION_COUNT;
```

Der Rest der Division durch 3 sorgt dafür, dass nach der letzten Aktion (2) wieder die erste (0) kommt.

Ein langer Druck führt die gewählte Aktion mit `runAction()` aus. Die Funktion ist eine Kette von `if` und
`else if`, die alle Fälle der Tabelle „Werte und Aktionen“ aus der Bedienungsanleitung abbildet. Jede Antwort
besteht aus einer Meldung (`say()`), einem Ton (`play()`) und gegebenenfalls einer Änderung der Werte. Bei Essen
und Spiel setzt sie außerdem `activity`, damit die Anzeige die passende Animation zeigt.

`newEgg()` setzt den Zustand auf `EGG` und speichert sofort. `hatch()` gibt dem frisch geschlüpften Tier seine
Startwerte (Satt 60, Laune 80, Wach 100) und setzt das Alter auf 0.

## Taster

### Entprellen

Ein mechanischer Taster schließt nicht sauber. Beim Drücken und Loslassen federn die Kontakte für einige
Millisekunden und melden dabei mehrmals schnell hintereinander „gedrückt“ und „offen“. Ohne Gegenmaßnahme
würde der Sketch daraus mehrere Drücke machen. Das Ausfiltern dieser Störung heißt Entprellen.

`buttonDown()` liest den Pin und berücksichtigt, ob der Taster HIGH oder LOW liefert, wenn er gedrückt ist.

### `readPress()`

```cpp
if (buttonDown()) {
  lastDownAt = now;
  if (!buttonHeld) {
    buttonHeld = true;
    pressedAt = now;
    pressDone = !lightOn;
    wakeLight();
  } else if (!pressDone && now - pressedAt >= LONG_MS) {
    pressDone = true;
    return LONG_PRESS;
  }
} else if (buttonHeld && now - lastDownAt >= DEBOUNCE_MS) {
  buttonHeld = false;
  lightAt = now;
  if (!pressDone) return SHORT_PRESS;
}
return NO_PRESS;
```

Solange der Taster unten ist, merkt sich `lastDownAt` den letzten Zeitpunkt. Beim ersten Kontakt beginnt ein
neuer Druck. Als losgelassen gilt der Taster erst, wenn er 30 Millisekunden (`DEBOUNCE_MS`) am Stück offen war.
Kurzes Federn ändert `lastDownAt` immer wieder und löst deshalb kein Loslassen aus.

Ein langer Druck zählt schon während des Haltens, sobald 700 Millisekunden vergangen sind. So spürt man sofort,
dass die Aktion ausgelöst wurde. Ein kurzer Druck zählt erst beim Loslassen, denn vorher weiß der Sketch nicht,
ob er lang wird. `pressDone` merkt sich, dass der aktuelle Druck schon ausgewertet ist, damit er nicht zweimal
zählt.

Ist das Licht aus, setzt der Sketch `pressDone` gleich zu Beginn auf `true`. Dieser Druck schaltet dann nur das
Licht ein und löst keine Aktion aus.

### `heldAtStart()`

Die Funktion wartet in einer Schleife, solange der Taster gedrückt ist. Hält er drei Sekunden durch, liefert
sie `true`. Sie markiert den Druck außerdem als erledigt, damit das Loslassen das neue Ei nicht gleich
anstupst.

## Licht

`wakeLight()` merkt sich den Zeitpunkt und schaltet das Hintergrundlicht des LCD ein. `updateLight()` schaltet
es zwei Minuten nach dem letzten Druck wieder aus.

`updateLight()` ruft außerdem nach dem Tier, wenn es Hilfe braucht. Dazu vergleicht sie den aktuellen Zustand
mit dem vorigen Durchlauf (`wasLow`):

```cpp
bool isLow = pet.state == AWAKE && lowestValue() < LOW_VALUE;
if (isLow && !wasLow) {
  wakeLight();
  play(CALL_SOUND);
}
wasLow = isLow;
```

Nur im Moment, in dem ein Wert unter 25 fällt, geht das Licht an und der Ruf ertönt. Bleibt der Wert niedrig,
wiederholt sich das nicht. Diesen Moment des Wechsels nennt man Flanke.

### `updateLed()`

`analogWrite(LED_PIN, level)` dimmt die LED. Der Pin schaltet dabei sehr schnell ein und aus, und das
Verhältnis von Ein zu Aus bestimmt die Helligkeit (Pulsweitenmodulation, kurz PWM). `level` reicht von 0 (aus)
bis 255 (voll).

Im Schlaf atmet die LED:

```cpp
uint16_t phase = now / 8 % 512;
if (phase > 255) phase = 511 - phase;
level = phase * phase / 255;
```

`phase` zählt alle 8 Millisekunden um eins von 0 bis 511 und beginnt dann von vorn, ein Durchgang dauert also
rund 4 Sekunden. Die zweite Zeile spiegelt die zweite Hälfte, sodass der Wert erst auf 255 steigt und dann
wieder fällt. Das Quadrieren lässt die Helligkeit anfangs langsam und dann schneller steigen. Für das Auge
wirkt das gleichmäßiger, weil es kleine Helligkeitsunterschiede im Dunkeln stärker wahrnimmt. Die Division
durch 255 bringt das Ergebnis zurück in den Bereich 0 bis 255, den `analogWrite()` erwartet. Der größte
Zwischenwert 255 × 255 = 65025 passt gerade noch in einen `uint16_t`.

Beim Spielen wechselt die LED alle 100 Millisekunden zwischen an und aus. Braucht das Tier etwas, blitzt sie
alle 2 Sekunden zweimal kurz auf. Die Bedingung mit `now % 2000` wählt dafür zwei kurze Zeitfenster in jedem
2-Sekunden-Abschnitt aus.

## Ton

### Tonfolgen im Flash

```cpp
struct Note {
  uint16_t frequency;
  uint16_t ms;
};
const Note EAT_SOUND[] PROGMEM = {{400, 60}, {0, 90}, {500, 60}, ...{0, 0}};
```

Ein Array ist eine Reihe gleichartiger Werte unter einem Namen. Jede Tonfolge ist ein Array aus Noten mit
Frequenz in Hertz und Dauer in Millisekunden. Frequenz 0 ist eine Pause, Dauer 0 beendet die Folge.

`PROGMEM` legt die Daten im Flash ab, dem Programmspeicher mit 32 KB, statt im Arbeitsspeicher mit 2 KB. Daten
im Flash lassen sich aber nicht direkt lesen. `memcpy_P()` kopiert eine Note von dort in eine normale Variable.

### Abspielen ohne Warten

`play()` merkt sich in `melody` einen Zeiger auf die erste Note und startet sie. Ein Zeiger ist eine
Variable, die nicht einen Wert enthält, sondern die Stelle im Speicher, an der ein Wert liegt. `nullptr` ist ein
Zeiger, der nirgendwohin zeigt, hier bedeutet er Stille.

`updateSound()` prüft bei jedem Durchlauf von `loop()`, ob die aktuelle Note abgelaufen ist. Dann rückt
`melody++` den Zeiger auf die nächste Note im Array, und `startNote()` spielt sie. Die Melodie läuft so neben
allem anderen her.

### `startTone()`: Lautstärke mit Timer 1

Die eingebaute Funktion `tone()` hat für diesen Sketch zwei Nachteile. Sie kennt keine Lautstärke, und sie
benutzt Timer 2. Diesen Timer braucht `analogWrite()` aber zum Dimmen der LED an D3. Deshalb steuert der
Sketch den Buzzer selbst über Timer 1.

Ein Timer ist ein Zähler in der Hardware des Arduino, der unabhängig vom Programm hochzählt. Er kann beim
Erreichen bestimmter Werte das laufende Programm kurz unterbrechen und eine Funktion ausführen. So eine
Unterbrechung heißt Interrupt, die Funktion dazu ISR (Interrupt Service Routine).

```cpp
uint16_t period = F_CPU / 8 / frequency;
OCR1A = period - 1;
OCR1B = (uint32_t)period * VOLUME / 100;
...
TCCR1B = _BV(WGM12) | _BV(CS11);
```

`F_CPU` ist der Prozessortakt, beim Uno 16 MHz. Geteilt durch 8 zählt der Timer zwei Millionen Mal pro
Sekunde, also in Schritten von 0,5 µs. `period` ist die Zahl der Schritte für eine Schwingung des Tons, bei
1000 Hz also 2000. Die Großbuchstaben-Namen wie `OCR1A` und `TCCR1B` sind Register, also Speicherstellen, über
die man die Hardware direkt einstellt. `OCR1A` legt fest, bei welchem Zählerstand der Timer wieder bei 0
beginnt. `OCR1B` liegt irgendwo dazwischen. `TCCR1B` startet den Timer mit dem Teiler 8 und der Betriebsart
„bis OCR1A zählen, dann von vorn“.

```cpp
ISR(TIMER1_COMPA_vect) {
  digitalWrite(BUZZER_PIN, HIGH);
}

ISR(TIMER1_COMPB_vect) {
  digitalWrite(BUZZER_PIN, LOW);
}
```

Am Anfang jeder Schwingung schaltet die erste ISR den Buzzer ein, beim Erreichen von `OCR1B` schaltet ihn die
zweite aus. Bei `VOLUME = 5` ist der Buzzer also nur 5 Prozent jeder Schwingung eingeschaltet. Der Ton hat
dieselbe Höhe, klingt aber leiser. `stopTone()` hält den Timer an und schaltet den Buzzer aus.

## Anzeige

### Eigene Zeichen auf dem LCD

Jedes Zeichen des LCD besteht aus 5x8 Pixeln. Bis zu acht Zeichen (Nummer 0 bis 7) darf ein Programm selbst
festlegen, mit `lcd.createChar(nummer, daten)`. Die Daten sind acht Bytes, eines pro Pixelzeile, von denen die
unteren 5 Bits die Pixel sind.

Der Sketch verteilt die acht Plätze so: Zeichen 0 bis 5 bilden das Tier, 6 ist ein volles Kästchen
(`FULL_GLYPH`), 7 ein halbes (`HALF_GLYPH`) für die Balken. In `setup()` stehen die beiden Kästchen:

```cpp
uint8_t full[8] = {0, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0};
uint8_t half[8] = {0, 0x1C, 0x1C, 0x1C, 0x1C, 0x1C, 0x1C, 0};
```

`0x1F` ist binär `11111`, alle fünf Pixel an. `0x1C` ist `11100`, nur die linken drei.

### Das Tier zeichnen mit `drawPet()`

Das Tier ist 15 Pixel breit und belegt drei Zeichen nebeneinander und zwei untereinander, also 15x16 Pixel.
Seine Form steht als Bitmuster im Flash:

```cpp
const uint16_t BODY[SPRITE_ROWS] PROGMEM = {
  0b001000000000100,
  0b011100000001110,
  ...
```

`0b` kennzeichnet eine Binärzahl. Jede Zeile ist eine Pixelzeile des Tiers, jede 1 ein leuchtender Pixel. So
kann man die Form im Code fast sehen. Es gibt zwei Formen: `BODY` für das Tier und `EGG_SHAPE` für das Ei.

`drawPet()` kopiert die Form in ein Array `rows` und malt dann Teile hinein:

```cpp
rows[13] |= 0b000100000001000;
rows[14] |= frame && pet.state == AWAKE ? 0b000110000011000 : 0b001100000001100;
```

`|=` ist ein bitweises Oder. Es schaltet die Pixel ein, die im Muster eine 1 haben, und lässt alle anderen, wie
sie sind. So entstehen Füße, Augen und Mund. `frame` wechselt alle 300 Millisekunden zwischen `true` und
`false` und erzeugt so die Bewegung. Die Füße wechseln die Stellung, der Mund beim Essen öffnet und schließt
sich, und beim Spielen hüpft das Tier eine Pixelzeile nach oben. Alle 4 Sekunden blinzelt es für 200
Millisekunden. Die Mundform hängt vom niedrigsten Wert und der laufenden Aktion ab. Beim Ei verschiebt
`rows[i] >>= 1` die obere Hälfte um einen Pixel nach rechts, sobald es angestupst wurde. Dann wackelt es.

Zum Schluss zerlegt die Funktion das Bild in die sechs Zeichen:

```cpp
glyphs[first][y % 8] = rows[i] >> 10 & 0x1F;
glyphs[first + 1][y % 8] = rows[i] >> 5 & 0x1F;
glyphs[first + 2][y % 8] = rows[i] & 0x1F;
```

`>>` verschiebt die Bits nach rechts, `& 0x1F` behält nur die untersten fünf. Die linken fünf Pixel einer Zeile
landen so im linken Zeichen, die mittleren im mittleren, die rechten im rechten. `y / 8` entscheidet, ob die
Zeile in die obere oder untere Zeichenreihe gehört, `y % 8` ist die Zeile innerhalb des Zeichens.
`glyphs[6][8]` ist ein zweidimensionales Array: sechs Zeichen mit je acht Bytes.

### Bildspeicher mit der Klasse `Canvas`

Das LCD hängt am I2C-Bus, und jedes Zeichen braucht dort mehrere Übertragungen. Würde der Sketch das ganze
Display (80 Zeichen) bei jedem Durchlauf neu schreiben, bliebe kaum Zeit für den Taster. Deshalb zeichnet er
zuerst in einen Bildspeicher im Arbeitsspeicher und schickt danach nur die Zeichen zum LCD, die sich geändert
haben.

```cpp
class Canvas : public Print {
 public:
  char cells[ROWS][COLS];
  ...
  size_t write(uint8_t c) override {
    if (col >= COLS || row >= ROWS) return 0;
    cells[row][col++] = c;
    return 1;
  }
```

Eine Klasse bündelt Daten und die Funktionen, die mit ihnen arbeiten. `cells` ist ein Raster aus 4x20 Zeichen.
`: public Print` bedeutet, dass `Canvas` alles von der Arduino-Klasse `Print` erbt. Diese Klasse stellt auch
`Serial` und `lcd` die Funktion `print()` bereit, die Zahlen und Texte in einzelne Zeichen zerlegt. Eine
abgeleitete Klasse muss nur `write()` für ein einzelnes Zeichen liefern. `Canvas` schreibt das Zeichen ins Raster
statt auf ein Gerät. Dadurch funktioniert `canvas.print(...)` genau wie `lcd.print(...)`.

`at()` setzt die Schreibposition und gibt das Objekt selbst zurück. Deshalb lassen sich Aufrufe verketten:
`canvas.at(0, 0).print(F("Dein Tier ist"))`. `F("...")` legt den Text im Flash ab.

### `draw()` und seine Helfer

`draw()` leert den Bildspeicher und baut das ganze Bild neu auf. Beim weggelaufenen Tier zeigt sie nur Text.
Sonst setzt sie die sechs Tierzeichen an die Position `petX`:

```cpp
for (uint8_t i = 0; i < PET_GLYPHS; i++) canvas.at(petX + i % 3, i / 3).write(i);
```

Die `for`-Schleife zählt `i` von 0 bis 5. `i % 3` ergibt die Spalte (0, 1, 2), `i / 3` die Zeile (0 oder 1).
Bei ganzen Zahlen schneidet die Division den Rest ab.

Danach folgen Status, drei Balken und die Menüzeile mit dem Pfeil `>` vor der gewählten Aktion.
`drawStatus()` zeigt links unter dem Tier eine Meldung. Ohne Meldung zeigt sie das Alter, und braucht das Tier
etwas, wechselt sie alle 2 Sekunden zwischen Alter und Wunsch. `drawBar()` zeichnet einen Balken aus fünf
Zeichen. `(value + 9) / 10` rundet den Wert auf Zehnerschritte auf, jeder Schritt ist ein halbes Kästchen.
`printAge()` schreibt Sekunden als Stunden und Minuten, etwa `3h05m`. Weil sie ein `Print &out` bekommt,
schreibt sie in den Bildspeicher genauso wie auf die serielle Schnittstelle.

### `movePet()`

Das Tier läuft in den Spalten 0 bis 7 hin und her. Normal macht es alle 900 Millisekunden höchstens einen
Schritt, beim Spielen alle 300. `random(3) == 0` trifft in einem von drei Fällen zu. Dann bleibt das Tier
stehen, außer beim Spielen. Mit `random(6)` dreht es manchmal um, und an den Rändern kehrt es immer um. Beim
Essen, im Schlaf und wenn es traurig ist, bewegt es sich nicht.

### `flushOne()`

```cpp
for (uint8_t i = 0; i < PET_GLYPHS; i++) {
  if (memcmp(glyphs[i], shownGlyphs[i], 8) != 0) {
    memcpy(shownGlyphs[i], glyphs[i], 8);
    lcd.createChar(i, glyphs[i]);
    return;
  }
}
```

Der Sketch führt in `shownGlyphs` und `shownCells` Buch darüber, was gerade auf dem LCD steht. `memcmp()`
vergleicht zwei Speicherbereiche, `memcpy()` kopiert einen. Findet `flushOne()` ein geändertes Tierzeichen,
überträgt sie es und hört sofort auf. Sonst sucht sie im Raster das erste geänderte Zeichen und schreibt nur
dieses. Pro Durchlauf von `loop()` geht also höchstens ein Zeichen über den Bus. Weil `loop()` sehr oft läuft,
ist das Bild trotzdem schnell aktuell, und zwischen zwei Übertragungen fragt der Sketch immer wieder den Taster
ab.

In `setup()` füllt `memset(shownGlyphs, 0xFF, ...)` die Buchführung mit Werten, die zu keinem Tierzeichen
passen. So überträgt `flushOne()` beim Start alle sechs Zeichen.

## Spielstand im EEPROM

```cpp
void loadPet() {
  uint16_t magic;
  EEPROM.get(EEPROM_ADDR, magic);
  if (magic == EEPROM_MAGIC) EEPROM.get(EEPROM_ADDR + sizeof(magic), pet);
}
```

Der EEPROM des Uno hat 1024 Bytes. Ein unbenutzter EEPROM oder einer mit Daten eines anderen Sketches enthält
beliebige Werte. Deshalb schreibt der Sketch vor den Spielstand eine feste Zahl, die „magische Zahl“ `0x7A3A`.
Steht sie beim Laden an Adresse 16, ist der Spielstand gültig. Sonst bleibt `pet` leer. Alle Felder sind dann 0,
und weil `EGG` den Wert 0 hat, beginnt das Spiel mit einem Ei.

`EEPROM.get()` und `EEPROM.put()` lesen und schreiben ganze Variablen, auch ein `struct`. `sizeof(magic)` ist die
Größe der magischen Zahl in Bytes (2). Der Spielstand beginnt direkt dahinter.

Jede Speicherzelle des EEPROM verträgt nur etwa 100.000 Schreibvorgänge. Der Sketch speichert deshalb nicht
ständig. `savePet()` schreibt alle 15 Minuten. Nach einer Aktion plant `saveSoon()` das Speichern zehn Sekunden
später ein. Folgen mehrere Aktionen kurz aufeinander, schiebt jede den Zeitpunkt weiter, und es bleibt bei einem
Schreibvorgang. `EEPROM.put()` schreibt außerdem nur Bytes, die sich wirklich geändert haben.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| `const` | Konstante, ihr Wert lässt sich nicht ändern |
| `enum` | vergibt Namen für fortlaufende Zahlen |
| `struct` | fasst mehrere Variablen unter einem Namen zusammen |
| Array | Reihe gleichartiger Werte, Zugriff über eine Nummer in eckigen Klammern, beginnend bei 0 |
| Klasse | bündelt Daten und Funktionen, kann von einer anderen Klasse erben |
| Referenz (`&`) | eine Funktion bekommt die Variable selbst statt einer Kopie |
| Zeiger | Variable mit der Speicherstelle eines Wertes, `nullptr` zeigt nirgendwohin |
| `millis()` | Millisekunden seit dem Einschalten, Grundlage für Zeiten ohne Anhalten |
| Zustandsautomat | Programm, das in genau einem von mehreren Zuständen ist und je nach Zustand anders reagiert |
| Entprellen | Ausfiltern des Federns der Tasterkontakte |
| PWM | schnelles Ein- und Ausschalten, das Verhältnis bestimmt die Helligkeit oder Lautstärke |
| Timer, Interrupt, ISR | Hardware-Zähler, der das Programm unterbricht und eine kurze Funktion ausführt |
| Register | Speicherstelle, über die man die Hardware des Mikrocontrollers direkt einstellt |
| `PROGMEM`, `F()` | legt Daten im Flash statt im Arbeitsspeicher ab |
| EEPROM | Speicher im Arduino, der ohne Strom erhalten bleibt |
| I2C | Bus mit zwei Leitungen, an dem das LCD unter der Adresse `0x27` hängt |
| `%` | Rest einer ganzzahligen Division |
| `\|`, `&`, `>>` | bitweises Oder, bitweises Und, Verschieben der Bits nach rechts |
