# lcd_rom: So funktioniert der Code

Der Sketch zeigt zwei Textzeilen auf einem Grove-RGB-LCD (16x2). Der PC setzt die Zeilen über serielle
Kommandos, ein I2C-EEPROM speichert sie dauerhaft. Bedienung und Verkabelung beschreibt
[lcd_rom.md](lcd_rom.md).

## Überblick

Jeder Arduino-Sketch hat zwei Pflichtfunktionen. `setup()` läuft einmal nach dem Einschalten, `loop()` danach
immer wieder. In `setup()` startet der Sketch LCD, EEPROM und serielle Schnittstelle und liest die beiden
gespeicherten Zeilen aus dem EEPROM. `loop()` reicht eingehende Zeichen an die Bibliothek CmdMessenger weiter,
die für jedes vollständige Kommando eine passende Funktion aufruft. Alle drei Sekunden schaut `loop()` nach, ob
sich eine Zeile geändert hat, und schreibt das LCD dann neu.

Der Sketch hält die Texte an zwei Stellen. Im Arbeitsspeicher (RAM) liegen sie in der Variablen `record`, von
dort holt sie das LCD. Das RAM verliert seinen Inhalt beim Ausschalten. Im EEPROM bleiben die Texte auch ohne
Strom erhalten. Kommando 3 ändert nur das RAM, Kommando 5 RAM und EEPROM.

## Bibliotheken und Einstellungen

```cpp
#include <Wire.h>
#include "rgb_lcd.h"
rgb_lcd lcd;
const int colorFull = 255;
const int colorZero = 0;
const int colorGrey = 100;
bool updatelcd = true;
```

`#include` bindet eine Bibliothek ein, also fertigen Code für ein Bauteil oder eine Aufgabe. `Wire.h` ist die
Arduino-Bibliothek für I2C. I2C ist ein Bus mit zwei Leitungen (SDA für Daten, SCL für den Takt), an dem
mehrere Bauteile hängen. Jedes Bauteil hat eine eigene Adresse, über die der Arduino es anspricht. Hier hängen
LCD und EEPROM am selben Bus. `rgb_lcd.h` steuert das Grove-LCD mit farbiger Hintergrundbeleuchtung,
`rgb_lcd lcd;` legt dafür das Objekt `lcd` an. Ein Objekt bündelt Daten und Funktionen, etwa `lcd.print()`.

`const int colorFull = 255;` legt eine Konstante an. `int` ist der Datentyp für ganze Zahlen, `const` heißt,
dass sich der Wert nicht mehr ändert. Die drei Farbwerte gelten für die Kanäle Rot, Grün und Blau der
Beleuchtung, jeweils von 0 (aus) bis 255 (voll). `bool updatelcd` ist ein Wahrheitswert (`true` oder `false`)
und merkt sich, ob das LCD neu geschrieben werden muss.

```cpp
#include <I2C_eeprom.h>
I2C_eeprom ee(0x50);
int eepromoffset = 61;
```

Ein EEPROM ist ein Speicherchip, der seinen Inhalt ohne Strom behält. Die Bibliothek `I2C_eeprom` liest und
schreibt ihn über I2C, `0x50` ist seine Adresse (das `0x` steht für eine hexadezimale Zahl). Die Texte beginnen
ab Speicherstelle 61.

## Datentyp für die Zeilen

```cpp
typedef struct
{
  String one;
  String two;
}  server_type;

const int recordlen = 1;
server_type record[recordlen + 1];
int recordnumber = 0;
```

Ein `struct` fasst mehrere Variablen zu einem neuen Datentyp zusammen. `server_type` enthält zwei
Zeichenketten vom Typ `String`, eine pro LCD-Zeile. `record` ist ein Array aus zwei solchen Einträgen. Ein
Array ist eine Reihe gleichartiger Werte unter einem Namen, der Zugriff läuft über die Nummer in eckigen
Klammern, gezählt ab 0. Der Sketch benutzt nur `record[0]`, weil `recordnumber` immer 0 bleibt.

`line` und `charnumber` nehmen die Argumente der Kommandos auf, `blocksize = 20` ist die Länge einer Zeile im
EEPROM.

## Kommandos mit CmdMessenger

```cpp
#include <CmdMessenger.h>
CmdMessenger cmdMessenger = CmdMessenger(Serial);
enum
{
  kAcknowledge, kError, readstring, writestring, readromt, writeromt, result
};
```

