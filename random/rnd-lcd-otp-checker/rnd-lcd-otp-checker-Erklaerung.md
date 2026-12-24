# rnd-lcd-otp-checker: So funktioniert der Code

Der Sketch erzeugt aus elektrischem Rauschen ein Einmalpasswort mit Token, zeigt beide auf einem 20x4-LCD und
prüft Passwörter, die über die serielle Konsole kommen. Bedienung und Verkabelung beschreibt
[rnd-lcd-otp-checker.md](rnd-lcd-otp-checker.md).

## Überblick

Jeder Arduino-Sketch hat zwei Pflichtfunktionen. `setup()` läuft einmal nach dem Einschalten, `loop()` ruft
der Arduino danach immer wieder auf. Eine Funktion ist ein benannter Block aus Befehlen, den andere Stellen im
Code über seinen Namen starten.

`setup()` startet LCD und Schnittstelle, sammelt eine Weile Zufall und erzeugt das erste Passwort. Jeder
Durchlauf von `loop()` erledigt dann vier Aufgaben:

1. eine weitere Runde Rauschen in den Zufallsspeicher mischen (`collectNoise(1)`)
2. bei Tastendruck oder nach 60 Sekunden ein neues Passwort erzeugen (`newPassword()`)
3. angekommene Zeichen von der Konsole lesen und eine fertige Zeile prüfen (`readSerial()`)
4. die Restzeit auf dem LCD aktualisieren, sobald sich die Sekunde ändert (`showRemaining()`)

Keine dieser Aufgaben wartet mit `delay()`. Deshalb reagiert der Sketch gleichzeitig auf Taster, Konsole und
Zeit.

## Bibliotheken und Einstellungen

```cpp
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 20, 4);
```

`#include` bindet eine Bibliothek ein, also fertigen Code von anderen Entwicklern. `Wire.h` gehört zum Arduino
und spricht den I2C-Bus an. I2C ist eine Verbindung über zwei Leitungen (SDA für Daten, SCL für den Takt), an
der mehrere Bausteine mit je eigener Adresse hängen. `LiquidCrystal_I2C.h` steuert ein LCD mit I2C-Adapter.
`lcd(0x27, 20, 4)` legt ein Objekt für das LCD an der Adresse `0x27` mit 20 Zeichen und 4 Zeilen an. Ein Objekt
bündelt Daten und Befehle, aufgerufen mit einem Punkt, zum Beispiel `lcd.print()`.

```cpp
const uint8_t BUTTON_PIN = 4;
const uint8_t NOISE_PINS[] = {A0, A1, A2, A3};
const uint8_t NOISE_PIN_COUNT = sizeof(NOISE_PINS);

const uint16_t START_ROUNDS = 512;
const uint8_t FRESH_ROUNDS = 32;
const uint8_t VALID_SECONDS = 60;
const uint8_t DEBOUNCE_MS = 30;
```

`const` legt eine Konstante an, einen Wert mit Namen, der sich im Programm nicht ändert. Davor steht der
Datentyp. `uint8_t` fasst ganze Zahlen von 0 bis 255, `uint16_t` von 0 bis 65535.

`NOISE_PINS` ist ein Array, eine Reihe von Werten gleichen Typs unter einem Namen. Es enthält die vier
Analogeingänge, die als Rauschquelle dienen. A4 und A5 fehlen, weil dort beim Uno der I2C-Bus liegt.
`sizeof(NOISE_PINS)` ist die Größe des Arrays in Byte. Jeder Eintrag belegt ein Byte, also ergibt das 4.

`START_ROUNDS` und `FRESH_ROUNDS` legen fest, wie viele Runden Rauschen der Sketch vor dem ersten und vor jedem
weiteren Passwort sammelt. `VALID_SECONDS` ist die Gültigkeit eines Passworts, `DEBOUNCE_MS` die Zeit für das
Entprellen des Tasters.

```cpp
const char ALPHABET[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
const uint8_t PASSWORD_LENGTH = 10;
char password[PASSWORD_LENGTH + 1];
char token[PASSWORD_LENGTH + 1];
```

`ALPHABET` enthält die 32 erlaubten Zeichen, ohne `I`, `O`, `0` und `1`. `char` ist ein einzelnes Zeichen.
`password` und `token` sind Puffer für je 10 Zeichen. Der elfte Platz nimmt das Endezeichen `'\0'` auf, mit dem
in C jeder Text endet.

