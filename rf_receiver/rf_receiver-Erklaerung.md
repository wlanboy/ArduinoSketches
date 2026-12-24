# rf_receiver: So funktioniert der Code

Der Sketch empfängt Textnachrichten über ein 433-MHz-Funkmodul und schreibt sie auf ein LCD mit 20 Zeichen
und 4 Zeilen. Bedienung und Verkabelung beschreibt [rf_receiver.md](rf_receiver.md).

## Überblick

Jeder Arduino-Sketch hat zwei Pflichtfunktionen. `setup()` läuft einmal nach dem Einschalten, `loop()` läuft
danach immer wieder, solange der Arduino Strom hat. In diesem Sketch richtet `setup()` die serielle
Schnittstelle, das LCD und den Funkempfänger ein. `loop()` fragt bei jedem Durchlauf nach, ob eine Nachricht
angekommen ist. Wenn ja, gibt die Funktion `writeLCD()` sie auf dem LCD und seriell aus.

## Bibliotheken und Einstellungen

```cpp
#include <string.h>
#include <VirtualWire.h>
int RF_RX_PIN = 2;

#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(0x27, 20, 4);
```

`#include` bindet eine Bibliothek ein. Eine Bibliothek ist fertiger Code, den andere geschrieben haben, damit
nicht jeder Sketch die Ansteuerung eines Bauteils neu erfinden muss.

- `VirtualWire.h` überträgt Daten über einfache 433-MHz-Funkmodule. Diese Module kennen nur „Signal an“ und
  „Signal aus“. VirtualWire macht daraus Nachrichten mit Prüfsumme, sodass gestörte Nachrichten erkannt und
  verworfen werden.
- `LiquidCrystal_I2C.h` steuert ein LCD über einen I2C-Adapter. I2C ist ein Bus mit zwei Leitungen (SDA für
  die Daten, SCL für den Takt), an dem mehrere Bauteile hängen können. Jedes Bauteil hat eine eigene Adresse,
  das LCD hier `0x27`. Das `0x` zeigt an, dass die Zahl hexadezimal geschrieben ist.
- `string.h` enthält Funktionen für Zeichenketten aus der Programmiersprache C. Der Sketch braucht sie
  eigentlich nicht, die Zeile schadet aber nicht.

`int RF_RX_PIN = 2;` legt eine Variable an. Eine Variable ist ein benannter Speicherplatz für einen Wert. `int`
ist der Datentyp und sagt, dass dort eine ganze Zahl liegt (auf dem Uno von −32768 bis 32767). Der Wert 2 ist
der Pin, an dem der Datenausgang des Empfängers hängt.

`LiquidCrystal_I2C lcd(0x27, 20, 4);` legt ein Objekt `lcd` an. Ein Objekt bündelt Daten und Funktionen für
ein Bauteil. Über `lcd.print()` oder `lcd.setCursor()` spricht der Sketch später das Display an. Die drei Werte
in Klammern sind Adresse, Spalten und Zeilen.

## setup()

```cpp
Serial.begin(9600);

lcd.init();
lcd.backlight();
lcd.clear();

vw_set_rx_pin(RF_RX_PIN);
vw_setup(2000);
vw_rx_start();
```

`Serial.begin(9600)` startet die serielle Schnittstelle über das USB-Kabel mit 9600 Baud, also 9600 Bit pro
Sekunde. Der serielle Monitor der Arduino IDE muss auf dieselbe Geschwindigkeit eingestellt sein.

Danach startet der Sketch das LCD, schaltet die Hintergrundbeleuchtung ein und löscht die Anzeige.

Die drei `vw_`-Funktionen gehören zu VirtualWire. Sie legen den Empfangspin fest, stellen die Geschwindigkeit
auf 2000 Bit pro Sekunde und schalten den Empfänger ein. Sender und Empfänger müssen dieselbe Geschwindigkeit
verwenden, der Sketch [rf_sender](../rf_sender/rf_sender.md) nutzt ebenfalls 2000. Ab hier lauscht VirtualWire
im Hintergrund auf dem Pin und sammelt eingehende Nachrichten, auch während `loop()` anderen Code ausführt.

## loop()

```cpp
uint8_t buf[VW_MAX_MESSAGE_LEN + 1];
uint8_t buflen = VW_MAX_MESSAGE_LEN;
if (vw_get_message(buf, &buflen))
{
  buf[buflen] = '\0';
  String str = (char*)buf;
  writeLCD(str);
}
```