CmdMessenger ist ein serielles Kommandoprotokoll. Der PC schickt Zeilen wie `5,1,20,:-);`. Die erste Zahl
wählt das Kommando, danach folgen durch Komma getrennt die Argumente, das Semikolon beendet das Kommando.
CmdMessenger zerlegt die Zeile und ruft die hinterlegte Funktion auf.

`enum` vergibt Namen für fortlaufende Zahlen ab 0. `kAcknowledge` ist 0, `kError` 1, `readstring` 2,
`writestring` 3, `readromt` 4, `writeromt` 5 und `result` 6.

```cpp
cmdMessenger.attach(OnUnknownCommand);
cmdMessenger.attach(readstring, readstrings);
cmdMessenger.attach(writestring, writestrings);
cmdMessenger.attach(readromt, readroms);
cmdMessenger.attach(writeromt, writeroms);
```

`attach()` verbindet eine Kommandonummer mit einer Funktion. Solche Funktionen heißen Callbacks, weil die
Bibliothek sie später aufruft. Ohne Nummer gilt die Funktion für alle unbekannten Kommandos. Die Funktion
`OnArduinoReady()` steht im Code, wird aber nirgends aufgerufen.

## setup()

```cpp
lcd.begin(16, 2);
lcd.setRGB(colorZero, colorZero, colorFull);
ee.begin();
Serial.begin(9600);
cmdMessenger.printLfCr();
attachCommandCallbacks();
cmdMessenger.sendCmd(kAcknowledge, "Arduino has started!");
initfromrom();
```

Der Sketch startet das LCD mit 16 Spalten und 2 Zeilen und färbt die Beleuchtung blau. Danach startet er das
EEPROM und die serielle Schnittstelle mit 9600 Baud (Bit pro Sekunde). `printLfCr()` hängt an jede Antwort
einen Zeilenumbruch. Nach dem Verbinden der Kommandos meldet der Sketch dem PC mit Kommando 0 den Start und
liest zum Schluss die gespeicherten Zeilen aus dem EEPROM.

## loop() und die Zeitsteuerung

```cpp
bool hasExpired(unsigned long &prevTime, unsigned long interval) {
  if (  millis() - prevTime > interval ) {
    prevTime = millis();
    return true;
  }
  else
    return false;
}
```

`millis()` liefert die Millisekunden seit dem Einschalten als `unsigned long`, eine ganze Zahl ohne Vorzeichen
bis gut 4 Milliarden. `hasExpired()` prüft, ob seit `prevTime` mehr als `interval` Millisekunden vergangen sind,
und merkt sich in diesem Fall die neue Zeit. Das `&` sorgt dafür, dass die Funktion die Variable des Aufrufers
ändert und keine Kopie. Weil der Code die Differenz bildet, stimmt die Rechnung auch, wenn `millis()` nach etwa
49 Tagen wieder bei 0 anfängt.

Anders als `delay()` hält diese Technik den Arduino nicht an. `loop()` läuft ständig weiter und nimmt Kommandos
an, nur `timeout()` kommt alle drei Sekunden an die Reihe.

```cpp
void loop() {
  cmdMessenger.feedinSerialData();
  if (hasExpired(previousMillis, timeoutInterval))
  {
    timeout();
  }
}
```

`feedinSerialData()` liest die angekommenen Zeichen und ruft bei einem vollständigen Kommando den Callback auf.
`timeout()` ruft `writeLCD()` auf, falls `updatelcd` gesetzt ist.

## Das LCD beschreiben

```cpp
void printLine(uint8_t row, const String &text)
{
  lcd.setCursor(0, row);
  lcd.print(text);
  for (int i = text.length(); i < 16; i++) {
    lcd.print(' ');
  }
}
```

`printLine()` setzt den Cursor an den Anfang der Zeile `row` und schreibt den Text. `uint8_t` ist eine Zahl von
0 bis 255. Die `for`-Schleife zählt von der Textlänge bis 15 hoch und schreibt jedes Mal ein Leerzeichen. So
verschwinden Reste eines vorherigen, längeren Textes. `const String &text` übergibt den Text, ohne ihn zu
kopieren, und verbietet der Funktion, ihn zu ändern.

`writeLCD()` gibt beide Zeilen aus `record` aus, stellt die Beleuchtung auf Grau und setzt `updatelcd` zurück
auf `false`.

## Zeilen im RAM lesen und setzen

`readstrings()` (Kommando 2) färbt das LCD blau, liest Zeilennummer und Länge und sucht mit `switch` den
passenden Text heraus.

