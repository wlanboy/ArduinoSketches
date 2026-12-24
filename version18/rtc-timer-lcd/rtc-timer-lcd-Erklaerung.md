# rtc-timer-lcd: So funktioniert der Code

Der Sketch ist eine Uhr. Er liest jede Sekunde die Zeit aus einer Echtzeituhr (RTC) und zeigt sie auf einem
4-stelligen 7-Segment-Display und einem RGB-LCD. Bedienung und Verkabelung beschreibt
[rtc-timer-lcd.md](rtc-timer-lcd.md).

## Überblick

Jeder Arduino-Sketch hat zwei Pflichtfunktionen. `setup()` läuft einmal nach dem Einschalten oder einem Reset.
`loop()` läuft danach immer wieder. Eine Funktion ist ein benannter Block aus Anweisungen, den andere Stellen
im Programm mit seinem Namen aufrufen.

Den Sekundentakt liefert ein Timer-Interrupt. Ein Timer ist ein Zähler im Mikrocontroller, der unabhängig vom
Programm läuft. Ist eine eingestellte Zeit abgelaufen, unterbricht er das Programm kurz und ruft eine
festgelegte Funktion auf, die Interrupt-Routine. Danach läuft das Programm dort weiter, wo es unterbrochen
wurde.

Der Ablauf sieht so aus:

1. `setup()` richtet Display, Timer, RTC und LCD ein.
2. Jede Sekunde ruft der Timer `TimingISR()` auf. Diese Funktion setzt nur das Signal `Update` auf `ON`.
3. `loop()` prüft dieses Signal immer wieder. Steht es auf `ON`, ruft `loop()` die Funktion `TimeUpdate()`
   auf. Sie liest die RTC, schreibt die Zeit auf das 7-Segment-Display und setzt `Update` zurück.
4. Hat sich die Minute geändert, schreibt `TimeUpdate()` zusätzlich Datum und Uhrzeit auf das LCD.

## Bibliotheken und Einstellungen

```cpp
#define ON 1
#define OFF 0
#include <TimerOne.h>
#include <Wire.h>
#include "TM1637.h"
#include "DS1307.h"
#include "rgb_lcd.h"
```

`#define` gibt einem festen Wert einen Namen. Vor dem Übersetzen ersetzt der Compiler jedes `ON` durch `1` und
jedes `OFF` durch `0`. Der Code liest sich dadurch leichter.

`#include` bindet eine Bibliothek ein. Eine Bibliothek ist fertiger Code für eine bestimmte Aufgabe. Hier sind
es fünf:

| Bibliothek | Aufgabe |
|---|---|
| `TimerOne.h` | Timer 1 des Mikrocontrollers für den Sekundentakt |
| `Wire.h` | I2C-Bus, über den RTC und LCD angeschlossen sind |
| `TM1637.h` | 4-stelliges 7-Segment-Display |
| `DS1307.h` | RTC vom Typ DS1307 |
| `rgb_lcd.h` | Grove-LCD mit farbiger Hintergrundbeleuchtung |

I2C ist eine Verbindung über zwei Leitungen (SDA für Daten, SCL für den Takt). Mehrere Bausteine hängen
parallel daran und unterscheiden sich über ihre Adresse.

```cpp
#define CLK 2
#define DIO 3
TM1637 tm1637(CLK, DIO);
DS1307 clock;
rgb_lcd lcd;
```

`CLK` und `DIO` sind die Pins des 7-Segment-Displays. Die drei folgenden Zeilen legen Objekte an. Ein Objekt
fasst die Daten und Funktionen für ein Gerät zusammen. Über `tm1637`, `clock` und `lcd` spricht der Sketch die
drei Geräte an, zum Beispiel mit `lcd.print(...)`.

```cpp
const int colorR = 0;
const int colorG = 0;
const int colorB = 255;
```

Diese drei Werte legen die Farbe der LCD-Beleuchtung fest, jeweils von 0 bis 255 für Rot, Grün und Blau. Mit
0, 0, 255 leuchtet das LCD blau. `const` heißt, dass sich der Wert im Programm nicht ändert. `int` ist eine
ganze Zahl, auf dem Arduino Uno von -32768 bis 32767.

## Globale Variablen

