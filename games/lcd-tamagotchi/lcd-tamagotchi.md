# lcd-tamagotchi

Ein Haustier auf einem 20x4-LCD (LMB204BFC mit I2C-Adapter von YwRobot), bedient über einen Taster. Es wird
hungrig, gelangweilt und müde. Wer sich zu lange nicht kümmert, dem läuft es weg. Eine blaue LED und ein Buzzer
melden, wie es ihm geht.

```
  012     Satt  ####.
  345     Laune ###=.
3h12m     Wach  ##...
>Essen Spiel Schlaf
```

Die Ziffern 0 bis 5 stehen hier für das Tier. Es ist 15x16 Pixel groß und setzt sich aus sechs eigenen
LCD-Zeichen zusammen. Es läuft umher, blinzelt und zeigt mit dem Mund, wie es ihm geht. Links unter dem Tier
steht sein Alter, eine Meldung oder ein Wunsch.

## Bedienung

| Taster an D4 | Wirkung |
|---|---|
| kurz drücken | nächste Aktion wählen |
| lang drücken (0,7 s) | gewählte Aktion ausführen |
| beim Einschalten 3 s halten | neues Ei, das bisherige Tier ist weg |

Ein neues Ei schlüpft nach fünf Drücken. Zwei Minuten nach dem letzten Druck geht das Licht aus. Der nächste
Druck schaltet nur das Licht ein. Sinkt ein Wert unter 25, geht es von selbst einmal an.

## Werte und Aktionen

Alle Balken bedeuten: voll ist gut. Ein ganzes Zeichen steht für 20 Punkte, ein halbes für 10.

| Balken | von voll auf leer | im Schlaf |
|---|---|---|
| Satt | 2 h 30 min | halb so schnell |
| Laune | 1 h 40 min | bleibt gleich |
| Wach | 3 h 20 min | in 10 min von leer auf voll |

| Aktion | Wirkung | geht nicht |
|---|---|---|
| Essen | Satt +20 | bei Satt über 90 |
| Spiel | Laune +20, Wach -8, Satt -5 | bei Wach oder Satt unter 15 |
| Schlaf | schläft, bis Wach voll ist | bei Wach über 80 |
| Wecken | steht im Schlaf anstelle von Schlaf, kostet 10 Laune | |

Bei Wach 0 schläft das Tier von selbst ein. Stehen Satt oder Laune zwei Stunden lang auf 0, läuft es weg. Das LCD
zeigt dann sein Alter und das höchste Alter aller Tiere. Ein langer Druck legt ein neues Ei.

## LED und Töne

| Zustand | LED | Buzzer |
|---|---|---|
| schläft | atmet langsam | fallende Tonfolge beim Einschlafen |
| ein Wert unter 25 | blitzt alle 2 Sekunden doppelt | ruft einmal |
| spielt | flackert | kurze Melodie |
| sonst | aus | eigene Töne für Essen, Schlüpfen, Aufwachen, Absagen und Weglaufen |

Die LED blitzt auch, wenn das Licht des LCD schon aus ist. Die Töne erzeugt
Timer 1 statt `tone()`. So lässt sich die Lautstärke einstellen, und die LED an D3 bleibt dimmbar.

## Spielstand

Der Spielstand liegt im internen EEPROM ab Adresse 16. Der Sketch speichert zehn Sekunden nach einer Aktion
und sonst alle 15 Minuten. Ohne Strom steht die Zeit für das Tier still. Über Nacht also ausschalten, sonst
ist es am Morgen weg.

## Anpassen

Die Konstanten stehen am Anfang des Sketches.

| Konstante | Bedeutung |
|---|---|
| `TIME_FACTOR` | Zeitraffer zum Testen, bei 60 vergeht pro Sekunde eine Minute |
| `RUNAWAY_SECONDS` | Zeit bis zum Weglaufen, 0 schaltet es ab |
| `VOLUME` | Lautstärke des Buzzers von 1 bis 50, 0 ist stumm |
| `BUTTON_TO_GND` | `true` für einen einfachen Taster gegen GND |

## Verkabelung

| Bauteil | Arduino Uno |
|---|---|
| Taster (liefert HIGH, wenn er gedrückt ist) | D4 |
| Blaue LED | D3 |
| Grove-Buzzer v1.1b, SIG | D6 |
| LCD-I2C-Adapter VCC | 5V |
| LCD-I2C-Adapter GND | GND |
| LCD-I2C-Adapter SDA | A4 (SDA) |
| LCD-I2C-Adapter SCL | A5 (SCL) |

Ein Grove-Taster passt direkt. Ein einfacher Taster kommt zwischen D4 und GND, dann `BUTTON_TO_GND` auf `true`
setzen. Einen Widerstand braucht er nicht.

Ein Grove-LED-Modul hat den Vorwiderstand schon an Bord. Eine einzelne LED braucht einen (z. B. 220 Ω) zwischen
D3 und dem langen Bein, das kurze kommt an GND. Der Buzzer hat außer SIG noch VCC an 5V und GND, NC bleibt frei.

Der Sketch erwartet das LCD unter der Adresse `0x27`. Bleibt es leer, zuerst den Kontrast am Poti des Adapters
einstellen. Hilft das nicht, zeigt [i2c_scan](../../clock/i2c_scan/i2c_scan.md) die tatsächliche Adresse.

## Board

Arduino Uno. Benötigt wird die Bibliothek „LiquidCrystal I2C“.
