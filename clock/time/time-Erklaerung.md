# time: So funktioniert der Code

Der Sketch liest die Uhrzeit aus einer Echtzeituhr (RTC) und zeigt Stunde und Minute auf einem 4-stelligen
7-Segment-Display. Bedienung und Verkabelung beschreibt [time.md](time.md).

## Überblick

Jeder Arduino-Sketch hat zwei Pflichtfunktionen. `setup()` läuft einmal nach dem Einschalten oder einem Reset.
`loop()` läuft danach immer wieder, solange das Board Strom hat. Eine Funktion ist ein benannter Block aus
Anweisungen, den andere Stellen im Programm mit seinem Namen aufrufen.

In diesem Sketch richtet `setup()` die serielle Schnittstelle, die RTC und das Display ein und zeigt sofort
die aktuelle Zeit. `loop()` wartet jeweils 200 Millisekunden und ruft dann `updateClock()` auf. Diese Funktion
fragt die RTC und schreibt die Zeit nur dann neu, wenn sich die Sekunde geändert hat.

## Bibliotheken und Einstellungen

```cpp
#include "DS1307.h"
#include "TM1637.h"

#define CLK 2
#define DIO 3
```

`#include` bindet eine Bibliothek ein. Eine Bibliothek ist fertiger Code von anderen Entwicklern, hier für die
RTC vom Typ DS1307 und für den Display-Baustein TM1637. Der Sketch muss dadurch nicht selbst wissen, welche
Bytes diese Bausteine erwarten.

`#define` legt einen Namen für einen festen Wert fest. Vor dem Übersetzen ersetzt der Compiler jedes `CLK`
durch `2` und jedes `DIO` durch `3`. Das sind die beiden Pins, an denen das Display hängt. Wer das Display an
andere Pins steckt, ändert nur diese zwei Zeilen.

```cpp
const bool settime = false;
const char BUILD_STAMP[] = __DATE__ " " __TIME__;
```

`const` bedeutet, dass sich der Wert während des Programms nicht ändert. `bool` ist ein Datentyp mit nur zwei
möglichen Werten, `true` (wahr) und `false` (falsch). Mit `settime` entscheidet man vor dem Hochladen, ob der
Sketch die Uhr stellen soll.

`BUILD_STAMP` ist eine Zeichenkette, also ein Text. In C++ ist das ein Array aus Zeichen (`char`). Ein Array
ist eine Reihe von Werten gleichen Typs, die hintereinander im Speicher liegen. `__DATE__` und `__TIME__`
füllt der Compiler beim Übersetzen mit Datum und Uhrzeit des Kompilierens, zum Beispiel
`"Dec 23 2026 21:04:00"`.

## Globale Variablen

```cpp
DS1307 rtc;
TM1637 display(CLK, DIO);
uint8_t lastSecond = 255;
```

Eine Variable ist ein benannter Speicherplatz für einen Wert. Global heißt sie, wenn sie außerhalb jeder
Funktion steht. Dann können alle Funktionen sie lesen und ändern, und sie behält ihren Wert über alle
Durchläufe von `loop()`.

`rtc` und `display` sind Objekte aus den Bibliotheken. Über sie ruft der Sketch Funktionen wie `rtc.getTime()`
oder `display.display(...)` auf. Dem Display übergibt er dabei die beiden Pins.

`uint8_t` ist eine ganze Zahl ohne Vorzeichen mit 8 Bit, also von 0 bis 255. `lastSecond` merkt sich die
zuletzt angezeigte Sekunde. Der Startwert 255 kommt als Sekunde nie vor. Dadurch zeigt der erste Aufruf von
`updateClock()` die Zeit auf jeden Fall an.

## setup()

```cpp
Serial.begin(9600);
rtc.begin();
display.set(BRIGHT_TYPICAL);
display.init();
display.point(POINT_ON);
```

`Serial.begin(9600)` startet die serielle Schnittstelle mit 9600 Baud (Bit pro Sekunde). Über sie schickt der
Arduino Text per USB an den PC, wo ihn der serielle Monitor der Arduino IDE anzeigt.

