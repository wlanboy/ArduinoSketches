# light-alarm-mailbox

Lichtalarm für den Arduino Yún mit Hotspot und Webseite wie bei
[light-alarm-web](../light-alarm-web/light-alarm-web.md). Zusätzlich ist der Yún ein kleiner Briefkasten. Auf der
Webseite lassen sich Nachrichten speichern und später wieder abholen, auch von einem anderen Gerät aus.

Im WLAN `Lichtalarm` ist die Webseite unter <http://192.168.240.1/arduino/alarm> erreichbar.

Einrichtung, Anmeldung, Verkabelung, Bedienung und Fehlersuche sind dieselben wie bei
[light-alarm-web](../light-alarm-web/light-alarm-web.md). Auch hier vor dem Hochladen `HOTSPOT_PASSWORD` ändern.

## Nachrichten

* „Speichern“ legt die eingegebene Nachricht ab. Sie darf höchstens 50 Zeichen lang sein.
* „Abholen“ zeigt die älteste Nachricht an und löscht sie aus dem Speicher.
* „Gespeichert“ zeigt, wie viele Nachrichten gerade im Speicher liegen.

Der Speicher fasst 10 Nachrichten. Ist er voll, lehnt der Yún weitere Nachrichten ab, bis eine abgeholt wurde.

Die Nachrichten liegen im Arbeitsspeicher des Arduino. Ohne Strom, nach einem Reset und nach dem Hochladen eines
Sketches sind sie weg.

Umlaute und `ß` funktionieren. Zeichen außerhalb des Latin-1-Zeichensatzes, zum Beispiel Emojis und `€`,
speichert der Sketch als `?`. Typografische Anführungszeichen und Gedankenstriche ersetzt die Webseite durch
einfache.

## Serielle Konsole

Beide Vorgänge erscheinen auch im seriellen Monitor (9600 Baud):

```
Nachricht gespeichert: Hallo Welt
Nachricht abgeholt: Hallo Welt
```

Bei vollem Speicher meldet der Sketch `Speicher ist voll`. Die übrigen Meldungen und der Befehl `#` stehen bei
[light-alarm-web](../light-alarm-web/light-alarm-web.md#serielle-konsole).

## Adressen

Zu den Adressen von [light-alarm-web](../light-alarm-web/light-alarm-web.md#webseite) kommen zwei hinzu:

| Adresse | Wirkung |
|---|---|
| `/arduino/alarm/neu/48616C6C6F` | speichert eine Nachricht, hier `Hallo`. Jedes Zeichen steht als zwei Hexadezimalstellen in der Adresse. |
| `/arduino/alarm/abholen` | liefert die älteste Nachricht und löscht sie |

Der Yún antwortet mit dem Status 409, wenn der Speicher voll ist, mit 404, wenn keine Nachricht da ist, und mit
400, wenn die Nachricht ungültig oder zu lang ist. `/arduino/alarm/status` liefert zusätzlich die Anzahl der
Nachrichten, zum Beispiel `{"state":"an","light":12,"messages":3}`.

## Anpassen

Zusätzlich zu den Konstanten von [light-alarm-web](../light-alarm-web/light-alarm-web.md#anpassen) gibt es:

| Konstante | Bedeutung |
|---|---|
| `MESSAGE_COUNT` | Anzahl der Nachrichten, voreingestellt ist 10 |
| `MESSAGE_LENGTH` | Zeichen pro Nachricht, voreingestellt ist 50. Der Wert `maxlength` in der Webseite muss dazu passen. |

Der Puffer belegt 510 der 2560 Bytes Arbeitsspeicher. Vor größeren Werten auf die Speicherangabe der Arduino IDE
achten. Mindestens 700 Bytes sollten für lokale Variablen frei bleiben.

## Board

In der Arduino IDE das Board „Arduino Yún“ auswählen und im Bibliotheksverwalter „Bridge“ von Arduino
installieren.
