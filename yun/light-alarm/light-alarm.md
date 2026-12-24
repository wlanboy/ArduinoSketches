# light-alarm

Lichtalarm für den Arduino Yún. Ein Taster schaltet die Überwachung scharf, ein zweiter schaltet sie aus. Der
Sketch löst Alarm aus, sobald am Lichtsensor helles Licht ankommt. Als hell gilt ein Lichtwert ab 100.

## Bedienung

| Zustand | Grüne LED (D5) | Rote LED (D6) |
|---|---|---|
| Alarm aus | aus | aus |
| wird scharf geschaltet (3 Sekunden) | blinkt | aus |
| Alarm scharf | leuchtet | aus |
| Alarm ausgelöst | aus | blinkt |

Nach dem Druck auf den Taster an D2 bleiben 3 Sekunden, um das Licht auszumachen. Ist es danach noch hell, löst
der Alarm sofort aus.

Fällt der Lichtwert unter 30, endet ein ausgelöster Alarm von selbst. Die Überwachung bleibt dabei scharf, und
das nächste helle Licht löst wieder Alarm aus. Der Taster an D3 oder `#` über die serielle Konsole schaltet
beides ganz aus. Nach dem Start des Arduino ist der Alarm aus.

## Verkabelung

| Bauteil | Arduino Yún |
|---|---|
| Taster „scharf“ | D2 und GND |
| Taster „aus“ | D3 und GND |
| Grove-Lichtsensor, Signal (gelbes Kabel) | A0 |
| Grove-Lichtsensor, VCC (rot) und GND (schwarz) | 5V und GND |
| Grüne LED, langes Bein über einen Widerstand (220 bis 470 Ohm) | D5 |
| Rote LED, langes Bein über einen Widerstand (220 bis 470 Ohm) | D6 |
| Beide LEDs, kurzes Bein | GND |

Bei einem Taster mit 4 Pins sind je zwei Pins dauerhaft verbunden. Schließt man zwei Pins an, die sich
diagonal gegenüberliegen, funktioniert der Taster in jeder Einbaulage. Ein Widerstand am Taster ist nicht
nötig, der Sketch schaltet den Pullup im Arduino ein.

D2 und D3 sind beim Yún auch die I2C-Leitungen SDA und SCL. I2C-Geräte lassen sich deshalb mit dieser
Verkabelung nicht zusätzlich anschließen.

## Serielle Konsole

Den seriellen Monitor auf 9600 Baud stellen. Das Zeichen `#` schaltet den Alarm um. Ist er aus, wird er nach
3 Sekunden scharf. Ist er scharf, ausgelöst oder in der Wartezeit, geht er sofort aus. Andere Zeichen und
Zeilenenden ignoriert der Sketch.

Jeden Wechsel und jeden Tastendruck meldet der Sketch sofort. Ein gehaltener Taster erscheint nur einmal, und
auch ein Druck ohne Wirkung wird gemeldet, zum Beispiel auf D2 bei scharfem Alarm. Ist der Alarm an, gibt der
Sketch außerdem einmal pro Sekunde den Zustand und den Lichtwert aus (Beispielwerte):

```
Taster D2 (an) gedrueckt
Alarm wird eingeschaltet
Alarm an
Alarm an, Licht: 11
ALARM durch Licht ausgeloest
ALARM durch Licht, Licht: 187
Licht ist aus, ALARM beendet
Alarm an
Alarm an, Licht: 12
Taster D3 (aus) gedrueckt
Alarm aus
```

Die Zeile mit `ALARM durch Licht` wiederholt sich, bis der Alarm endet.

## Anpassen

| Konstante | Bedeutung |
|---|---|
| `THRESHOLD` | Lichtwert, ab dem der Alarm auslöst. Voreingestellt ist 100, der Lichtwert reicht von 0 bis 1023. Ein kleinerer Wert macht den Alarm empfindlicher. |
| `DARK_THRESHOLD` | Lichtwert, unter dem ein ausgelöster Alarm endet. Voreingestellt ist 30. Er muss kleiner als `THRESHOLD` sein. |
| `ARM_DELAY_MS` | Zeit zwischen Tastendruck und scharfem Alarm |

Um `THRESHOLD` passend zu wählen, den Alarm einschalten und im seriellen Monitor den Lichtwert mit und ohne Licht
ablesen. Die Schwelle muss zwischen den beiden Werten liegen. `DARK_THRESHOLD` muss über dem Wert ohne Licht
liegen, sonst endet der Alarm nicht von selbst.

## Board

In der Arduino IDE das Board „Arduino Yún“ auswählen. Es gehört zum Paket „Arduino AVR Boards“. Zusätzliche
Bibliotheken braucht der Sketch nicht.