```cpp
switch (line) {
  case 1:
    returnString = record[recordnumber].one;
    break;
  case 2:
    returnString = record[recordnumber].two;
    break;
}
```

`switch` springt zu dem `case`, dessen Wert zu `line` passt. `break` beendet den Block. Passt kein `case`,
passiert nichts. Den Text gibt die Funktion seriell aus, als Antwort schickt sie Kommando 6 mit der
Zeilennummer. Die Länge liest sie zwar, wertet sie aber nicht aus.

`writestrings()` (Kommando 3) färbt das LCD rot und liest den Text:

```cpp
char charBuf[blocksize + 1];
memset(charBuf, 0, sizeof(charBuf));
cmdMessenger.copyStringArg(charBuf, constrain(charnumber, 0, blocksize) + 1);
```

`charBuf` ist ein Array aus 21 Zeichen. In C endet jede Zeichenkette mit dem Zeichen `'\0'`, dafür ist der
21. Platz da. `memset()` füllt das ganze Array mit Nullen. `constrain(wert, min, max)` begrenzt die gewünschte
Länge auf 0 bis 20. `copyStringArg()` kopiert höchstens so viele Zeichen des Textes und hängt das
Abschlusszeichen an, deshalb das `+ 1`. Eine negative oder sehr große Länge kann so keinen Speicher außerhalb
des Arrays überschreiben.

Danach legt die Funktion den Text per `switch` in `record` ab, antwortet mit Kommando 6 und setzt
`updatelcd`. Beim nächsten `timeout()` erscheint der Text auf dem LCD.

## Zeilen im EEPROM

```cpp
int romAddress(int line)
{
  return (line - 1) * (blocksize + 1) + eepromoffset;
}
```

`romAddress()` rechnet die Speicherstelle einer Zeile aus. Zeile 1 beginnt bei 61, Zeile 2 bei
61 + 21 = 82. `return` gibt das Ergebnis an den Aufrufer zurück.

```cpp
bool validLine(int line)
{
  if (line == 1 || line == 2) return true;
  cmdMessenger.sendCmd(kError, "Line must be 1 or 2");
  return false;
}
```

`validLine()` lässt nur die Zeilen 1 und 2 durch. `||` bedeutet „oder“. Bei jeder anderen Zahl antwortet sie
mit Kommando 1 und liefert `false`. Ohne diese Prüfung würde eine falsche Zeilennummer eine Adresse außerhalb
der beiden Textbereiche ergeben.

`initfromrom()` liest beim Start mit `ee.readBlock()` je 20 Bytes ab beiden Adressen, hängt `'\0'` an und legt
die Texte in `record` ab.

`readroms()` (Kommando 4) färbt das LCD grün, liest die Zeile aus dem EEPROM und gibt sie seriell aus.
`writeroms()` (Kommando 5) färbt das LCD rot, liest den Text wie `writestrings()` und legt ihn in `record` ab.
Danach schreibt sie ihn ins EEPROM:

```cpp
ee.writeBlock(romAddress(line), (uint8_t *) charBuf, blocksize);
```

Der Sketch schreibt immer alle 20 Bytes, bei kürzeren Texten also mit Nullen dahinter. Das `memset()` von
vorher sorgt dafür. `(uint8_t *)` ist eine Typumwandlung, weil die Bibliothek Bytes erwartet und keine Zeichen.

Die Farbe nach Kommando 2 oder 4 bleibt stehen, bis ein Schreibkommando das LCD wieder grau werden lässt.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| Variable, Konstante | benannter Speicherplatz, bei `const` unveränderlich |
| `int`, `uint8_t` | ganze Zahl mit Vorzeichen, ganze Zahl von 0 bis 255 |
| `unsigned long` | ganze Zahl ohne Vorzeichen, Typ von `millis()` |
| `bool` | Wahrheitswert, `true` oder `false` |
| Array | Reihe gleichartiger Werte unter einem Namen |
| `struct` | eigener Datentyp aus mehreren Variablen |
| `switch` | wählt je nach Wert einen von mehreren Codeblöcken |
| I2C | Bus mit zwei Leitungen, Bauteile werden über ihre Adresse angesprochen |
| EEPROM | Speicher, der seinen Inhalt ohne Strom behält |
| RAM | Arbeitsspeicher, verliert seinen Inhalt beim Ausschalten |
| CmdMessenger | Bibliothek für Kommandos der Form `nummer,arg1,arg2;` |
| Callback | Funktion, die eine Bibliothek bei einem Ereignis aufruft |
| `millis()` | Millisekunden seit dem Einschalten |
