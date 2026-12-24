# lcd_command: So funktioniert der Code

Der Sketch nimmt vom PC serielle Kommandos entgegen und zeigt vier Textzeilen auf einem 20x4-LCD. Bedienung,
Kommandos und Verkabelung beschreibt [lcd_command.md](lcd_command.md).

## Überblick

Jeder Arduino-Sketch hat zwei Pflichtfunktionen. `setup()` läuft einmal nach dem Einschalten, `loop()` ruft
der Arduino danach immer wieder auf. Eine Funktion ist ein benannter Block aus Befehlen, den andere Stellen im
Code über seinen Namen starten.

Hier bereitet `setup()` das LCD und das Kommandoprotokoll vor. `loop()` erledigt zwei Dinge:

1. Es reicht neu angekommene Zeichen an die Bibliothek CmdMessenger weiter. Erkennt sie ein vollständiges
   Kommando, ruft sie die passende Funktion des Sketches auf (`readstrings()` oder `writestrings()`).
2. Alle zwei Sekunden schreibt es die vier gespeicherten Zeilen auf das LCD (`writeLCD()`).

Das Schreiben eines Textes und die Anzeige sind also getrennt. Ein neuer Text steht spätestens zwei Sekunden
später auf dem LCD.

## Bibliotheken und Objekte

```cpp
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(0x27, 20, 4);

#include <CmdMessenger.h>
CmdMessenger cmdMessenger = CmdMessenger(Serial);
```

`#include` bindet eine Bibliothek ein, also fertigen Code von anderen Entwicklern.

* `Wire.h` gehört zum Arduino und spricht den I2C-Bus an. I2C ist eine Verbindung über zwei Leitungen (SDA für
  Daten, SCL für den Takt), an der mehrere Bausteine mit je eigener Adresse hängen.
* `LiquidCrystal_I2C.h` steuert ein LCD, das über einen kleinen I2C-Adapter (PCF8574) angeschlossen ist.
  `lcd(0x27, 20, 4)` legt ein Objekt für das LCD an der Adresse `0x27` mit 20 Zeichen und 4 Zeilen an. `0x27`
  ist eine Zahl im Hexadezimalsystem.
* `CmdMessenger.h` stellt ein einfaches Textprotokoll über die serielle Schnittstelle bereit. Das Objekt
  `cmdMessenger` liest dafür von `Serial`, der USB-Verbindung zum PC.

Ein Objekt bündelt Daten und Befehle, aufgerufen mit einem Punkt, zum Beispiel `lcd.clear()`.

## Die Kommandonummern

```cpp
enum
{
  kAcknowledge, // 0
  kError,       // 1
  readstring,   // 2
  writestring,  // 3
  result        // 4
};
```

Ein CmdMessenger-Kommando ist eine Zeile wie `3,1,21,Hello World;`. Die erste Zahl ist die Kommandonummer,
danach folgen durch Komma getrennte Argumente, ein `;` schließt das Kommando ab.

`enum` vergibt Namen für Zahlen. Der erste Name bekommt 0, jeder weitere eins mehr. Im Code steht so
`readstring` statt einer nackten 2. Die Kommentare mit den Zahlen stehen hier zur Erklärung, im Sketch fehlen
sie.

```cpp
void attachCommandCallbacks()
{
  cmdMessenger.attach(OnUnknownCommand);
  cmdMessenger.attach(readstring, readstrings);
  cmdMessenger.attach(writestring, writestrings);
}
```

`attach()` verbindet eine Kommandonummer mit einer Funktion des Sketches. Solche Funktionen heißen Callback,
weil die Bibliothek sie später „zurückruft“. Kommt Kommando 2, ruft CmdMessenger `readstrings()` auf, bei 3
`writestrings()`. Für jede andere Nummer läuft `OnUnknownCommand()`, die `unknown` ausgibt und mit Kommando 1
(`kError`) antwortet.

## Der Speicher für die Zeilen

```cpp
typedef struct
{
  String one;
  String two;
  String three;
  String four;
}  server_type;

const int recordlen = 1;
server_type record[recordlen + 1];
int recordnumber = 0;
```

