# i2c_eeprom: So funktioniert der Code

Der Sketch testet ein externes EEPROM am I2C-Bus. Er ermittelt die Größe, gibt die ersten 320 Bytes aus,
überschreibt sie mit Nullen und gibt sie noch einmal aus. Bedienung und Verkabelung beschreibt
[i2c_eeprom.md](i2c_eeprom.md).

## Überblick

Jeder Arduino-Sketch hat zwei Pflichtfunktionen. `setup()` läuft einmal nach dem Einschalten oder einem Reset.
`loop()` läuft danach immer wieder. Eine Funktion ist ein benannter Block aus Anweisungen, den andere Stellen
im Programm mit seinem Namen aufrufen.

Bei diesem Sketch erledigt `setup()` die ganze Arbeit. `loop()` ist leer, der Test läuft also nur einmal pro
Start. Für die Ausgabe und das Löschen gibt es die Funktionen `dumpEEPROM()` und `cleanEEPROM()`.

Ein EEPROM ist ein Speicherchip, der seinen Inhalt auch ohne Strom behält. Ein 24LC256 fasst zum Beispiel
32768 Bytes. Jedes Byte hat eine Adresse, ab 0 gezählt, und enthält eine Zahl von 0 bis 255.

## Bibliotheken und globale Variablen

```cpp
#include <Wire.h>
#include <I2C_eeprom.h>

I2C_eeprom ee(0x50);
```

`#include` bindet eine Bibliothek ein, also fertigen Code für eine bestimmte Aufgabe. `Wire.h` steuert den
I2C-Bus. Das ist eine Verbindung über zwei Leitungen (SDA für Daten, SCL für den Takt), an der mehrere
Bausteine hängen können. Jeder Baustein hat eine eigene Adresse. `I2C_eeprom.h` kennt die Befehle, die ein
EEPROM über diesen Bus versteht.

Die letzte Zeile legt das Objekt `ee` an. Ein Objekt fasst Daten und Funktionen für ein Gerät zusammen. `0x50`
ist die I2C-Adresse des EEPROMs als Hexadezimalzahl (Basis 16), dezimal 80.

Die globale Variable `totals` legt der Sketch an, benutzt sie aber nicht.

## setup()

```cpp
Wire.begin();
ee.begin();
Serial.begin(9600);
```

`Wire.begin()` startet den I2C-Bus. Die Bibliothek erledigt das nicht selbst, deshalb steht der Aufruf vor
allem anderen. `ee.begin()` bereitet das EEPROM-Objekt vor. `Serial.begin(9600)` startet die serielle
Schnittstelle mit 9600 Baud. Darüber schickt der Arduino Text per USB an den PC, wo ihn der serielle Monitor
der Arduino IDE anzeigt.

```cpp
uint32_t size = ee.determineSize();
Serial.print("SIZE: ");
Serial.print(size);
Serial.println(" Bytes");
```

`ee.determineSize()` findet die Größe des Speichers heraus und liefert sie in Bytes. Die Bibliothek probiert
dafür Größen von 128 bis 65536 Bytes durch. Sie schreibt kurz Testwerte an die jeweilige Adresse und prüft, ob
diese beim Anfang des Speichers wieder auftauchen. Ein kleiner Speicher beginnt hinter seinem Ende nämlich
wieder bei Adresse 0. Die alten Werte stellt sie danach wieder her. Antwortet kein EEPROM, liefert die
Funktion 0.

Die Größe landet in einer Variablen vom Typ `uint32_t`, einer ganzen Zahl ohne Vorzeichen mit 32 Bit. Ein
`int` reicht auf dem Uno nur bis 32767 und könnte 65536 nicht speichern. `Serial.print()` schreibt Text oder
Zahlen ohne Zeilenumbruch, `Serial.println()` mit Zeilenumbruch.

```cpp
int len = 320;
dumpEEPROM(0, len);
cleanEEPROM(0, len);
dumpEEPROM(0, len);
```

Danach ruft `setup()` die drei Schritte nacheinander auf. Jede Funktion bekommt zwei Parameter, also Werte,
die sie beim Aufruf mitbekommt. Hier sind das die Startadresse 0 und die Länge 320.

