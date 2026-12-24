# lcd-radio: So funktioniert der Code

Der Sketch steuert den UKW-Empfängerchip RDA5807 direkt über I2C und zeigt Frequenz und Lautstärke auf einem
Grove-RGB-LCD (16x2). Bedient wird er über einen Taster, einen Drehregler und die serielle Konsole. Bedienung
und Verkabelung beschreibt [lcd-radio.md](lcd-radio.md).

## Überblick

Jeder Arduino-Sketch hat zwei Pflichtfunktionen. `setup()` läuft einmal nach dem Einschalten, `loop()` danach
immer wieder. In `setup()` startet der Sketch LCD und Radio, stellt die Startfrequenz ein und gibt Hilfe und
Status seriell aus. `loop()` erledigt bei jedem Durchlauf drei Dinge:

1. Zeichen von der Konsole lesen und fertige Eingabezeilen ausführen (`readConsole()`).
2. Den Taster abfragen und bei einem neuen Druck den nächsten Sender suchen (`seekNext()`).
3. Den Drehregler lesen und die Lautstärke anpassen (`updateVolume()`).

Für das Radio nutzt der Sketch keine Bibliothek. Er schreibt die Einstellungen selbst in die Register des
Chips. Die Funktionen dafür stehen am Ende der Datei.

## Konstanten

```cpp
const uint8_t BUTTON_PIN = 2;
const uint8_t VOLUME_PIN = A0;

const uint16_t FREQ_START = 1043;
const uint16_t FREQ_MIN = 875;
const uint16_t FREQ_MAX = 1080;
```

`const` legt eine Konstante an, also einen benannten Wert, der sich nicht mehr ändert. Davor steht der
Datentyp. `uint8_t` ist eine ganze Zahl von 0 bis 255 (ein Byte), `uint16_t` eine von 0 bis 65535 (zwei Bytes).
Das `u` steht für „unsigned“, ohne Vorzeichen.

Alle Frequenzen rechnet der Sketch in Schritten von 100 kHz, damit er ohne Kommazahlen auskommt. `1043` steht
für 104,3 MHz. Das UKW-Band reicht hier von 87,5 bis 108,0 MHz. `FREQ_BAND = 870` ist die Frequenz von Kanal 0
im Chip, `FREQ_SPUR = 960` eine Frequenz, bei der der Chip auch ohne Sender einen Treffer meldet. Die Suche
überspringt sie.

`VOLUME_JITTER = 5` gibt an, wie weit der Drehregler schwanken darf, ohne dass der Sketch reagiert. Analoge
Messwerte zittern immer ein wenig.

## Register des RDA5807

Der Chip hat Register, das sind kleine Speicherplätze von je 16 Bit, deren Bits Einstellungen wie Frequenz,
Lautstärke oder Stummschaltung festlegen. Beim RDA5807 beginnt jedes Schreiben über I2C
immer bei Register `0x02`, jedes Lesen immer bei `0x0A`. `0x` kennzeichnet eine hexadezimale Zahl. Jede
hexadezimale Ziffer steht für vier Bit, das macht Bitmuster gut lesbar.

```cpp
const uint8_t RADIO_ADDRESS = 0x10;
const uint16_t CTRL_SOFT_RESET = 0x0002;
const uint16_t CTRL_UNMUTE = 0x4000;
const uint16_t CHAN_TUNE = 0x0010;
const uint16_t VOLUME_MASK = 0x000F;
const uint16_t STATUS_TUNED = 0x4000;
const uint16_t STATUS_STATION = 0x0100;
const uint16_t CHIP_RDA5808 = 0x5808;
```

`RADIO_ADDRESS` ist die I2C-Adresse des Chips. I2C ist ein Bus mit zwei Leitungen (SDA für Daten, SCL für den
Takt). LCD und Radio hängen daran parallel, der Arduino spricht sie über ihre Adressen an. Die übrigen
Konstanten sind Masken. Eine Maske hat genau die Bits gesetzt, um die es geht. `CTRL_UNMUTE` ist das Bit für
„Ton an“, `VOLUME_MASK` umfasst die unteren vier Bits, in denen die Lautstärke von 0 bis 15 steht.

```cpp
enum { REG_CTRL, REG_CHAN, REG_AUDIO, REG_VOLUME, REG_OPEN, REG_BLEND, REG_COUNT };

uint16_t regs[REG_COUNT] = {
  0xC401, // 0x02 Ausgang an, Ton an, 32,768-kHz-Takt, Chip an
  0x0000, // 0x03 Kanal, Band 87 bis 108 MHz, Raster 100 kHz
  ...
};
```

