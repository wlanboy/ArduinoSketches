# display_scan

Sucht das Grove 4-Digit Display (TM1637) an den Pins D2 bis D9 und schaltet bei einem Treffer alle Segmente
ein. Damit lässt sich prüfen, ob das Display für den Sketch [time](../time/time.md) richtig angeschlossen ist.

## Ausgabe

Den seriellen Monitor auf 9600 Baud stellen. Der Sketch sucht alle 3 Sekunden und probiert jedes benachbarte
Pin-Paar in beiden Richtungen.

| Meldung | Bedeutung |
|---|---|
| `Gefunden: CLK an D2, DIO an D3` | Der TM1637 antwortet. Diese Pins gehören in `CLK` und `DIO` von `time.ino`. |
| `Kein TM1637 gefunden` | Nichts antwortet. Kabel, Port und Stromversorgung prüfen. |
| `2: Pin haengt auf LOW` | Der Pin wird auf LOW gezogen, z. B. durch einen Kurzschluss oder ein Modul ohne Strom. |

Beim Test sollte an D2 bis D9 nur das Display hängen. Die RTC am I2C-Port stört nicht.

## Board

In der IDE *Seeeduino Lotus* wählen. Bibliotheken braucht der Sketch nicht.