## Der Entropie-Pool

```cpp
uint32_t pool[16] = {0x61707865, 0x3320646e, 0x79622d32, 0x6b206574};
```

Entropie ist ein Maß für echten Zufall. Der Pool ist ein Array aus 16 Zahlen vom Typ `uint32_t` (je 32 Bit, also
64 Byte zusammen). In ihm sammelt der Sketch das Rauschen und rührt es immer wieder durch. Die vier Startwerte
sind die festen Konstanten des Verschlüsselungsverfahrens ChaCha20, die übrigen zwölf Plätze beginnen mit 0.
`0x` kennzeichnet Zahlen im Hexadezimalsystem.

Würde der Pool nur aus Nullen bestehen, käme beim Mischen wieder nur Null heraus. Die Konstanten sorgen dafür,
dass die Mischfunktion von Anfang an etwas zu verarbeiten hat.

## Weitere globale Variablen

Variablen außerhalb jeder Funktion heißen global, alle Funktionen können sie lesen und ändern.

| Variable | Inhalt |
|---|---|
| `generatedAt` | Zeitpunkt in ms, zu dem das aktuelle Passwort entstand |
| `shownSeconds` | Restzeit, die zuletzt auf dem LCD stand |
| `lightOn` | ob die Beleuchtung an ist (`bool`, also `true` oder `false`) |
| `buttonHeld` | ob der Taster gerade als gedrückt gilt |
| `lastHighAt` | Zeitpunkt, zu dem der Taster zuletzt gedrückt gelesen wurde |
| `line`, `lineLength` | Eingabezeile von der Konsole und Zahl der Zeichen darin |

`line` hat zwölf Plätze, einen mehr als ein Passwort mit Endezeichen braucht. Ist eine Eingabe zu lang, steht
dadurch ein elftes Zeichen im Puffer. Der Vergleich mit dem Passwort schlägt dann fehl, statt dass eine
abgeschnittene Eingabe zufällig passt.

## setup()

```cpp
Serial.begin(9600);
pinMode(BUTTON_PIN, INPUT);
lcd.init();
lcd.backlight();
lcd.setCursor(0, 0);
lcd.print(F("OTP Generator"));

collectNoise(START_ROUNDS);
newPassword();
Serial.println(F("Bereit, Passwort eingeben"));
```

`Serial.begin(9600)` startet die serielle Schnittstelle, die Textverbindung zum PC über USB, mit 9600 Baud.
`pinMode()` macht D4 zum Eingang für den Taster. Danach schaltet der Sketch das LCD mit Beleuchtung ein und
schreibt die Überschrift in Zeile 0. `F("...")` legt den Text im Flash-Speicher ab statt im knappen
Arbeitsspeicher (2 KB beim Uno).

Dann sammelt er 512 Runden Rauschen, erzeugt das erste Passwort und meldet sich auf der Konsole.

## loop()

```cpp
collectNoise(1);
if (buttonPressed() || millis() - generatedAt >= VALID_SECONDS * 1000UL) {
  newPassword();
}
readSerial();
showRemaining();
```

`millis()` liefert die Millisekunden seit dem Start. `millis() - generatedAt` ist das Alter des Passworts. Ist es
60 000 ms oder älter, oder wurde der Taster gedrückt, entsteht ein neues Passwort. `||` heißt „oder“. Das `UL`
hinter `1000` macht die Zahl zu einem `unsigned long` (32 Bit ohne Vorzeichen), damit das Produkt 60 000 nicht
überläuft.

Die Subtraktion liefert auch dann das richtige Alter, wenn `millis()` nach etwa 49,7 Tagen wieder bei 0
beginnt. Das liegt daran, dass vorzeichenlose Zahlen beim Rechnen genauso umlaufen.

## collectNoise()

```cpp
void collectNoise(uint16_t rounds) {
  while (rounds--) {
    for (uint8_t i = 0; i < NOISE_PIN_COUNT; i++) {
      pool[4 + i] ^= analogRead(NOISE_PINS[i]);
      pool[8 + i] ^= micros();
    }
    mixPool();
  }
}
```

`rounds` ist ein Parameter, ein Wert, den der Aufrufer mitgibt. `while (rounds--)` wiederholt den Block so oft,
wie `rounds` angibt. Bei jedem Durchlauf zählt `rounds--` um eins herunter, bei 0 endet die Schleife.

