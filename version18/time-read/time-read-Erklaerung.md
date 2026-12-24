# time-read: So funktioniert der Code

Der Sketch liest jede Sekunde Datum und Uhrzeit aus einer Echtzeituhr (RTC) und schreibt sie bei jedem
Minutenwechsel auf ein LCD mit 20 Zeichen und 4 Zeilen. Bedienung und Verkabelung beschreibt
[time-read.md](time-read.md).

## Überblick

Jeder Arduino-Sketch hat zwei Pflichtfunktionen. `setup()` läuft einmal nach dem Einschalten oder einem Reset.
`loop()` läuft danach immer wieder. Eine Funktion ist ein benannter Block aus Anweisungen, den andere Stellen
im Programm mit seinem Namen aufrufen.

Den Sekundentakt liefert ein Timer-Interrupt. Ein Timer ist ein Zähler im Mikrocontroller, der unabhängig vom
Programm läuft. Nach einer eingestellten Zeit unterbricht er das Programm kurz und ruft eine festgelegte
Funktion auf, die Interrupt-Routine. Danach läuft das Programm an der unterbrochenen Stelle weiter.

Der Ablauf sieht so aus:

1. `setup()` richtet Timer, RTC und LCD ein.
2. Jede Sekunde ruft der Timer `TimingISR()` auf. Diese Funktion setzt das Signal `Update` auf `ON`.
3. `loop()` prüft das Signal immer wieder und ruft bei `ON` die Funktion `TimeUpdate()` auf. Sie liest die RTC
   und setzt `Update` zurück.
4. Ist die Minute neu, schreibt `TimeUpdate()` über `writeToLCD()` Datum und Uhrzeit auf das LCD.

## Bibliotheken und Einstellungen

```cpp
#define ON 1
#define OFF 0
#include <TimerOne.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "DS1307.h"
```

`#define` gibt einem festen Wert einen Namen. Vor dem Übersetzen ersetzt der Compiler jedes `ON` durch `1` und
jedes `OFF` durch `0`.

`#include` bindet eine Bibliothek ein, also fertigen Code für eine bestimmte Aufgabe. `TimerOne.h` steuert den
Timer 1 des Mikrocontrollers. `Wire.h` ist für den I2C-Bus zuständig. `LiquidCrystal_I2C.h` steuert das LCD
über einen I2C-Adapter, `DS1307.h` die RTC.

I2C ist eine Verbindung über zwei Leitungen (SDA für Daten, SCL für den Takt). Mehrere Bausteine hängen
parallel daran und unterscheiden sich über ihre Adresse. LCD und RTC teilen sich hier denselben Bus.

```cpp
LiquidCrystal_I2C lcd(0x27, 20, 4);
DS1307 clock;
```

Die beiden Zeilen legen Objekte für LCD und RTC an. Ein Objekt fasst Daten und Funktionen für ein Gerät
zusammen. Dem LCD übergibt der Sketch die I2C-Adresse `0x27`, 20 Spalten und 4 Zeilen. `0x27` ist eine
Hexadezimalzahl, also eine Zahl zur Basis 16. Sie entspricht der Dezimalzahl 39.

## Globale Variablen

Eine Variable ist ein benannter Speicherplatz für einen Wert. Steht sie außerhalb jeder Funktion, ist sie
global. Alle Funktionen können sie lesen und ändern, und sie behält ihren Wert zwischen den Aufrufen.

```cpp
uint8_t currentLine = 0;
volatile unsigned char Update = OFF;
unsigned char lastminutes = 100;
bool settime = false;
bool serialdebug = true;
```

`uint8_t` und `unsigned char` sind beide ganze Zahlen von 0 bis 255. `currentLine` merkt sich, in welche
LCD-Zeile der nächste Text kommt.

`Update` ist das Signal zwischen Interrupt-Routine und `loop()`. `volatile` sagt dem Compiler, dass sich der
Wert jederzeit von außen ändern kann, hier durch den Interrupt. Ohne `volatile` dürfte der Compiler den Wert
einmal lesen und sich merken, und `loop()` würde die Änderung unter Umständen nie bemerken.

`lastminutes` speichert die Minute, die zuletzt auf dem LCD stand. Der Startwert 100 kommt als Minute nie vor,
deshalb schreibt der Sketch beim ersten Durchlauf auf jeden Fall. Die Variablen `hour`, `minute`, `days`,
`month` und `year` nehmen die Werte der RTC auf. `second` legt der Sketch an, benutzt sie aber nicht.

`bool` ist ein Wahrheitswert, also `true` (wahr) oder `false` (falsch). `settime` stellt beim Start die RTC.
`serialdebug` steht auf `true` und schaltet zusätzliche Ausgaben auf der seriellen Schnittstelle ein.

## setup()

```cpp
Serial.begin(9600);
Timer1.initialize(1000000);
Timer1.attachInterrupt(TimingISR);
clock.begin();
```

`Serial.begin(9600)` startet die serielle Schnittstelle mit 9600 Baud. Über sie schickt der Arduino Text per
USB an den PC, wo ihn der serielle Monitor der Arduino IDE anzeigt.

