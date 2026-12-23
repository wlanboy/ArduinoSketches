# 2buttons-3leds

Zwei Taster schalten zwischen drei LEDs (rot, grün, blau) weiter.

## Funktionsweise

Der Sketch führt einen Zähler, der bei 4 startet. Taster 1 erhöht ihn, Taster 2 verringert ihn (nicht unter 0).
Nach jedem Druck entscheidet der Rest bei Division durch 4, welche LED leuchtet:

| Zähler % 4 | LED |
|---|---|
| 0 | grün |
| 1 | rot |
| 2 | blau |
| 3 | keine |

Vor dem ersten Tastendruck sind alle LEDs aus. Der Sketch fragt die Taster alle 100 ms ab und reagiert nur auf
den Wechsel von LOW nach HIGH.

Steht `buzzeron` im Code auf `true`, piept der Buzzer kurz, sobald die blaue LED angeht. Im Code steht
`buzzeron` auf `false`, der Buzzer ist also abgeschaltet.

## Verkabelung

| Bauteil | Arduino |
|---|---|
| LED rot (über Vorwiderstand, z. B. 220 Ω) | D2 |
| LED grün (über Vorwiderstand) | D3 |
| LED blau (über Vorwiderstand) | D4 |
| Buzzer | D5 |
| Taster 1 (hochzählen) | D6 |
| Taster 2 (runterzählen) | D7 |

Die Kathoden der LEDs und der Minuspol des Buzzers gehen an GND.

Die Tastereingänge sind ohne internen Pull-up konfiguriert und werten HIGH als gedrückt. Jeder Taster liegt
deshalb zwischen 5V und dem Pin, und ein Pull-down-Widerstand (z. B. 10 kΩ) zieht den Pin nach GND. Grove-
Button-Module liefern dieses Signal bereits.