`enum` vergibt Namen für fortlaufende Zahlen ab 0. `REG_CTRL` ist 0, `REG_CHAN` 1 und so weiter bis
`REG_COUNT` mit 6. Der letzte Name zählt damit automatisch die Register.

`regs` ist ein Array, eine Reihe von sechs `uint16_t`-Werten unter einem Namen. Es ist die Kopie der Register
`0x02` bis `0x07` im Arduino. Der Sketch ändert immer zuerst diese Kopie und schickt sie dann an den Chip.
`regs[REG_VOLUME]` ist zum Beispiel der Eintrag Nummer 3, also Register `0x05`.

## Globale Variablen

```cpp
rgb_lcd lcd;
uint16_t chipId = 0;
uint16_t freq = FREQ_START;
int volumeRaw = 0;
bool buttonWasPressed = false;
bool lightOn = true;

char line[16];
uint8_t lineLength = 0;
```

Variablen außerhalb jeder Funktion heißen global. Alle Funktionen können sie lesen und ändern, und sie behalten
ihren Wert zwischen zwei Durchläufen von `loop()`.

- `lcd` ist das Objekt für das Display aus der Bibliothek `rgb_lcd.h`. Ein Objekt bündelt Daten und Funktionen,
  etwa `lcd.print()`.
- `freq` ist die eingestellte Frequenz, `chipId` die Kennung des Chips.
- `volumeRaw` ist der letzte Messwert des Drehreglers (0 bis 1023). `int` ist eine ganze Zahl mit Vorzeichen.
- `bool` ist ein Wahrheitswert mit `true` oder `false`. `buttonWasPressed` merkt sich den Zustand des Tasters
  beim letzten Durchlauf, `lightOn` den der Beleuchtung.
- `line` ist ein Array aus 16 Zeichen (`char`) für die Eingabezeile der Konsole, `lineLength` zählt die
  bisher gelesenen Zeichen.

## setup()

```cpp
volumeRaw = analogRead(VOLUME_PIN);
setVolumeLevel(volumeRaw / 64);

if (!radioBegin()) {
  showLine(1, F("Kein Radio"));
  Serial.println(F("RDA5807 antwortet nicht, Verkabelung pruefen"));
  while (true) {}
}
```

Vorher startet `setup()` die serielle Schnittstelle mit 9600 Baud (Bit pro Sekunde), den I2C-Bus mit
`Wire.begin()` und das LCD. `pinMode(BUTTON_PIN, INPUT)` macht den Tasterpin zum Eingang.

`analogRead()` misst die Spannung am Drehregler und liefert 0 bis 1023. Geteilt durch 64 ergibt das eine Stufe
von 0 bis 15, denn bei ganzen Zahlen fällt der Rest weg (1023 / 64 = 15). Der Sketch setzt die Lautstärke,
bevor er das Radio einschaltet, damit es nicht zu laut startet.

`radioBegin()` liefert `false`, wenn der Chip nicht antwortet. Das `!` kehrt den Wert um. Dann zeigt das LCD
„Kein Radio“, und `while (true) {}` hält den Sketch für immer an, weil diese Schleife nie endet.

`F("...")` legt einen festen Text im Flash-Speicher ab statt im knappen Arbeitsspeicher (RAM). Der Uno hat nur
2 KB RAM, aber 32 KB Flash. Der Sketch nutzt `F()` deshalb bei allen Texten.

Danach gibt `setup()` die Chip-ID aus, stellt die Startfrequenz ein und zeigt Frequenz, Lautstärke, Hilfe und
Status.

## loop() und der Taster

```cpp
bool pressed = digitalRead(BUTTON_PIN) == HIGH;
if (pressed && !buttonWasPressed) {
  seekNext(true);
}
buttonWasPressed = pressed;

updateVolume();
delay(20);
```

`digitalRead()` liefert `HIGH`, solange der Taster gedrückt ist. Würde der Sketch bei jedem `HIGH` suchen,
liefe die Suche bei gedrücktem Taster immer wieder an. Deshalb vergleicht er mit dem letzten Durchlauf und
reagiert nur auf den Wechsel von „nicht gedrückt“ zu „gedrückt“. `&&` bedeutet „und“.

Ein mechanischer Taster prellt. Beim Drücken federt der Kontakt einige Millisekunden lang und schließt und
öffnet dabei mehrmals. Das `delay(20)` am Ende pausiert jeden Durchlauf 20 Millisekunden. Bis zur nächsten
Abfrage ist das Prellen vorbei, und ein Druck zählt nur einmal. Diese Technik heißt Entprellen.

