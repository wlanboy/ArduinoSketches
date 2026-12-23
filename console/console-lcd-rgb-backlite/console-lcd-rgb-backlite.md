# console-lcd-rgb-backlite

Ein Grove LCD RGB Backlight (16x2) zeigt Texte, die der PC über die serielle Schnittstelle schickt. Die erste
Ziffer einer Zeile legt die Farbe der Hintergrundbeleuchtung fest.

## Bedienung

Im seriellen Monitor der Arduino IDE 9600 Baud und als Zeilenende *Neue Zeile* einstellen. Der Sketch wertet
eine Eingabe erst beim Zeilenende aus und antwortet dann mit `OK`.

| Eingabe | Wirkung |
|---|---|
| `1Hallo` oder `1 Hallo` | LCD rot, Text „Hallo“ |
| `3` | nur die Farbe wechseln, der Text bleibt stehen |
| `Hallo` | Text anzeigen, die Farbe bleibt |
| `2 ` (Ziffer und Leerzeichen) | Farbe wechseln und Text löschen |
| `0` | Licht aus, der Text bleibt stehen |
| `#` | Blinken einschalten, beim nächsten `#` wieder ausschalten |
| `#1Alarm` | Blinken umschalten, LCD rot, Text „Alarm“ |

| Ziffer | Farbe |
|---|---|
| 0 | Licht aus |
| 1 | Rot |
| 2 | Grün |
| 3 | Blau |
| 4 | Gelb |
| 5 | Cyan |
| 6 | Magenta |
| 7 | Orange |
| 8 | Violett |
| 9 | Weiß |

Nach `0` bleibt das Licht aus, bis eine Eingabe mit `1` bis `9` beginnt.

Das Blinken läuft bei neuen Texten und Farben weiter, bis wieder ein `#` kommt. Das `#` muss ganz am Anfang
stehen, an anderer Stelle gehört es zum Text.

Jeder neue Text ersetzt den alten. Nach 16 Zeichen geht es in der zweiten Zeile weiter, ab 32 Zeichen schneidet
der Sketch ab. Beginnt der Text selbst mit einer Ziffer, muss die Farbe davor stehen, zum Beispiel `9 24 Grad`.

Umlaute und ß zeigt das LCD falsch an, weil der PC sie als UTF-8 schickt. Stattdessen `ae`, `oe`, `ue` und `ss`
schreiben.

## Verkabelung

| LCD | Arduino Uno |
|---|---|
| VCC | 5V |
| GND | GND |
| SDA | A4 (SDA) |
| SCL | A5 (SCL) |

Mit einem Grove Base Shield oder am Seeeduino Lotus kommt das LCD an einen I2C-Port.

## Board

In der IDE das angeschlossene Board wählen, zum Beispiel *Arduino Uno* oder *Seeeduino Lotus*. Benötigt wird die
Bibliothek „Grove - LCD RGB Backlight“ von Seeed Studio.