Die `for`-Schleife geht die vier Pins durch. `analogRead()` misst die Spannung an einem Analogeingang als Zahl
von 0 bis 1023. Ein offener Eingang fängt Störungen aus der Umgebung auf, die unteren Stellen der Messwerte
schwanken deshalb. `micros()` liefert die Mikrosekunden seit dem Start. Wie lange eine Messung genau dauert,
schwankt ebenfalls leicht.

`^=` verknüpft den alten Wert mit dem neuen per XOR (exklusives Oder). XOR ändert jedes Bit, an dem der neue
Wert eine 1 hat. So geht kein bisher gesammelter Zufall verloren. Nach jeder Runde rührt `mixPool()` den ganzen
Pool durch.

## mixPool() und quarterRound()

```cpp
void quarterRound(uint8_t a, uint8_t b, uint8_t c, uint8_t d) {
  pool[a] += pool[b]; pool[d] = rotateLeft(pool[d] ^ pool[a], 16);
  pool[c] += pool[d]; pool[b] = rotateLeft(pool[b] ^ pool[c], 12);
  pool[a] += pool[b]; pool[d] = rotateLeft(pool[d] ^ pool[a], 8);
  pool[c] += pool[d]; pool[b] = rotateLeft(pool[b] ^ pool[c], 7);
}
```

Das ist die Viertelrunde aus ChaCha20. Sie nimmt vier Zahlen des Pools und verknüpft sie mit Addition, XOR und
Rotation. `rotateLeft()` schiebt die Bits einer Zahl nach links, die links herausfallenden Bits kommen rechts
wieder herein:

```cpp
return (value << bits) | (value >> (32 - bits));
```

`<<` und `>>` verschieben Bits, `|` setzt ein Bit, wenn es in einem der beiden Werte gesetzt ist.

`mixPool()` ruft die Viertelrunde zehnmal achtfach auf, zuerst über die Spalten und dann über die Diagonalen der
als 4x4 gedachten Tabelle. Das sind die 20 Runden von ChaCha20. Danach hängt jedes Bit des Pools von jedem
anderen ab. Ändert sich ein einziges Bit im Rauschen, sieht der ganze Pool anders aus.

## randomText() und newPassword()

```cpp
for (uint8_t i = 0; i < PASSWORD_LENGTH; i++) {
  uint8_t index = (pool[4 + i / 2] >> (i % 2 * 5)) & 31;
  target[i] = ALPHABET[index];
}
target[PASSWORD_LENGTH] = '\0';
mixPool();
```

`randomText()` bekommt mit `char *target` einen Zeiger auf den Puffer, den es füllen soll. Ein Zeiger ist die
Speicheradresse einer Variablen, die Funktion schreibt also direkt in `password` oder `token`.

Für jedes Zeichen nimmt der Code 5 Bit aus dem Pool. 5 Bit ergeben eine Zahl von 0 bis 31, genau ein Platz im
32 Zeichen langen Alphabet. Deshalb ist jedes Zeichen gleich wahrscheinlich.

* `i / 2` teilt ganzzahlig, die Zeichen 0 und 1 kommen aus `pool[4]`, 2 und 3 aus `pool[5]` und so weiter.
* `i % 2` ist der Rest beim Teilen durch 2, also 0 oder 1. Mal 5 ergibt das eine Verschiebung um 0 oder 5 Bit.
* `& 31` behält nur die untersten 5 Bit.

Am Ende folgt das Endezeichen. Danach mischt der Code den Pool erneut, damit der nächste Aufruf andere Bits
bekommt.

`newPassword()` sammelt zuerst 32 frische Runden Rauschen, erzeugt dann Passwort und Token und schreibt beide
auf das LCD. Zum Schluss merkt es sich den Zeitpunkt in `generatedAt`. `shownSeconds = 0` erzwingt, dass
`showRemaining()` die Restzeit gleich neu anzeigt.

## showRemaining()

```cpp
uint32_t elapsed = (millis() - generatedAt) / 1000;
if (elapsed >= VALID_SECONDS) return;
uint8_t seconds = VALID_SECONDS - elapsed;
if (seconds == shownSeconds) return;
shownSeconds = seconds;
```

Die Funktion rechnet die verstrichenen Sekunden aus. `return` verlässt die Funktion vorzeitig, wenn die Zeit
abgelaufen ist oder die Anzeige schon stimmt. Nur wenn sich die Restzeit geändert hat, schreibt sie in Zeile 2.
Das spart Schreibvorgänge auf dem langsamen I2C-Bus. Bei weniger als 10 Sekunden setzt sie ein Leerzeichen
davor, damit die Zahl rechtsbündig bleibt und keine alte Ziffer stehen bleibt.

