# game_of_life

Conways Game of Life auf einer 8x8-LED-Matrix mit Adafruit LED Backpack (HT16K33, I2C-Adresse `0x70`).

## Funktionsweise

Beim Start schaltet der Sketch 20 bis 100 zufällig gewählte Zellen um. Ausgangspunkt ist ein R-Pentomino, das im
Code fest eingetragen ist. Danach berechnet er etwa alle 250 ms eine neue Generation nach den üblichen Regeln:

- Eine lebende Zelle mit weniger als zwei oder mehr als drei Nachbarn stirbt.
- Eine lebende Zelle mit zwei oder drei Nachbarn überlebt.
- Eine tote Zelle mit genau drei Nachbarn wird lebendig.

Der Rand gilt als tot, das Spielfeld läuft also nicht über die Kanten herum. Stirbt die gesamte Population,
erzeugt der Sketch ein neues Zufallsfeld und wartet vier Sekunden.

Die Anzeige zeigt alle lebenden Zellen einer Generation gleichzeitig. Nach einem Neustart steht das neue
Zufallsfeld während der vier Sekunden Pause schon auf der Matrix.

## Zufall

Der Startwert für den Zufallsgenerator kommt vom offenen Analogeingang A3. Der Sketch setzt ihn nur, wenn A0
mehr als 300 liefert. Liegt A0 darunter, startet das Spiel nach jedem Reset mit derselben Folge.

## Verkabelung

| Bauteil | Arduino Uno |
|---|---|
| Backpack VCC | 5V |
| Backpack GND | GND |
| Backpack SDA (D) | A4 (SDA) |
| Backpack SCL (C) | A5 (SCL) |
| A3 | bleibt unbeschaltet (Rauschquelle für den Zufall) |

A0 ist als Eingang für die Zufallsauswahl vorgesehen. Wie dort beschaltet werden soll, geht aus dem Code nicht
hervor. Für einen zufälligen Start muss A0 über 300 liegen, z. B. mit A0 an 5V.
