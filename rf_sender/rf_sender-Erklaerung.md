# rf_sender: So funktioniert der Code

Der Sketch nimmt Texte vom PC über die serielle Schnittstelle entgegen und sendet sie über ein
433-MHz-Funkmodul. Bedienung und Verkabelung beschreibt [rf_sender.md](rf_sender.md), das Gegenstück ist
[rf_receiver](../rf_receiver/rf_receiver-Erklaerung.md).

## Überblick

Jeder Arduino-Sketch hat zwei Pflichtfunktionen. `setup()` läuft einmal nach dem Einschalten, `loop()` danach
immer wieder. Hier richtet `setup()` die serielle Schnittstelle, das Kommandoprotokoll und den Funksender ein.
`loop()` reicht eingehende Zeichen vom PC an die Bibliothek CmdMessenger weiter. Sobald ein vollständiges
Kommando angekommen ist, ruft CmdMessenger die passende Funktion auf, hier `writestrings()`, und diese sendet
den Text per Funk. Außerdem prüft `loop()`, ob fünf Sekunden vergangen sind, und ruft dann `timeout()` auf.

## Bibliotheken

```cpp
#include <VirtualWire.h>

#include <CmdMessenger.h>
CmdMessenger cmdMessenger = CmdMessenger(Serial);
```

`#include` bindet eine Bibliothek ein, also fertigen Code für eine bestimmte Aufgabe.

VirtualWire überträgt Daten über einfache 433-MHz-Module. Diese Module kennen nur „Signal an“ und „Signal
aus“. VirtualWire baut daraus Nachrichten mit Prüfsumme, damit der Empfänger gestörte Nachrichten erkennt.

CmdMessenger ist ein serielles Kommandoprotokoll. Der PC schickt Textzeilen wie `2,5,Hello 433Mhz;`. Die erste
Zahl ist die Nummer des Kommandos, danach folgen durch Komma getrennt die Argumente, ein Semikolon beendet das
Kommando. CmdMessenger zerlegt die Zeile und ruft die Funktion auf, die für diese Nummer hinterlegt ist. Die
Zeile `CmdMessenger cmdMessenger = CmdMessenger(Serial);` legt ein Objekt `cmdMessenger` an, das über die
serielle Schnittstelle `Serial` arbeitet. Ein Objekt bündelt Daten und Funktionen, die der Sketch dann mit
`cmdMessenger.funktion()` aufruft.

## Kommandonummern

```cpp
enum
{
  kAcknowledge,
  kError,
  writestring,
  result
};
```

`enum` vergibt Namen für fortlaufende ganze Zahlen, beginnend bei 0. `kAcknowledge` ist 0, `kError` ist 1,
`writestring` ist 2 und `result` ist 3. So steht im Code ein lesbarer Name statt einer nackten Zahl. Der PC
schickt Kommando 2 zum Senden, der Arduino antwortet mit 0 (Bestätigung), 1 (Fehler) oder 3 (Ergebnis).

## Kommandos verbinden

```cpp
void attachCommandCallbacks()
{
  cmdMessenger.attach(OnUnknownCommand);
  cmdMessenger.attach(writestring, writestrings);
}
```

Eine Funktion ist ein benannter Codeblock, den der Sketch über ihren Namen aufruft. `void` bedeutet, dass sie
keinen Wert zurückgibt. `attach()` hinterlegt bei CmdMessenger, welche Funktion zu welchem Kommando gehört.
Solche Funktionen heißen Callbacks, weil die Bibliothek sie später „zurückruft“. Ohne Nummer gilt die Funktion
für alle unbekannten Kommandos. `OnUnknownCommand()` gibt dann `unknown` aus und antwortet mit dem Kommando
`kError`.

Die Funktion `OnArduinoReady()` steht im Code, wird aber nirgends aufgerufen.

## Zeitsteuerung mit millis()

```cpp
long timeoutInterval = 5000;
unsigned long previousMillis = 0;

bool hasExpired(unsigned long &prevTime, unsigned long interval) {
  if (  millis() - prevTime > interval ) {
    prevTime = millis();
    return true;
  }
  else
    return false;
}
```

`millis()` liefert die Millisekunden seit dem Einschalten. Der Wert ist vom Typ `unsigned long`, einer ganzen
Zahl ohne Vorzeichen von 0 bis gut 4 Milliarden. Nach etwa 49 Tagen läuft er über und beginnt wieder bei 0.

`hasExpired()` prüft, ob seit `prevTime` mehr als `interval` Millisekunden vergangen sind. Wenn ja, merkt sie
sich die aktuelle Zeit und liefert `true` (wahr), sonst `false` (falsch). `bool` ist der Datentyp für genau
diese zwei Werte. Das `&` vor `prevTime` sorgt dafür, dass die Funktion die Variable des Aufrufers ändert und
nicht nur eine Kopie. Weil der Code die Differenz `millis() - prevTime` bildet, rechnet er auch über den
Überlauf hinweg richtig.