## buttonPressed() und das Entprellen

```cpp
uint32_t now = millis();
if (digitalRead(BUTTON_PIN) == HIGH) {
  lastHighAt = now;
  if (buttonHeld) return false;
  buttonHeld = true;
  return true;
}
if (now - lastHighAt >= DEBOUNCE_MS) buttonHeld = false;
return false;
```

`digitalRead()` liefert `HIGH`, wenn der Taster gedrückt ist. Ein mechanischer Taster prellt. Beim Drücken und
Loslassen schließt und öffnet der Kontakt einige Millisekunden lang mehrmals. Ohne Gegenmaßnahme zählte ein
Druck mehrfach.

Die Funktion meldet `true` nur beim ersten `HIGH`, danach steht `buttonHeld` auf `true`. Losgelassen gilt der
Taster erst, wenn er 30 ms am Stück `LOW` war. Kurze Unterbrechungen durch das Prellen setzen `lastHighAt` immer
wieder neu und lösen deshalb keinen zweiten Druck aus.

## readSerial() und checkPassword()

```cpp
while (Serial.available() > 0) {
  char c = Serial.read();
  if (c == '#') {
    toggleLight();
  } else if (c == '\n' || c == '\r') {
    if (lineLength == 0) continue;
    line[lineLength] = '\0';
    lineLength = 0;
    checkPassword();
  } else if (c != ' ' && lineLength < sizeof(line) - 1) {
    line[lineLength++] = toupper(c);
  }
}
```

`Serial.available()` gibt an, wie viele Zeichen vom PC angekommen sind, `Serial.read()` holt das nächste. Die
Schleife liest alle wartenden Zeichen und entscheidet für jedes:

* `#` schaltet sofort die Beleuchtung um (`toggleLight()`).
* `'\n'` oder `'\r'` sind die Zeichen für das Zeilenende. Ist die Zeile leer, überspringt `continue` das Zeichen.
  Das passiert bei einer leeren Eingabe und beim zweiten Zeichen von `"\r\n"`. Sonst schließt der Code die Zeile
  mit `'\0'` ab und prüft sie.
* Andere Zeichen außer Leerzeichen kommen in die Zeile, solange Platz ist. `toupper()` macht aus Kleinbuchstaben
  Großbuchstaben, damit die Schreibweise egal ist.

`checkPassword()` vergleicht die Zeile mit `strcmp()` mit dem Passwort. `strcmp()` gibt 0 zurück, wenn beide
Texte gleich sind. Dann sendet der Sketch `OK` und den Token und erzeugt sofort ein neues Paar. Sonst antwortet
er mit `Falsch oder abgelaufen`, und das Passwort bleibt gültig.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| Analogeingang | Pin, der eine Spannung als Zahl von 0 bis 1023 misst |
| Array | mehrere Werte gleichen Typs unter einem Namen, angesprochen über eine Nummer ab 0 |
| ChaCha20 | Verschlüsselungsverfahren, dessen Mischfunktion hier den Pool durchrührt |
| Endezeichen `'\0'` | markiert in C das Ende eines Textes |
| Entprellen | verhindert, dass das Flattern eines Tasterkontakts als mehrere Drücke zählt |
| Entropie | Menge an echtem Zufall in Daten |
| `F("...")` | legt einen festen Text im Flash statt im RAM ab |
| Funktion | benannter Block aus Befehlen, der über seinen Namen aufgerufen wird |
| I2C | Bus mit zwei Leitungen (SDA, SCL) für mehrere Bausteine mit eigener Adresse |
| `millis()`, `micros()` | Milli- bzw. Mikrosekunden seit dem Start |
| Objekt | bündelt Daten und Befehle für einen Baustein, Aufruf mit Punkt |
| Parameter | Wert, den der Aufrufer einer Funktion mitgibt |
| Rotation | Bits verschieben, herausfallende Bits kommen auf der anderen Seite wieder herein |
| serielle Schnittstelle | Textverbindung zwischen Arduino und PC über USB |
| XOR (`^`) | Bitverknüpfung, die jedes Bit umkehrt, an dem der zweite Wert eine 1 hat |
| Zeiger | Speicheradresse einer Variablen |