`struct` fasst mehrere Variablen zu einem neuen Datentyp zusammen. `typedef` gibt ihm den Namen
`server_type`. Jeder `server_type` enthält vier Felder vom Typ `String`, einer Zeichenkette, die ihre Länge
selbst verwaltet. Ein Feld spricht der Code mit Punkt an, zum Beispiel `record[0].two`.

`record` ist ein Array, eine Reihe von Werten gleichen Typs unter einem Namen. Es hat `recordlen + 1`, also zwei
Plätze. Der Sketch benutzt nur `record[0]`, weil `recordnumber` immer 0 bleibt.

`line` und `charnumber` sind globale Variablen vom Typ `int` (ganze Zahl mit Vorzeichen). Sie nehmen die ersten
beiden Argumente eines Kommandos auf. Global heißt, dass sie außerhalb jeder Funktion stehen und überall im
Sketch sichtbar sind.

## setup()

```cpp
Serial.begin(9600);
lcd.init();
lcd.backlight();
lcd.clear();
cmdMessenger.printLfCr();
attachCommandCallbacks();
cmdMessenger.sendCmd(kAcknowledge, "Arduino has started!");
```

`Serial.begin(9600)` startet die serielle Schnittstelle mit 9600 Baud (Bit pro Sekunde). Der serielle Monitor
der Arduino IDE muss denselben Wert benutzen. Danach schaltet der Sketch das LCD ein, macht die Beleuchtung an
und löscht die Anzeige.

`printLfCr()` sorgt dafür, dass jede Antwort mit einem Zeilenumbruch endet. Das macht die Ausgabe im seriellen
Monitor lesbar. Zum Schluss meldet der Sketch mit Kommando 0 `Arduino has started!` an den PC.

## loop() und hasExpired()

```cpp
void loop() {
  cmdMessenger.feedinSerialData();
  if (hasExpired(previousMillis, timeoutInterval))
  {
    timeout();
  }
}
```

`feedinSerialData()` liest alle Zeichen, die seit dem letzten Durchlauf angekommen sind. Ist ein Kommando
komplett, ruft die Bibliothek gleich den passenden Callback auf.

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

`millis()` liefert die Millisekunden seit dem Start. `hasExpired()` prüft, ob seit `prevTime` mehr als
`interval` Millisekunden vergangen sind, und gibt dann `true` zurück. Das ist die übliche Art, etwas
regelmäßig zu tun, ohne das Programm mit `delay()` anzuhalten. Während eines `delay()` würde der Arduino keine
Kommandos lesen.

`unsigned long` ist eine ganze Zahl ohne Vorzeichen bis etwa 4,29 Milliarden, `bool` kennt nur `true` und
`false`. Das `&` vor `prevTime` bedeutet, dass die Funktion die übergebene Variable selbst ändert, hier
`previousMillis`. Ohne `&` bekäme sie nur eine Kopie. Weil der Code die Differenz `millis() - prevTime`
bildet, rechnet er auch richtig, wenn `millis()` nach etwa 49,7 Tagen wieder bei 0 anfängt.

`timeoutInterval` ist 2000, alle zwei Sekunden ruft `loop()` also `timeout()` auf, und das ruft `writeLCD()`.

## writeLCD() und printLine()

```cpp
void printLine(uint8_t row, const String &text)
{
  lcd.setCursor(0, row);
  lcd.print(text);
  for (int i = text.length(); i < 20; i++) {
    lcd.print(' ');
  }
}
```

`writeLCD()` ruft `printLine()` viermal auf, einmal pro Zeile. `printLine()` setzt den Cursor an den Anfang der
Zeile `row` (gezählt ab 0) und schreibt den Text. `uint8_t` ist eine ganze Zahl von 0 bis 255.

Die `for`-Schleife füllt den Rest der Zeile mit Leerzeichen auf. Sie beginnt beim Zähler `i` gleich der
Textlänge und erhöht ihn nach jedem Durchlauf um 1 (`i++`), bis 20 erreicht ist. Ohne diese Leerzeichen blieben
Reste eines früheren, längeren Textes stehen, denn das LCD löscht beim Schreiben nur die Stellen, die es neu
beschreibt.