Eine Variable ist ein benannter Speicherplatz für einen Wert. Steht sie außerhalb jeder Funktion, ist sie
global. Alle Funktionen können sie lesen und ändern, und sie behält ihren Wert zwischen den Aufrufen.

```cpp
int8_t TimeDisp[] = {0x00, 0x00, 0x00, 0x00};
unsigned char ClockPoint = 1;
volatile unsigned char Update = OFF;
```

`TimeDisp` ist ein Array mit vier Einträgen. Ein Array ist eine Reihe von Werten gleichen Typs, auf die man
über ihre Position zugreift, beginnend bei 0. Jeder Eintrag ist eine Ziffer des 7-Segment-Displays. `int8_t`
ist eine ganze Zahl mit 8 Bit und Vorzeichen (-128 bis 127).

`unsigned char` ist eine ganze Zahl von 0 bis 255. `ClockPoint` merkt sich, ob der Doppelpunkt gerade an oder
aus ist.

`Update` ist das Signal zwischen Interrupt-Routine und `loop()`. Das Wort `volatile` sagt dem Compiler, dass
sich der Wert jederzeit von außen ändern kann, hier durch den Interrupt. Ohne `volatile` dürfte der Compiler
den Wert einmal lesen und sich merken. `loop()` würde dann eine Änderung durch den Interrupt unter Umständen
nie bemerken.

Die Variablen `hour`, `minute`, `days`, `month` und `year` nehmen die Werte aus der RTC auf. `lastminutes`
merkt sich die Minute, die zuletzt auf dem LCD stand. Ihr Startwert 100 kommt als Minute nie vor. Deshalb
schreibt der Sketch beim ersten Durchlauf auf jeden Fall auf das LCD. `second` und `halfsecond` legt der
Sketch an, benutzt sie aber nicht.

```cpp
bool settime = false;
bool serialdebug = false;
```

`bool` ist ein Wahrheitswert, also `true` (wahr) oder `false` (falsch). Beide Schalter stellt man vor dem
Hochladen im Code ein. `settime` stellt beim Start die RTC, `serialdebug` schaltet zusätzliche Ausgaben auf
der seriellen Schnittstelle ein.

## setup()

```cpp
Serial.begin(9600);
tm1637.set();
tm1637.init();
Timer1.initialize(1000000);
Timer1.attachInterrupt(TimingISR);
clock.begin();
```

`Serial.begin(9600)` startet die serielle Schnittstelle mit 9600 Baud. Über sie schickt der Arduino Text per
USB an den PC, der serielle Monitor der Arduino IDE zeigt ihn an.

`tm1637.set()` setzt die Standardhelligkeit, `tm1637.init()` löscht das Display.

`Timer1.initialize(1000000)` stellt Timer 1 auf eine Periode von 1.000.000 Mikrosekunden, also eine Sekunde.
`Timer1.attachInterrupt(TimingISR)` legt fest, dass der Timer nach jeder Periode die Funktion `TimingISR`
aufruft.

`clock.begin()` startet den I2C-Bus für die RTC. Steht `settime` auf `true`, trägt der Sketch danach ein festes
Datum, eine Uhrzeit und einen Wochentag ein und schreibt sie mit `clock.setTime()` in die RTC. Zum Schluss
startet er das LCD mit 16 Zeichen und 2 Zeilen und setzt die Farbe.

## loop()

```cpp
void loop() {
  if (Update == ON)
  {
    TimeUpdate();
  }
}
```

`loop()` enthält nur eine Abfrage. Sie prüft mit `if`, ob `Update` auf `ON` steht. `==` vergleicht zwei Werte.
Die eigentliche Arbeit steckt in `TimeUpdate()`.

## TimingISR()

```cpp
void TimingISR()
{
  Update = ON;
  ...
}
```

Die Interrupt-Routine setzt nur das Signal. Eine Interrupt-Routine soll kurz sein, weil sie das übrige
Programm anhält. Das Lesen der RTC über I2C dauert länger, deshalb übernimmt das `loop()`. Mit
`serialdebug = true` schreibt die Routine außerdem „Event“ auf die serielle Schnittstelle.

## TimeUpdate()

```cpp
clock.getTime();
hour = clock.hour;
minute = clock.minute;
```

