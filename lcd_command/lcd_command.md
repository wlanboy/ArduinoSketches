# lcd_command

Der PC beschreibt ein 20x4-LCD mit I2C-Adapter (PCF8574, Adresse `0x27`) über serielle Kommandos. Das
Protokoll stellt die Bibliothek CmdMessenger bereit.

## Funktionsweise

Der Sketch hält vier Textzeilen im Speicher und schreibt sie alle zwei Sekunden auf das LCD. Die Kommandos
kommen über die serielle Schnittstelle (9600 Baud). Felder trennt ein Komma, ein Kommando endet mit `;`.

| Kommando | Bedeutung |
|---|---|
| `2,<zeile>,<länge>;` | Zeile 1 bis 4 lesen. Der Sketch gibt den Text als Klartext aus und antwortet mit Kommando `4` und der Zeilennummer. |
| `3,<zeile>,<länge>,<text>;` | Text in Zeile 1 bis 4 schreiben. `<länge>` ist die Puffergröße für den Text samt Endezeichen, also höchstens eine Stelle mehr als die Textlänge. Der Sketch begrenzt sie auf 1 bis 21. |

Beispiele aus dem Code:

```
2,0,20;
3,1,21,Hello World;
3,2,21,github.com/wlanboy;
3,3,21,.....................;
```

Nach dem Start meldet der Sketch `0,Arduino has started!;`. Unbekannte Kommandos beantwortet er mit `1,...`.

## Verkabelung

| LCD-I2C-Adapter | Arduino Uno |
|---|---|
| GND | GND |
| VCC | 5V |
| SDA | A4 (SDA) |
| SCL | A5 (SCL) |