`rtc.begin()` startet den I2C-Bus. I2C ist eine Verbindung über zwei Leitungen (SDA für Daten, SCL für den
Takt), an der mehrere Bausteine hängen können. Jeder Baustein hat eine eigene Adresse. Die RTC ist ein kleiner
Uhrenchip mit Knopfzelle, der die Zeit auch ohne Strom vom Arduino weiterzählt.

Danach setzt der Sketch die Helligkeit des Displays, initialisiert es und schaltet den Doppelpunkt zwischen
Stunden und Minuten dauerhaft ein. Steht `settime` auf `true`, ruft `setup()` zusätzlich `setTimeFromBuild()`
auf. Zum Schluss ruft es `updateClock()` auf, damit die Zeit sofort sichtbar ist und nicht erst nach dem
ersten Durchlauf von `loop()`.

## loop()

```cpp
void loop() {
  delay(200);
  updateClock();
}
```

`delay(200)` hält das Programm 200 Millisekunden an. Der Sketch fragt die RTC also etwa fünfmal pro Sekunde.
Dadurch erkennt er jeden Sekundenwechsel spätestens nach 200 ms. Da der Sketch sonst nichts zu tun hat, stört
das Warten hier nicht.

## Die Funktionen

### updateClock()

```cpp
rtc.getTime();
if (!timeValid()) {
  int8_t dashes[] = {'-', '-', '-', '-'};
  display.display(dashes);
  lastSecond = 255;
  return;
}
```

`rtc.getTime()` liest Sekunde, Minute, Stunde, Tag, Monat und Jahr aus der RTC und legt sie in Variablen des
Objekts ab, etwa `rtc.second` oder `rtc.hour`. Danach prüft `timeValid()`, ob die Werte stimmen können. Das `!`
kehrt das Ergebnis um. Ist die Zeit also nicht gültig, schreibt der Sketch eine Meldung auf die serielle
Schnittstelle, zeigt vier Striche und verlässt die Funktion mit `return` vorzeitig. `lastSecond = 255` sorgt
dafür, dass die Zeit sofort wieder erscheint, wenn die RTC wieder antwortet.

```cpp
if (rtc.second != lastSecond) {
  lastSecond = rtc.second;
  showTime();
  printTime();
}
```

`!=` heißt „ungleich“. Nur bei einer neuen Sekunde ruft der Sketch `showTime()` und `printTime()` auf. So
schreibt er die serielle Ausgabe einmal pro Sekunde und nicht fünfmal.

### showTime()

```cpp
int8_t digits[] = {
  (int8_t)(rtc.hour / 10), (int8_t)(rtc.hour % 10),
  (int8_t)(rtc.minute / 10), (int8_t)(rtc.minute % 10)
};
display.display(digits);
```

Das Display braucht vier einzelne Ziffern. Bei ganzen Zahlen schneidet `/` den Rest ab, `14 / 10` ergibt also
1. `%` liefert genau diesen Rest, `14 % 10` ergibt 4. Aus 14:07 werden so die Ziffern 1, 4, 0 und 7.
`(int8_t)` wandelt jedes Ergebnis in eine 8-Bit-Zahl mit Vorzeichen um, weil die Bibliothek diesen Typ
erwartet.

### printTime()

```cpp
char buffer[24];
snprintf(buffer, sizeof(buffer), "%02u.%02u.%04u %02u:%02u:%02u",
         rtc.dayOfMonth, rtc.month, rtc.year + 2000, rtc.hour, rtc.minute, rtc.second);
Serial.println(buffer);
```

`snprintf` baut einen Text nach einer Vorlage zusammen und schreibt ihn in das Array `buffer`. Jedes `%02u`
ersetzt es durch eine Zahl mit mindestens zwei Stellen und führender Null, aus 7 wird also `07`. `%04u` gibt
das Jahr vierstellig aus. Die RTC speichert nur die letzten zwei Stellen des Jahres, deshalb rechnet der
Sketch 2000 dazu. `sizeof(buffer)` ist die Größe des Arrays. `snprintf` schreibt nie mehr Zeichen hinein, als
Platz ist. `Serial.println` schickt den Text mit Zeilenumbruch an den PC.