`clock.getTime()` liest Datum und Uhrzeit aus der RTC. Die Bibliothek legt die Werte in Variablen des Objekts
ab, zum Beispiel `clock.hour`. Der Sketch kopiert sie in seine eigenen Variablen. Mit `serialdebug = true` gibt
er die volle Zeit vorher seriell aus.

```cpp
ClockPoint = (~ClockPoint) & 0x01;
if (ClockPoint) tm1637.point(POINT_ON);
else tm1637.point(POINT_OFF);
```

Diese Zeilen lassen den Doppelpunkt blinken. `~` dreht alle Bits einer Zahl um, aus 1 wird 254, aus 0 wird
255. `& 0x01` behält davon nur das unterste Bit. Im Ergebnis wechselt `ClockPoint` bei jedem Aufruf zwischen
0 und 1. Ist der Wert 1, schaltet der Sketch den Doppelpunkt ein, sonst aus. Weil `TimeUpdate()` einmal pro
Sekunde läuft, ist der Doppelpunkt abwechselnd eine Sekunde an und eine Sekunde aus.

```cpp
TimeDisp[0] = hour / 10;
TimeDisp[1] = hour % 10;
TimeDisp[2] = minute / 10;
TimeDisp[3] = minute % 10;
Update = OFF;
tm1637.display(TimeDisp);
```

Bei ganzen Zahlen schneidet `/` den Rest ab, `14 / 10` ergibt 1. `%` liefert den Rest, `14 % 10` ergibt 4. So
zerlegt der Sketch Stunde und Minute in vier einzelne Ziffern und schickt sie an das Display. Vorher setzt er
`Update` zurück, damit `loop()` bis zum nächsten Interrupt wartet.

```cpp
if (lastminutes != minute) {
  lcd.clear();
  lcd.setCursor(0, 0);
  char buffer[16];
  sprintf(buffer, "%d.%d.%d", days, month, year);
  Serial.println(buffer);
  lcd.print(buffer);
  ...
  lastminutes = minute;
}
```

`!=` heißt „ungleich“. Nur wenn die Minute neu ist, schreibt der Sketch auf das LCD. `lcd.clear()` löscht
zuerst den alten Inhalt. Sonst blieben Zeichen stehen, wenn der neue Text kürzer ist, etwa beim Wechsel von
`12:59` auf `13:0`. `lcd.setCursor(0, 0)` setzt die Schreibposition auf Spalte 0, Zeile 0, also oben links.

`char buffer[16]` ist ein Array für 16 Zeichen. `sprintf` baut darin einen Text nach einer Vorlage zusammen.
Jedes `%d` ersetzt es durch die nächste Zahl aus der Liste. Aus Tag 8, Monat 1 und Jahr 22 wird `8.1.22`. Die
RTC speichert nur die letzten zwei Stellen des Jahres. Den Text schickt der Sketch an die serielle
Schnittstelle und an das LCD. Auf dieselbe Weise schreibt er die Uhrzeit, etwa `7:30`, in die zweite Zeile.
Die Zahlen haben keine führende Null, aus 7:05 wird also `7:5`.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| `setup()` / `loop()` | Pflichtfunktionen jedes Sketches, einmal beim Start bzw. immer wieder |
| Variable | benannter Speicherplatz für einen Wert |
| `int`, `int8_t`, `unsigned char` | ganze Zahlen mit 16 Bit bzw. 8 Bit mit und ohne Vorzeichen |
| `bool` | Wahrheitswert, `true` oder `false` |
| `#define`, `const` | fester Wert mit Namen |
| Array | Reihe von Werten gleichen Typs, Zugriff über die Position ab 0 |
| Timer-Interrupt | Timer unterbricht das Programm in festen Abständen und ruft eine Funktion auf |
| `volatile` | Variable, die sich außerhalb des normalen Programmablaufs ändern kann |
| `/` und `%` | ganzzahlige Division und Rest der Division |
| I2C | Bus mit zwei Leitungen (SDA, SCL) für mehrere Bausteine mit eigener Adresse |
| RTC | Echtzeituhr, ein Chip mit Batterie, der die Zeit weiterzählt |
| serielle Schnittstelle | Textverbindung zwischen Arduino und PC über USB |