## Lautstärke mit dem Drehregler

```cpp
void updateVolume() {
  int raw = analogRead(VOLUME_PIN);
  int diff = raw - volumeRaw;
  if (abs(diff) <= VOLUME_JITTER) return;

  bool changed = raw / 64 != volumeRaw / 64;
  volumeRaw = raw;
  if (changed) changeVolume(raw / 64);
}
```

`abs()` liefert den Betrag einer Zahl, also ohne Minus. Schwankt der Messwert um höchstens 5, verlässt
`return` die Funktion sofort. Sonst prüft sie, ob sich die Stufe (Messwert / 64) geändert hat. Nur dann ruft
sie `changeVolume()` auf. So bleibt eine Lautstärke, die per Konsole gesetzt wurde, so lange stehen, bis der
Drehregler eine neue Stufe erreicht.

`changeVolume()`, `changeFrequency()` und `toggleMute()` folgen demselben Muster. Sie ändern die Kopie in
`regs`, schicken die Register an den Chip und aktualisieren LCD und serielle Statusmeldung.

## Bit-Operationen

Der Sketch ändert einzelne Bits in den Registern, ohne die übrigen anzufassen. Dafür gibt es diese Operatoren:

| Operator | Wirkung | Beispiel im Sketch |
|---|---|---|
| `a \| b` | setzt die Bits aus `b` | `regs[REG_CTRL] \|= unmute;` |
| `a & b` | behält nur die Bits, die auch in `b` gesetzt sind | `regs[REG_VOLUME] & VOLUME_MASK` liest die Lautstärke |
| `~b` | kehrt alle Bits um | `regs[REG_CTRL] &= ~CTRL_UNMUTE;` löscht das Ton-Bit |
| `a ^ b` | kippt die Bits aus `b` | `regs[REG_CTRL] ^= CTRL_UNMUTE;` schaltet den Ton um |
| `a << n` | schiebt die Bits um `n` Stellen nach links | `(newFreq - FREQ_BAND) << 6` |

`x |= y` ist die Kurzform von `x = x | y`, entsprechend bei `&=` und `^=`.

```cpp
void setVolumeLevel(uint8_t level) {
  regs[REG_VOLUME] = (regs[REG_VOLUME] & ~VOLUME_MASK) | (level & VOLUME_MASK);
}
```

`setVolumeLevel()` löscht zuerst die vier Lautstärke-Bits und setzt dann die neue Stufe hinein. Die übrigen
Bits des Registers, etwa die Suchschwelle, bleiben unverändert. `volumeLevel()` liest die Stufe mit `&` wieder
aus, `isMuted()` prüft das Ton-Bit.

## Frequenz und Sendersuche

```cpp
uint16_t nextFrequency(bool up) {
  if (up) return freq >= FREQ_MAX ? FREQ_MIN : freq + 1;
  return freq <= FREQ_MIN ? FREQ_MAX : freq - 1;
}
```

`bedingung ? a : b` ist eine Kurzform von `if`. Ist die Bedingung wahr, gilt `a`, sonst `b`. Am oberen Ende des
Bands geht es also unten weiter und umgekehrt.

`seekNext()` sucht den nächsten Sender:

```cpp
uint16_t start = freq;
uint16_t unmute = regs[REG_CTRL] & CTRL_UNMUTE;
regs[REG_CTRL] &= ~CTRL_UNMUTE;
do {
  freq = nextFrequency(up);
  found = tune(freq) && freq != FREQ_SPUR;
  showFrequency();
} while (!found && freq != start);
regs[REG_CTRL] |= unmute;
writeRegisters(REG_COUNT);
```

Zuerst merkt sich die Funktion die Startfrequenz und ob der Ton an war, dann schaltet sie den Ton ab. So
rauscht es während der Suche nicht. Die `do ... while`-Schleife läuft mindestens einmal und wiederholt sich,
solange kein Sender gefunden ist und die Startfrequenz noch nicht wieder erreicht wurde. Bei jedem Schritt
stellt `tune()` die nächste Frequenz ein, danach zeigt `showFrequency()` sie auf dem LCD. Danach setzt die Funktion das Ton-Bit nur
dann wieder, wenn es vorher gesetzt war. Ein stummes Radio bleibt also stumm.

