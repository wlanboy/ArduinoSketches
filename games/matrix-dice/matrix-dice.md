# matrix-dice

Elektronischer Würfel mit einem Taster. Eine 8x8-LED-Matrix zeigt die Augen nach einer kurzen
Rollanimation, ein Grove-LCD mit RGB-Backlight (16x2) zeigt Ergebnis, Verlauf und Statistik. Außer dem Würfel gibt es einen Münzwurf
und eine Lottoziehung.

## Bedienung

| Taster an D2 | Wirkung |
|---|---|
| einmal kurz drücken | einen Würfel werfen, die Münze werfen oder Lotto ziehen |
| zweimal kurz drücken (innerhalb 0,4 s) | im Würfel-Modus zwei Würfel werfen |
| lang drücken (1 s) | Modus wechseln: Würfel, Münzwurf, Lotto |

Im Würfel-Modus wartet der Sketch nach einem kurzen Druck 0,4 Sekunden, ob ein zweiter folgt. In den anderen
Modi geht es sofort beim Loslassen los.

Nach einem Moduswechsel zeigt die Matrix den Anfangsbuchstaben: `W`, `M` oder `L`.

## Modi

### Würfel

Ein Würfel nutzt die ganze Matrix, jedes Auge ist 2x2 Punkte groß. Zwei Würfel stehen nebeneinander, je
3 Spalten breit mit Augen aus 1x2 Punkten. Vor dem Ergebnis wechseln die Augen 14-mal und werden dabei
langsamer. Das Ergebnis würfelt der Sketch danach neu, es hängt nicht von der Animation ab.

```
3+5=8 <4 11 7
2W 12x 6.92
```

Zeile 1 zeigt den Wurf und hinter `<` bis zu drei vorige Würfe, der neueste steht vorn. Bei zwei Würfeln
ist es jeweils die Summe. Zeile 2 zeigt Anzahl und Mittelwert, getrennt für einen und zwei Würfel. Bei einem
fairen Würfel nähert sich der Mittelwert 3,5 bzw. 7.

### Münzwurf

Die Matrix wechselt zwischen `K`, einer Kante und `Z` und bleibt bei Kopf (`K`) oder Zahl (`Z`) stehen.
Das LCD zählt, wie oft jede Seite kam.

### Lotto 6 aus 49

Der Sketch zieht sechs Zahlen ohne Wiederholung und eine Superzahl (0 bis 9). Jede Zahl läuft einmal über die
Matrix und erscheint dann auf dem LCD. Am Ende stehen die Zahlen sortiert dort, drei pro Zeile, daneben die
Nummer der Ziehung und die Superzahl (`SZ`).

```
 3 11 17 Nr.4
25 38 49 SZ 7
```

Alle Ergebnisse gehen zusätzlich seriell mit 9600 Baud raus.

## Zufall

Den Startwert für `random()` mischt der Sketch beim Einschalten aus dem Rauschen der offenen Eingänge A0 bis
A3 und `micros()`. Bei jedem Tastendruck mischt er den Zeitpunkt in Mikrosekunden und einen weiteren
Messwert dazu. Den Zeitpunkt bestimmt der Mensch am Taster, und er ist nicht vorhersagbar.

## Verkabelung

| Bauteil | Arduino Uno |
|---|---|
| Taster (liefert HIGH, wenn er gedrückt ist) | D2 |
| Rauschquelle | A0, A1, A2 und A3 offen lassen |

### Matrix und LCD anschließen

Matrix und LCD hängen parallel am I2C-Bus und teilen sich alle vier Leitungen:

| 8x8-Backpack | Grove-LCD (Kabelfarbe) | Arduino Uno |
|---|---|---|
| VCC | VCC (rot) | 5V |
| GND | GND (schwarz) | GND |
| SDA (D) | SDA (weiß) | A4 (SDA) |
| SCL (C) | SCL (gelb) | A5 (SCL) |

Mit einem Grove Base Shield kommt das LCD an einen I2C-Port und der Taster an Port D2. Die Matrix lässt sich
dann an 5V, GND, A4 und A5 der Buchsenleisten stecken. Ohne Shield geht es über ein Steckbrett:

1. Den Uno vom USB-Kabel trennen.
2. 5V und GND des Uno auf die Versorgungsleisten legen, A4 und A5 auf je eine freie Reihe.
3. VCC und GND von Matrix und LCD an die Versorgungsleisten stecken.
4. SDA von beiden in die Reihe von A4 stecken, SCL von beiden in die Reihe von A5.

Ob beide Geräte am Bus antworten, zeigt der Sketch [i2c_scan](../../clock/i2c_scan/i2c_scan.md).

Die Matrix hat die I2C-Adresse `0x70`. Das LCD nutzt `0x3E` für den Text und je nach Version `0x62` oder
`0x30` für das Backlight. Ältere Versionen hören nach dem Einschalten zusätzlich auf `0x70`. `lcd.begin()`
schaltet das ab, deshalb startet der Sketch das LCD vor der Matrix.

Ein Taster ohne Grove-Modul braucht einen Pull-down-Widerstand (10 kΩ) von D2 nach GND.

## Board

Arduino Uno. Benötigt werden die Bibliotheken „Grove_LCD_RGB_Backlight“, „Adafruit LED Backpack“ und „Adafruit
GFX“.