`Timer1.initialize(1000000)` stellt Timer 1 auf 1.000.000 Mikrosekunden, also eine Sekunde.
`Timer1.attachInterrupt(TimingISR)` legt fest, dass der Timer danach jedes Mal `TimingISR` aufruft.

`clock.begin()` startet den I2C-Bus. Steht `settime` auf `true`, schreibt der Sketch ein festes Datum, eine
Uhrzeit und einen Wochentag in die RTC. Zum Schluss initialisiert `lcd.init()` das LCD. Die
Hintergrundbeleuchtung bleibt dabei noch aus.

## loop() und TimingISR()

```cpp
void loop() {
  if (Update == ON)
  {
    TimeUpdate();
  }
}

void TimingISR()
{
  Update = ON;
  if (serialdebug) {
    Serial.println("Event");
  }
}
```

`loop()` prüft mit `if`, ob `Update` auf `ON` steht. `==` vergleicht zwei Werte. Die Interrupt-Routine setzt
das Signal und schreibt, weil `serialdebug` an ist, jede Sekunde „Event“ an den PC. Das Lesen der RTC über I2C
dauert länger, deshalb übernimmt das `loop()` und nicht die Interrupt-Routine, die das übrige Programm anhält.

## TimeUpdate()

```cpp
clock.getTime();
...
hour = clock.hour;
minute = clock.minute;
...
Update = OFF;
```

`clock.getTime()` liest Datum und Uhrzeit aus der RTC. Die Bibliothek legt die Werte in Variablen des Objekts
ab, etwa `clock.hour`. Mit `serialdebug` gibt der Sketch die volle Zeit samt Sekunden und vierstelligem Jahr
aus. Die RTC speichert nur die letzten zwei Stellen des Jahres, deshalb rechnet er für diese Ausgabe 2000
dazu. Danach kopiert er die Werte in seine eigenen Variablen und setzt `Update` zurück.

```cpp
if (lastminutes != minute) {
  char buffer[16];
  sprintf(buffer, "%d.%d.%d", days, month, year);
  char buffer2[16];
  sprintf(buffer2, "%d:%d", hour, minute);
  lastminutes = minute;

  lcd.backlight();
  writeToLCD(buffer, true);
  writeToLCD(buffer2, true);
}
```

`!=` heißt „ungleich“. Nur bei einer neuen Minute geht es weiter. `char buffer[16]` ist ein Array aus 16
Zeichen. Ein Array ist eine Reihe von Werten gleichen Typs. `sprintf` baut darin einen Text nach einer Vorlage
zusammen und ersetzt jedes `%d` durch die nächste Zahl. Aus Tag 12, Monat 1 und Jahr 22 wird `12.1.22`, aus
17:05 wird `17:5`, denn die Vorlage setzt keine führenden Nullen.

`lcd.backlight()` schaltet die Beleuchtung ein. Danach schreibt `writeToLCD()` die beiden Texte untereinander.

## writeToLCD()

```cpp
void writeToLCD(String text, bool withserial) {
  if (withserial) {
    Serial.println(text);
  }
  if (currentLine > 1) {
    lcd.clear();
    currentLine = 0;
  }
  lcd.setCursor(0, currentLine);
  lcd.print(text);
  currentLine++;
}
```

Die Funktion bekommt zwei Parameter, also Werte, die der Aufrufer mitgibt. `text` ist der Text, `withserial`
entscheidet, ob er auch an den PC geht. `String` ist ein Datentyp für Texte, der seine Länge selbst verwaltet.

`currentLine` zählt die Zeilen mit. Nach zwei Zeilen steht der Wert auf 2. Beim nächsten Aufruf, also bei der
nächsten Minute, löscht `lcd.clear()` das LCD, und es geht wieder in Zeile 0 los. `lcd.setCursor(0,
currentLine)` setzt die Schreibposition an den Anfang der Zeile. `currentLine++` erhöht den Zähler um 1. Das
LCD hat vier Zeilen, der Sketch nutzt nur die oberen zwei.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| `setup()` / `loop()` | Pflichtfunktionen jedes Sketches, einmal beim Start bzw. immer wieder |
| Variable | benannter Speicherplatz für einen Wert |
| `uint8_t`, `unsigned char` | ganze Zahl von 0 bis 255 |
| `bool` | Wahrheitswert, `true` oder `false` |
| `String` | Datentyp für Texte |
| `#define` | fester Wert mit Namen |
| Array | Reihe von Werten gleichen Typs |
| Parameter | Wert, den eine Funktion beim Aufruf bekommt |
| Timer-Interrupt | Timer unterbricht das Programm in festen Abständen und ruft eine Funktion auf |
| `volatile` | Variable, die sich außerhalb des normalen Programmablaufs ändern kann |
| I2C | Bus mit zwei Leitungen (SDA, SCL) für mehrere Bausteine mit eigener Adresse |
| RTC | Echtzeituhr, ein Chip mit Batterie, der die Zeit weiterzählt |
| serielle Schnittstelle | Textverbindung zwischen Arduino und PC über USB |