### setTimeFromBuild()

Die Funktion stellt die RTC auf den Zeitpunkt, an dem der Sketch kompiliert wurde.

```cpp
sscanf(BUILD_STAMP, "%3s %d %d %d:%d:%d", monthName, &day, &year, &hour, &minute, &second);
int month = (strstr(months, monthName) - months) / 3 + 1;
```

`sscanf` ist das Gegenstück zu `snprintf`. Es zerlegt einen Text nach einer Vorlage und schreibt die Teile in
Variablen. `%3s` liest drei Buchstaben für den Monat, `%d` jeweils eine ganze Zahl. Das `&` vor dem
Variablennamen übergibt die Speicheradresse der Variablen, damit `sscanf` hineinschreiben kann.

Der Monat steht als englische Abkürzung im Text, zum Beispiel `Dec`. Die Zeichenkette `months` enthält alle
zwölf Abkürzungen ohne Trennzeichen. `strstr` sucht `monthName` darin und liefert die Stelle, an der es den
Text gefunden hat. Zieht man den Anfang von `months` ab, bleibt der Abstand in Zeichen, bei `Dec` also 33.
Geteilt durch 3 und plus 1 ergibt das den Monat 12.

Danach übergibt die Funktion Datum, Uhrzeit und Wochentag an die Bibliothek und schreibt mit `rtc.setTime()`
alles in die RTC.

### dayOfWeek()

```cpp
const uint8_t offsets[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
if (month < 3) year--;
uint8_t dow = (year + year / 4 - year / 100 + year / 400 + offsets[month - 1] + day) % 7;
return dow == 0 ? SUN : dow;
```

Die Funktion berechnet den Wochentag nach einem bekannten Rechenverfahren (Methode von Sakamoto). Jeder Monat
hat einen festen Korrekturwert im Array `offsets`. `offsets[month - 1]` holt den Wert für den Monat. Arrays
zählen ab 0, deshalb steht der Januar an Position 0. Januar und Februar zählt das Verfahren zum Vorjahr, damit
der Schalttag am Ende eines Rechenjahres liegt. Das Ergebnis `% 7` liegt zwischen 0 (Sonntag) und 6
(Samstag).

Die Bibliothek zählt die Wochentage dagegen von 1 (Montag) bis 7 (Sonntag). Der Ausdruck `bedingung ? a : b`
liefert `a`, wenn die Bedingung stimmt, sonst `b`. Aus 0 wird so `SUN`, also 7. Die Werte 1 bis 6 passen
schon.

### timeValid()

```cpp
return rtc.hour < 24 && rtc.minute < 60 && rtc.second < 60
       && rtc.month >= 1 && rtc.month <= 12
       && rtc.dayOfMonth >= 1 && rtc.dayOfMonth <= 31;
```

`&&` heißt „und“. Die Funktion liefert nur dann `true`, wenn jeder einzelne Wert in seinem erlaubten Bereich
liegt. Antwortet die RTC nicht, liefert die Bibliothek unmögliche Werte wie Monat 165, und die Prüfung schlägt
fehl.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| `setup()` / `loop()` | Pflichtfunktionen jedes Sketches, einmal beim Start bzw. immer wieder |
| Variable | benannter Speicherplatz für einen Wert |
| `uint8_t`, `int8_t` | ganze Zahl mit 8 Bit, ohne Vorzeichen (0 bis 255) bzw. mit Vorzeichen (-128 bis 127) |
| `bool` | Wahrheitswert, `true` oder `false` |
| `#define`, `const` | fester Wert mit Namen |
| `#include` | bindet eine Bibliothek ein |
| Array | Reihe von Werten gleichen Typs, Zugriff über die Position ab 0 |
| `/` und `%` | ganzzahlige Division und Rest der Division |
| serielle Schnittstelle | Textverbindung zwischen Arduino und PC über USB |
| I2C | Bus mit zwei Leitungen (SDA, SCL) für mehrere Bausteine mit eigener Adresse |
| RTC | Echtzeituhr, ein Chip mit Batterie, der die Zeit weiterzählt |
| TM1637 | Steuerchip des 4-stelligen 7-Segment-Displays |
