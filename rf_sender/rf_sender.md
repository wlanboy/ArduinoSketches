# rf_sender

Sender für Textnachrichten über ein 433-MHz-Funkmodul. Die Texte kommen per serieller Schnittstelle vom PC.
Das Gegenstück ist [rf_receiver](../rf_receiver/rf_receiver.md).

## Funktionsweise

Der Sketch nimmt Kommandos über CmdMessenger entgegen (9600 Baud) und sendet den Text mit VirtualWire bei
2000 Bit/s. Nach jedem Senden wartet er 400 ms und bestätigt mit Kommando `3`.

| Kommando | Bedeutung |
|---|---|
| `2,<länge>,<text>;` | Text senden. `<länge>` ist die Höchstzahl der Zeichen (1 bis 77). |

Beispiele aus dem Code:

```
2,5,Hello 433Mhz;
2,17,Simple RF Link;
```

Ist `<länge>` kleiner als der Text, sendet der Sketch nur den Anfang. Im ersten Beispiel kommt deshalb nur
„Hello“ an. Mehr als 77 Zeichen passen nicht in eine VirtualWire-Nachricht.

Die Funktion `timeout()` läuft alle fünf Sekunden, ihr Inhalt ist auskommentiert.

## Verkabelung

| Bauteil | Arduino Uno |
|---|---|
| 433-MHz-Sender DATA | D2 |
| 433-MHz-Sender VCC | 5V |
| 433-MHz-Sender GND | GND |

Ein Draht von etwa 17 cm Länge am Antennenanschluss des Senders verbessert die Reichweite.