`const String &text` übergibt den Text, ohne ihn zu kopieren, und `const` verhindert, dass die Funktion ihn
ändert.

## writestrings()

```cpp
line = cmdMessenger.readInt16Arg();
charnumber = cmdMessenger.readInt16Arg();
charnumber = constrain(charnumber, 1, 21);
char charBuf[charnumber + 1];
cmdMessenger.copyStringArg(charBuf, charnumber);
```

Der Callback für Kommando 3 liest die Argumente der Reihe nach. `readInt16Arg()` holt das nächste Argument als
ganze Zahl, zuerst die Zeilennummer, dann die Puffergröße.

Die Puffergröße kommt vom PC. `constrain()` hält sie zwischen 1 und 21, denn eine LCD-Zeile hat 20 Zeichen, und
in C endet jeder Text mit einem unsichtbaren Endezeichen `'\0'`. Ohne diese Grenze könnte eine zu große oder
negative Zahl den Arbeitsspeicher des Arduino überlaufen lassen.

`char charBuf[charnumber + 1]` legt ein Array aus Zeichen an, einen Puffer für den Text. `copyStringArg()`
kopiert das nächste Argument hinein, höchstens `charnumber - 1` Zeichen plus Endezeichen. Längerer Text wird
abgeschnitten.

```cpp
switch (line) {
  case 1:
    record[recordnumber].one = charBuf;
    break;
  case 2:
    ...
}
```

`switch` wählt anhand von `line` einen von mehreren Fällen. Bei `line` gleich 1 landet der Text im Feld `one`,
bei 2 in `two` und so weiter. `break` beendet den Fall. Für andere Zeilennummern gibt es keinen Fall, der Text
geht dann verloren.

Vorher gibt der Sketch `write`, die Zeilennummer und den Text als Klartext aus. Zum Schluss antwortet er mit
Kommando 4 (`result`) und der Zeilennummer:

```cpp
cmdMessenger.sendCmdStart(result);
cmdMessenger.sendCmdArg(line);
cmdMessenger.sendCmdEnd();
```

## readstrings()

Der Callback für Kommando 2 liest ebenfalls Zeilennummer und Länge. Die Länge benutzt er nicht weiter. Per
`switch` holt er den Text der gewünschten Zeile. Der Fall `default` greift bei jeder anderen Zahl, etwa bei der
0 aus dem Beispiel `2,0,20;`, und liefert Zeile 1.

Den Text gibt der Sketch nur als Klartext aus (`read`, Nummer, Tabulator, Text). Die CmdMessenger-Antwort mit
Kommando 4 enthält nur die Zeilennummer.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| Array | mehrere Werte gleichen Typs unter einem Namen, angesprochen über eine Nummer ab 0 |
| Callback | Funktion, die eine Bibliothek aufruft, wenn ein bestimmtes Ereignis eintritt |
| CmdMessenger | Bibliothek für Kommandos der Form `Nummer,Argument,...;` über die serielle Schnittstelle |
| `constrain()` | begrenzt einen Wert auf einen Bereich |
| `enum` | vergibt Namen für fortlaufende Zahlen ab 0 |
| Funktion | benannter Block aus Befehlen, der über seinen Namen aufgerufen wird |
| I2C | Bus mit zwei Leitungen (SDA, SCL) für mehrere Bausteine mit eigener Adresse |
| `millis()` | Millisekunden seit dem Start, Grundlage für Zeitsteuerung ohne `delay()` |
| Objekt | bündelt Daten und Befehle für einen Baustein, Aufruf mit Punkt |
| serielle Schnittstelle | Textverbindung zwischen Arduino und PC über USB |
| `String` | Zeichenkette, die ihre Länge selbst verwaltet |
| `struct` | fasst mehrere Variablen zu einem eigenen Datentyp zusammen |
| `switch` | wählt anhand eines Werts einen von mehreren Fällen aus |
