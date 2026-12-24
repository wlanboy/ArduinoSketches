# lcd-4lines-serial-button

Ein 20x4-LCD (I2C, Adresse `0x27`) zeigt Texte, die über die serielle Schnittstelle kommen. Mit Steuerzeichen
lassen sich Uhrzeit und Datum von einer RTC (DS1307) anzeigen, das LCD löschen und die Beleuchtung schalten.

## Funktionsweise

Der Sketch sammelt serielle Zeichen (9600 Baud), bis ein Zeilenende kommt oder 20 Zeichen erreicht sind.
Leere Zeilen ignoriert er, das Zeilenende im seriellen Monitor darf also auch *Sowohl NL als auch CR* sein.
Danach wertet er das erste Zeichen aus:

| Erstes Zeichen | Aktion |
|---|---|
| `#` | Datum (`T.M.JJ`) und Uhrzeit (`H:M`) von der RTC in die nächsten zwei Zeilen schreiben |
| `*` | LCD löschen, Beleuchtung aus, wieder bei Zeile 1 beginnen |
| `+` | Beleuchtung an |
| anderes | Text in die nächste freie Zeile schreiben |

Der Taster schaltet zwischen „Beleuchtung an“ und „LCD löschen und Beleuchtung aus“ um.

Zum Stellen der Uhr setzt man `settime` in `setup()` auf `true`, trägt Datum und Uhrzeit ein und lädt den
Sketch einmal hoch. Danach setzt man `settime` wieder auf `false`.

## Verkabelung

LCD und RTC hängen beide am I2C-Bus.

| Bauteil | Arduino Uno |
|---|---|
| Taster | D4 |
| LCD und RTC VCC | 5V |
| LCD und RTC GND | GND |
| LCD und RTC SDA | A4 (SDA) |
| LCD und RTC SCL | A5 (SCL) |

Der Tastereingang hat keinen internen Pull-up und wertet HIGH als gedrückt. Der Taster liegt deshalb zwischen
5V und D4, ein Pull-down-Widerstand (z. B. 10 kΩ) zieht D4 nach GND. Ein Grove-Button-Modul liefert dieses
Signal bereits.