Findet die Suche in einer ganzen Runde nichts, zeigt das LCD zwei Sekunden lang „Kein Sender“. `freq` steht
dann wieder auf der Startfrequenz, weil die Schleife genau dort aufgehört hat. Während der Suche fragt der
Sketch weder Taster noch Drehregler noch Konsole ab.

## Konsole lesen

```cpp
while (Serial.available()) {
  char c = Serial.read();
  if (c == '\n' || c == '\r') {
    ...
  } else if (lineLength < sizeof(line) - 1) {
    line[lineLength++] = c;
  } else {
    lineLength = sizeof(line);
  }
}
```

`Serial.available()` gibt an, wie viele Zeichen vom PC angekommen sind. Die Schleife liest sie einzeln. Normale
Zeichen hängt sie an `line` an. `lineLength++` erhöht den Zähler nach dem Speichern um 1. `sizeof(line)` ist die
Größe des Arrays, also 16. Ein Platz bleibt frei für das Zeichen `'\0'`, mit dem in C jede Zeichenkette endet.
Passt ein Zeichen nicht mehr hinein, setzt der Sketch `lineLength` auf 16 und merkt sich so, dass die Zeile zu
lang ist.

Ein Zeilenende (`'\n'` oder `'\r'`, `||` bedeutet „oder“) schließt die Zeile ab. Die Funktion hängt `'\0'` an
und ruft `handleCommand()` auf, bei einer zu langen Zeile meldet sie „Eingabe zu lang“. Leere Zeilen übergeht
sie. So zählt ein Zeilenende aus zwei Zeichen (`"\r\n"`) nur einmal.

## Kommandos auswerten

```cpp
char command = tolower(text[0]);
const char *value = text + 1;
while (*value == ' ') value++;
```

`tolower()` macht aus einem Großbuchstaben einen Kleinbuchstaben, damit `F` und `f` gleich wirken. `value` ist
ein Zeiger, er zeigt auf ein Zeichen im Text. `text + 1` zeigt auf das zweite Zeichen, `*value` liest das
Zeichen, auf das der Zeiger zeigt. Die `while`-Schleife schiebt den Zeiger über Leerzeichen hinweg. Danach zeigt
`value` auf den Wert hinter dem Kommandobuchstaben, bei `f 104.3` also auf `104.3`.

Für `f` rechnet `parseFrequency()` den Text in 100-kHz-Schritte um. Für `v` wandelt `strtoul()` den Text in eine
Zahl um und setzt den Zeiger `end` hinter die letzte Ziffer. Steht dort nicht das Ende des Textes (`'\0'`), war
die Eingabe ungültig. Die übrigen Kommandos haben keinen Wert und laufen über `switch`:

```cpp
switch (command) {
  case '+': changeFrequency(nextFrequency(true)); break;
  case '>': seekNext(true); break;
  case 'm': toggleMute(); break;
  ...
  default: Serial.println(F("Unbekannte Eingabe, h zeigt die Hilfe"));
}
```

`switch` springt zu dem `case`, der zum Wert passt. `break` beendet den Block, `default` greift, wenn kein `case`
passt. `case 'h':` und `case '?':` stehen direkt untereinander, beide führen zu `printHelp()`.

`parseFrequency()` liest zuerst die ganzen Megahertz, etwa `104`, und multipliziert sie mit 10. Folgen ein Punkt
oder Komma und eine Ziffer, addiert sie diese Ziffer. `end[1] - '0'` macht dabei aus dem Zeichen `'3'` die Zahl
3, weil die Ziffern im Zeichensatz direkt hintereinander liegen. Bleibt danach noch Text übrig oder liegt die
Frequenz außerhalb des Bands, liefert die Funktion 0 als Zeichen für eine ungültige Eingabe.

## Anzeige

`showFrequency()` schreibt die Frequenz in die erste LCD-Zeile. `freq / 10` ergibt die Megahertz, `freq % 10`
den Rest der Division, also die Nachkommastelle. Unter 100 MHz setzt sie ein Leerzeichen davor, damit der
Punkt immer an derselben Stelle steht. Die Leerzeichen nach „MHz“ überschreiben Reste älterer Texte.

`showLine()` löscht eine Zeile mit 16 Leerzeichen und schreibt dann den Text. `showVolume()` zeigt in der
zweiten Zeile „Stumm“ oder „Lautstaerke“ mit der Stufe.

`printStatus()` gibt Frequenz, Lautstärke und Stummschaltung seriell aus. Dazu liest sie zwei Statusregister
des Chips. `status[1] >> 9` schiebt die Bits um neun Stellen nach rechts und holt so die Signalstärke (0 bis
127) aus den oberen sieben Bits von Register `0x0B`.