## dumpEEPROM()

```cpp
addr = addr / 10 * 10;
length = (length + 9) / 10 * 10;
```

Die Ausgabe soll in Zeilen zu je 10 Bytes erscheinen. Bei ganzen Zahlen schneidet `/` den Rest ab. `addr / 10
* 10` rundet die Startadresse deshalb auf ein Vielfaches von 10 ab, aus 23 wird 20. `(length + 9) / 10 * 10`
rundet die Länge auf, aus 315 wird 320. Bei 0 und 320 ändert sich nichts.

```cpp
byte b = ee.readByte(addr);
for (int i = 0; i < length; i++)
{
  if (addr % 10 == 0)
  {
    Serial.println();
    Serial.print(addr);
    Serial.print(":\t");
  }
  Serial.print(b);
  b = ee.readByte(++addr);
  Serial.print("  ");
}
```

`byte` ist eine ganze Zahl von 0 bis 255, genau der Inhalt einer Speicherzelle. `ee.readByte(addr)` liest ein
Byte aus dem EEPROM.

Die `for`-Schleife läuft `length` Mal. Sie startet mit `i = 0`, erhöht `i` nach jedem Durchlauf um 1 und läuft,
solange `i` kleiner als `length` ist. `%` liefert den Rest einer Division. Ist `addr % 10` gleich 0, beginnt
eine neue Zeile. Der Sketch schreibt dann die Adresse, einen Doppelpunkt und ein Tabulatorzeichen (`\t`).
Danach gibt er das gelesene Byte aus.

`++addr` erhöht die Adresse um 1, bevor `readByte()` sie benutzt. Der Sketch liest also immer schon das
nächste Byte, während er das aktuelle ausgibt. Im letzten Durchlauf liest er dadurch ein Byte mehr, als er
ausgibt. Das schadet nicht.

## cleanEEPROM()

```cpp
for (int i = 0; i < length; i++)
{
  if (addr % 10 == 0)
  {
    uint8_t data2[10] = {0,0,0,0,0,0,0,0,0,0};
    Serial.println("writing line: " + String(addr, DEC));
    ee.writeBlock(addr, (uint8_t *) &data2, 10);
  }
  addr++;
}
```

Die Funktion rundet Adresse und Länge genauso wie `dumpEEPROM()`. Die Schleife geht dann jede Adresse durch,
handelt aber nur bei jeder zehnten. Dort legt sie ein Array aus zehn Nullen an. Ein Array ist eine Reihe von
Werten gleichen Typs. `uint8_t` entspricht `byte`, also 0 bis 255.

`String(addr, DEC)` wandelt die Adresse in einen Text mit Dezimalziffern um. Mit `+` hängt der Sketch ihn an
`"writing line: "` an und schickt das Ergebnis an den PC.

`ee.writeBlock()` schreibt die zehn Bytes ab der Adresse in einem Rutsch in das EEPROM. `&data2` ist die
Speicheradresse des Arrays, `(uint8_t *)` gibt ihr den Typ, den die Funktion erwartet. Nach 32 Blöcken stehen
in den Adressen 0 bis 319 nur noch Nullen. Der zweite Aufruf von `dumpEEPROM()` zeigt das.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| `setup()` / `loop()` | Pflichtfunktionen jedes Sketches, einmal beim Start bzw. immer wieder |
| Variable | benannter Speicherplatz für einen Wert |
| `byte`, `uint8_t` | ganze Zahl von 0 bis 255 |
| `int` | ganze Zahl von -32768 bis 32767 |
| `uint32_t` | ganze Zahl von 0 bis etwa 4,3 Milliarden |
| Parameter | Wert, den eine Funktion beim Aufruf bekommt |
| Array | Reihe von Werten gleichen Typs |
| `for`-Schleife | wiederholt Anweisungen mit Startwert, Bedingung und Schritt |
| `/` und `%` | ganzzahlige Division und Rest der Division |
| EEPROM | Speicherchip, der seinen Inhalt ohne Strom behält |
| I2C | Bus mit zwei Leitungen (SDA, SCL) für mehrere Bausteine mit eigener Adresse |
| serielle Schnittstelle | Textverbindung zwischen Arduino und PC über USB |
