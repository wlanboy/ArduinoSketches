# reaction-duel

Reaktionstest für eine Person oder zwei. Eine rote LED kündigt die Runde an, nach einer zufälligen Wartezeit
wechselt sie auf Grün. Gemessen wird die Zeit bis zum Tastendruck. Wer vor Grün drückt, macht einen
Fehlstart.

## Bedienung

Nach dem Einschalten zeigt das LCD `T1 Einzel T2 Duo`, das 7-Segment-Display die Bestzeit.

| Eingabe | Wirkung |
|---|---|
| Taster 1 im Menü | Einzelmodus |
| Taster 2 im Menü | Duell |
| Taster 1 beim Einschalten halten | Bestzeit löschen |

## Ablauf einer Runde

1. Die rote LED leuchtet, das LCD zeigt `Achtung ...`.
2. Nach 2 bis 6 Sekunden (zufällig) geht die grüne LED an.
3. Der Sketch misst die Zeit bis zum ersten Tastendruck in Mikrosekunden und zeigt sie in Millisekunden.
4. Kommt nach 3 Sekunden kein Druck, endet die Runde mit `Zu langsam`.

In etwa jeder vierten Runde leuchtet vorher für 0,6 Sekunden die blaue LED. Wer bei Blau drückt, macht
ebenfalls einen Fehlstart. `DECOY_CHANCE = 0` schaltet diese Täuschung ab.

## Einzelmodus

Taster 1 ist der Reaktionstaster. Das TM1637 zeigt die Zeit in ms, das LCD Zeit und Bestzeit. Eine neue
Bestzeit färbt das LCD grün, der Buzzer spielt eine kurze Melodie, und der Sketch speichert sie im internen
EEPROM des Uno. Sie bleibt also auch ohne Strom erhalten.

Danach startet Taster 1 die nächste Runde, Taster 2 führt zurück ins Menü.

## Duell

Wer zuerst drei Punkte hat, gewinnt (Best of 5).

| Ereignis | Punkt |
|---|---|
| schneller gedrückt | für diesen Spieler |
| Fehlstart | für den anderen Spieler |
| beide im selben Moment oder beide Fehlstart | keiner |
| keiner drückt | keiner |

Zwischen den Runden zeigt das TM1637 die Reaktionszeit des Siegers und danach den Spielstand. Das LCD
leuchtet in der Farbe dessen, der vorn liegt: Cyan für Spieler 1, Magenta für Spieler 2, Weiß bei
Gleichstand. Nach dem Spiel startet ein beliebiger Taster wieder das Menü.

Während Grün fragt der Sketch beide Taster in einer engen Schleife ab. Ein Durchlauf dauert nur wenige
Mikrosekunden, die Reihenfolge der Abfrage bevorzugt also keinen Spieler merklich. Drücken beide im selben
Durchlauf, zählt das als gleichzeitig.

Ergebnisse und Spielstand gehen zusätzlich seriell mit 9600 Baud raus.

## Zufall

Den Startwert für `random()` mischt der Sketch beim Einschalten aus dem Rauschen der offenen Eingänge A1 bis
A3 und `micros()`. Nach jeder Runde mischt er den Zeitpunkt des Tastendrucks dazu.

## Verkabelung

| Bauteil | Arduino Uno |
|---|---|
| TM1637 VCC | 5V |
| TM1637 GND | GND |
| TM1637 CLK | D7 |
| TM1637 DIO | D8 |
| Taster Spieler 1 | D2 |
| Taster Spieler 2 | D3 |
| LED rot (über Vorwiderstand, z. B. 220 Ω) | D6 |
| LED grün (über Vorwiderstand) | D10 |
| LED blau (über Vorwiderstand) | D11 |
| Buzzer | D12 |
| RGB-LCD | I2C, siehe unten |
| Rauschquelle | A1, A2 und A3 offen lassen |

Die Kathoden der LEDs und der Minuspol des Buzzers gehen an GND.

Die Tastereingänge haben keinen internen Pull-up und werten HIGH als gedrückt. Jeder Taster liegt deshalb
zwischen 5V und dem Pin, ein Pull-down-Widerstand (z. B. 10 kΩ) zieht den Pin nach GND. Grove-Button-Module
liefern dieses Signal bereits. Mit einem Grove Base Shield kommen die Taster an die Ports D2 und D3, das
4-Digit Display an Port D7. Für die rote LED gibt es den Port D6. Grüne und blaue LED sowie der Buzzer sitzen
auf dem Steckbrett, weil das Shield für D10 bis D12 keine Grove-Ports hat.

### RGB-LCD anschließen

| RGB-LCD | Farbe am Grove-Kabel | Arduino Uno |
|---|---|---|
| VCC | rot | 5V |
| GND | schwarz | GND |
| SDA | weiß | A4 (SDA) |
| SCL | gelb | A5 (SCL) |

Mit einem Grove Base Shield reicht das Grove-Kabel vom LCD zu einem I2C-Port. Ohne Shield verbindet ein
Adapterkabel von Grove auf Jumper-Stecker das LCD mit dem Uno. 5V und GND laufen dann über die
Versorgungsleisten des Steckbretts, weil auch andere Bauteile sie brauchen.

## Board

Arduino Uno. Benötigt werden die Bibliotheken „Grove - LCD RGB Backlight“ und „Grove 4-Digit Display“ von
Seeed Studio. `EEPROM.h` gehört zum Board-Paket.