`uint8_t` ist ein Datentyp für eine Zahl von 0 bis 255, also genau ein Byte. `buf` ist ein Array, eine Reihe
gleichartiger Speicherplätze unter einem Namen. Die eckigen Klammern geben die Anzahl an. `VW_MAX_MESSAGE_LEN`
ist eine Konstante aus VirtualWire für die größte mögliche Nachricht. Das Array bekommt einen Platz mehr, damit
am Ende noch ein Abschlusszeichen passt.

`vw_get_message()` schaut nach, ob eine vollständige Nachricht mit gültiger Prüfsumme da ist. Die Funktion
wartet nicht. Ist nichts angekommen, liefert sie `false` und `loop()` beginnt sofort von vorn. Ist eine
Nachricht da, kopiert sie die Bytes nach `buf`, schreibt die Länge in `buflen` und liefert `true`. Das `&` vor
`buflen` übergibt die Adresse der Variablen, damit die Funktion den Wert darin ändern kann.

Eine Zeichenkette in C endet mit dem Zeichen `'\0'` (ein Byte mit dem Wert 0). Der Sender schickt dieses
Zeichen nicht mit, deshalb hängt der Empfänger es selbst an. Danach wandelt der Sketch das Byte-Array in ein
`String`-Objekt um. `(char*)` ist eine Typumwandlung und sagt dem Compiler, dass er die Bytes als Zeichen
behandeln soll.

## writeLCD()

```cpp
int line = 0;
const int LCD_COLS = 20;
```

Diese beiden Variablen stehen außerhalb jeder Funktion. Solche globalen Variablen behalten ihren Wert zwischen
zwei Aufrufen. `line` merkt sich so, in welche Zeile die nächste Nachricht kommt. `const` macht aus
`LCD_COLS` eine Konstante, deren Wert sich nicht mehr ändern lässt.

```cpp
lcd.setCursor(0, line);
for (int i = 0; i < LCD_COLS; i++) {
  lcd.print(' ');
}
lcd.setCursor(0, line);
lcd.print(message.substring(0, LCD_COLS));
```

`setCursor(spalte, zeile)` setzt die Schreibposition, gezählt wird ab 0. Die `for`-Schleife wiederholt ihren
Inhalt 20-mal: `i` startet bei 0, wird nach jedem Durchlauf um 1 erhöht (`i++`), und die Schleife läuft,
solange `i < 20` gilt. Sie schreibt also 20 Leerzeichen und löscht damit die Zeile. Ohne diesen Schritt bliebe
nach einer kurzen Nachricht das Ende der vorherigen, längeren Nachricht stehen.

Danach springt der Cursor zurück an den Zeilenanfang. `substring(0, LCD_COLS)` schneidet die Nachricht nach
20 Zeichen ab. Ein längerer Text würde sonst in einer anderen Zeile des Displays weiterlaufen.

```cpp
line++;
if (line > 3) {
  line = 0;
}
Serial.println(message);
```

`line++` erhöht die Zeilennummer um 1. Nach Zeile 3, der vierten und letzten Zeile, beginnt der Sketch wieder
bei 0. Zum Schluss gibt er die vollständige Nachricht seriell aus, `println` hängt einen Zeilenumbruch an.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| Variable | benannter Speicherplatz für einen Wert |
| Datentyp | legt fest, welche Werte eine Variable aufnehmen kann, z. B. `int` oder `uint8_t` |
| `const` | Variable, deren Wert sich nach dem Anlegen nicht mehr ändert |
| Array | Reihe gleichartiger Werte unter einem Namen, Zugriff über die Nummer in `[ ]` |
| Bibliothek | fertiger Code für ein Bauteil oder eine Aufgabe, eingebunden mit `#include` |
| Objekt | bündelt Daten und Funktionen, z. B. `lcd` mit `lcd.print()` |
| I2C | Bus mit zwei Leitungen, an dem Bauteile über ihre Adresse angesprochen werden |
| Baud | Übertragungsgeschwindigkeit in Bit pro Sekunde |
| Prüfsumme | aus den Daten berechneter Wert, mit dem der Empfänger Übertragungsfehler erkennt |
| `'\0'` | Abschlusszeichen am Ende einer C-Zeichenkette |