## Mit dem Chip sprechen

```cpp
bool writeRegisters(uint8_t count) {
  Wire.beginTransmission(RADIO_ADDRESS);
  for (uint8_t i = 0; i < count; i++) {
    Wire.write(highByte(regs[i]));
    Wire.write(lowByte(regs[i]));
  }
  return Wire.endTransmission() == 0;
}
```

`writeRegisters()` schickt die ersten `count` Register ab `0x02`. Ein I2C-Paket beginnt mit
`beginTransmission()` und der Adresse. Die `for`-Schleife zählt `i` von 0 bis `count - 1`. I2C überträgt
einzelne Bytes, deshalb zerlegt der Sketch jedes 16-Bit-Register in das obere (`highByte`) und das untere Byte
(`lowByte`). `endTransmission()` sendet das Paket und liefert 0, wenn der Chip jedes Byte bestätigt hat.

`readRegisters()` liest umgekehrt `count` Register ab `0x0A`. `Wire.requestFrom()` fordert die Bytes an und
liefert, wie viele angekommen sind. Fehlen welche, gibt die Funktion `false` zurück. `word(high, low)` setzt
zwei Bytes wieder zu einem 16-Bit-Wert zusammen. Das Ergebnis landet im Array `data`, das der Aufrufer
übergibt.

```cpp
bool radioBegin() {
  uint16_t ctrl = regs[REG_CTRL];
  regs[REG_CTRL] = CTRL_SOFT_RESET;
  bool ok = writeRegisters(1);
  regs[REG_CTRL] = ctrl;
  ...
}
```

`radioBegin()` setzt den Chip zuerst zurück. Dafür schreibt sie kurz nur das Reset-Bit in Register `0x02` und
stellt danach den alten Wert in der Kopie wieder her. Nach 50 ms liest sie fünf Statusregister. Das letzte,
Register `0x0E`, enthält die Chip-ID. Dann schaltet sie den Chip mit Register `0x02` ein, wartet 600 ms, bis der
Quarz schwingt, und schreibt alle sechs Register.

```cpp
regs[REG_CHAN] = ((newFreq - FREQ_BAND) << 6) | CHAN_TUNE;
bool ok = writeRegisters(REG_COUNT);
regs[REG_CHAN] &= ~CHAN_TUNE;
```

`tune()` rechnet die Frequenz in eine Kanalnummer um (Abstand zu 87,0 MHz in 100-kHz-Schritten). Die
Kanalnummer gehört in die oberen Bits von Register `0x03`, deshalb schiebt der Sketch sie um sechs Stellen nach
links. Das Bit `CHAN_TUNE` startet die Abstimmung. Nach dem Schreiben löscht der Sketch es in der Kopie, damit
spätere Schreibzugriffe, etwa für die Lautstärke, nicht neu abstimmen.

Danach fragt `tune()` bis zu fünfmal im Abstand von 30 ms das Statusregister ab. Sobald der Chip das Ende der
Abstimmung meldet, liefert die Funktion, ob dort ein Sender liegt. Der RDA5808 meldet das Ende nicht, bei ihm
wertet der Sketch den Status gleich beim ersten Lesen aus.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| `const` | benannter Wert, der sich nicht ändert |
| `uint8_t`, `uint16_t` | ganze Zahlen ohne Vorzeichen mit 8 oder 16 Bit |
| `bool` | Wahrheitswert, `true` oder `false` |
| Array | Reihe gleichartiger Werte unter einem Namen, Zugriff über die Nummer in `[ ]` |
| `enum` | Namen für fortlaufende Zahlen ab 0 |
| globale Variable | Variable außerhalb jeder Funktion, behält ihren Wert |
| Register | Speicherplatz in einem Chip, dessen Bits Einstellungen festlegen |
| Maske | Zahl, in der genau die Bits gesetzt sind, um die es geht |
| hexadezimal | Zahl zur Basis 16, geschrieben mit `0x`, eine Ziffer steht für vier Bit |
| I2C | Bus mit zwei Leitungen, Bauteile werden über ihre Adresse angesprochen |
| Entprellen | Mehrfachauslösung eines federnden Tasters unterdrücken |
| Zeiger | Variable, die auf eine Stelle im Speicher zeigt, `*` liest den Wert dort |
| `F("...")` | legt einen Text im Flash-Speicher ab und spart RAM |
| Baud | Übertragungsgeschwindigkeit in Bit pro Sekunde |
