# lcd_rom

Ein Grove-RGB-LCD (16x2) zeigt zwei Textzeilen an. Der PC setzt sie über serielle Kommandos (CmdMessenger),
und ein I2C-EEPROM an Adresse `0x50` speichert sie dauerhaft.

## Funktionsweise

Beim Start liest der Sketch beide Zeilen aus dem EEPROM. Der Bereich beginnt bei Adresse 61, jede Zeile ist
20 Bytes lang. Alle drei Sekunden prüft er, ob sich etwas geändert hat, und schreibt die Zeilen dann neu auf das
LCD. Danach stellt er die Hintergrundbeleuchtung auf Grau.

Die Kommandos kommen über die serielle Schnittstelle (9600 Baud):

| Kommando | Bedeutung | Farbe des LCD |
|---|---|---|
| `2,<zeile>,<länge>;` | Zeile 1 oder 2 aus dem Speicher lesen | blau |
| `3,<zeile>,<länge>,<text>;` | Zeile 1 oder 2 im Speicher setzen (nicht im EEPROM) | rot |
| `4,<zeile>,<länge>;` | Zeile 1 oder 2 aus dem EEPROM lesen und seriell ausgeben | grün |
| `5,<zeile>,<länge>,<text>;` | Zeile 1 oder 2 setzen und ins EEPROM schreiben | rot |

Bei `3` und `5` gibt `<länge>` an, wie viele Zeichen des Textes der Sketch höchstens übernimmt, mehr als 20
sind es nie. Bei `2` und `4` wertet er die Länge nicht aus. Eine andere Zeile als 1 oder 2 lehnen `4` und `5`
mit dem Kommando `1` (Fehler) ab, damit kein fremder Bereich des EEPROM überschrieben wird. `2` und `3`
ändern dann nichts.

Beispiele aus dem Code:

```
2,1,20;
3,1,20,Hallo;
4,1,20;
5,1,20,:-);
5,2,20,....................;
```

## Verkabelung

Das RGB-LCD und das EEPROM hängen beide am I2C-Bus.

| Bauteil | Arduino Uno |
|---|---|
| LCD und EEPROM VCC | 5V |
| LCD und EEPROM GND | GND |
| LCD und EEPROM SDA | A4 (SDA) |
| LCD und EEPROM SCL | A5 (SCL) |

Mit einem Grove Base Shield kommt das LCD an einen der I2C-Ports. Beim EEPROM legen A0, A1 und A2 auf
GND die Adresse `0x50` fest. Die Pinbelegung eines EEPROM-Chips steht in [i2c_eeprom](../i2c_eeprom/i2c_eeprom.md).