Diese Technik ersetzt `delay()`. `delay(5000)` würde den Arduino fünf Sekunden lang anhalten, und in dieser
Zeit kämen keine Kommandos an. Mit `millis()` läuft `loop()` ungebremst weiter und schaut nur nach, ob es Zeit
für die nächste Aktion ist.

## setup()

```cpp
Serial.begin(9600);
delay(50);
cmdMessenger.printLfCr();
attachCommandCallbacks();
cmdMessenger.sendCmd(kAcknowledge, "Arduino has started!");

vw_set_tx_pin(RF_TX_PIN);
vw_setup(2000);
```

`Serial.begin(9600)` startet die serielle Schnittstelle mit 9600 Bit pro Sekunde (Baud). `printLfCr()` lässt
CmdMessenger nach jeder Antwort einen Zeilenumbruch schicken, damit die Antworten im seriellen Monitor
untereinander stehen. Danach verbindet der Sketch die Kommandos und meldet dem PC mit Kommando 0, dass er
bereit ist.

`RF_TX_PIN` ist eine Variable mit dem Wert 2, dem Pin für den Dateneingang des Senders. `vw_setup(2000)` stellt
die Funkgeschwindigkeit auf 2000 Bit pro Sekunde. Der Empfänger muss dieselbe Geschwindigkeit verwenden.

## loop() und timeout()

```cpp
void loop() {
  cmdMessenger.feedinSerialData();
  if (hasExpired(previousMillis, timeoutInterval))
  {
    timeout();
  }
}
```

`feedinSerialData()` liest alle Zeichen, die vom PC angekommen sind. Ist damit ein Kommando vollständig, ruft
CmdMessenger sofort den passenden Callback auf. Alle fünf Sekunden folgt `timeout()`. Der Inhalt dieser
Funktion ist auskommentiert. Zeilen mit `//` am Anfang ignoriert der Compiler, sie sind nur Kommentare. Die
auskommentierten Zeilen würden „Hello World“ senden.

## writestrings()

```cpp
int charnumber = cmdMessenger.readInt16Arg();
charnumber = constrain(charnumber, 1, VW_MAX_PAYLOAD);
char charBuf[charnumber + 1];
cmdMessenger.copyStringArg(charBuf, sizeof(charBuf));
```

Die Funktion läuft beim Kommando `2,<länge>,<text>;`. `readInt16Arg()` liest das erste Argument als ganze
Zahl. Das ist die Höchstzahl der Zeichen, die gesendet werden sollen.

`constrain(wert, min, max)` begrenzt einen Wert auf einen Bereich. Hier muss die Länge mindestens 1 sein und
höchstens `VW_MAX_PAYLOAD`, das ist die größte Nachricht, die VirtualWire übertragen kann (77 Bytes). Ohne
diese Grenze könnte eine negative oder riesige Zahl den Speicher des Arduino durcheinanderbringen.

`char charBuf[charnumber + 1];` legt ein Array aus Zeichen an. Ein Array ist eine Reihe gleichartiger
Speicherplätze unter einem Namen. Ein Platz mehr als nötig bleibt für das Zeichen `'\0'`, mit dem in C jede
Zeichenkette endet. `copyStringArg()` kopiert das zweite Argument, den Text, in dieses Array.
`sizeof(charBuf)` ist die Größe des Arrays in Bytes. Ist der Text länger, schneidet die Funktion ihn ab und
setzt das Abschlusszeichen trotzdem.

```cpp
vw_send((uint8_t *)charBuf, strlen(charBuf));
delay(400);

cmdMessenger.sendCmdStart(result);
cmdMessenger.sendCmdEnd();
```

Vorher gibt der Sketch den Text zur Kontrolle seriell aus. `vw_send()` übergibt die Zeichen an VirtualWire,
`strlen()` zählt die Zeichen bis zum Abschlusszeichen. Das `'\0'` selbst geht also nicht mit, der Empfänger
hängt es wieder an. `(uint8_t *)` ist eine Typumwandlung, weil `vw_send()` Bytes erwartet und keine Zeichen.

VirtualWire sendet im Hintergrund. Das `delay(400)` gibt der Übertragung Zeit, bevor das nächste Kommando
kommen kann. Zum Schluss antwortet der Sketch dem PC mit Kommando 3 ohne Argumente.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| Variable | benannter Speicherplatz für einen Wert |
| `int`, `long` | ganze Zahlen mit Vorzeichen, `long` hat einen größeren Bereich |
| `unsigned long` | ganze Zahl ohne Vorzeichen, Typ von `millis()` |
| `bool` | Wahrheitswert, `true` oder `false` |
| Array | Reihe gleichartiger Werte unter einem Namen |
| Funktion | benannter Codeblock, `void` heißt ohne Rückgabewert |
| Callback | Funktion, die eine Bibliothek bei einem Ereignis aufruft |
| `enum` | Namen für fortlaufende Zahlen |
| CmdMessenger | Bibliothek für Kommandos der Form `nummer,arg1,arg2;` über die serielle Schnittstelle |
| `millis()` | Millisekunden seit dem Einschalten, Grundlage für Zeitsteuerung ohne `delay()` |
| Baud | Übertragungsgeschwindigkeit in Bit pro Sekunde |
