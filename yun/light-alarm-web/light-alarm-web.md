# light-alarm-web

Lichtalarm für den Arduino Yún mit eigenem WLAN-Hotspot und Webseite. Taster, LEDs und Alarm arbeiten wie bei
[light-alarm](../light-alarm/light-alarm.md). Zusätzlich lässt sich der Alarm mit dem Handy oder PC beobachten,
einschalten und ausschalten.

Im WLAN `Lichtalarm` ist die Webseite unter <http://192.168.240.1/arduino/alarm> erreichbar.

## Einrichten

1. Im Sketch `HOTSPOT_PASSWORD` ändern. Das voreingestellte Passwort steht öffentlich im Repository.
2. Den Sketch über das USB-Kabel hochladen. Beim ersten Start richtet er den Hotspot ein.
3. Warten, bis die LED an D13 auf dem Board leuchtet. Nach dem Einschalten dauert das etwa eine Minute, weil
   erst das Linux auf dem Yún startet. Taster und Alarm arbeiten in dieser Zeit noch nicht.
4. Mit dem WLAN `Lichtalarm` verbinden und <http://192.168.240.1/arduino/alarm> öffnen.
5. Der Browser fragt nach einer Anmeldung. Der Benutzer ist `root`, das Passwort ist das des Yún. Ab Werk
   lautet es `arduino`.

Der Hotspot hat keinen Internetzugang. Manche Handys wechseln deshalb zurück in ein anderes Netz. Dann dem Handy
bestätigen, dass es verbunden bleiben soll, oder die mobilen Daten kurz ausschalten.

Ein anderes WLAN lässt sich in der Weboberfläche des Yún eintragen, bleibt aber nicht erhalten. Der Sketch
stellt beim nächsten Start wieder auf den Hotspot um.

## Zurück ins eigene WLAN

Der Sketch ersetzt die bisherige WLAN-Einstellung des Yún. Um den Yún wieder mit einem anderen WLAN zu
verbinden, zuerst über USB einen anderen Sketch hochladen, zum Beispiel `light-alarm`. Danach das WLAN unter
<http://192.168.240.1> eintragen.

## Webseite

Die Webseite liegt unter <http://192.168.240.1/arduino/alarm>. Das Gerät muss dafür mit dem Hotspot des Yún
verbunden sein. Ohne `/arduino/alarm` öffnet sich die Weboberfläche des Yún.

Die Seite zeigt den Zustand und den Lichtwert und fragt beides laufend neu ab. Alle Adressen beginnen mit
`http://192.168.240.1`:

| Adresse | Wirkung |
|---|---|
| `/arduino/alarm` | zeigt die Webseite |
| `/arduino/alarm/an` | schaltet den Alarm nach 3 Sekunden scharf |
| `/arduino/alarm/aus` | schaltet den Alarm aus |
| `/arduino/alarm/status` | liefert Zustand und Lichtwert, zum Beispiel `{"state":"an","light":12}` |

`state` ist `aus`, `startet`, `an` oder `alarm`.

Während der Sketch eine Anfrage beantwortet, prüft er weder Licht noch Taster. Er holt das direkt danach nach.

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
das nächste helle Licht löst wieder Alarm aus. Der Taster an D3, `#` über die serielle Konsole oder die
Webseite schalten beides ganz aus. Nach dem Start des Arduino ist der Alarm aus.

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

Befehle und Meldungen sind dieselben wie bei [light-alarm](../light-alarm/light-alarm.md#serielle-konsole).
Hinzu kommen `Hotspot wird eingerichtet`, `Webseite bereit` und eine Zeile für jeden Knopfdruck auf der
Webseite, zum Beispiel `Webseite: Einschalten`.

## Anpassen

| Konstante | Bedeutung |
|---|---|
| `HOTSPOT_SSID` | Name des Hotspots, 1 bis 32 Zeichen. `Arduino` nicht verwenden, diesen Namen ändert der Yún beim Start selbst. |
| `HOTSPOT_PASSWORD` | Passwort des Hotspots, 8 bis 63 Zeichen. Es darf wie der Name kein `'` enthalten. |
| `THRESHOLD` | Lichtwert, ab dem der Alarm auslöst. Voreingestellt ist 100, der Lichtwert reicht von 0 bis 1023. Ein kleinerer Wert macht den Alarm empfindlicher. |
| `DARK_THRESHOLD` | Lichtwert, unter dem ein ausgelöster Alarm endet. Voreingestellt ist 30. Er muss kleiner als `THRESHOLD` sein. |
| `ARM_DELAY_MS` | Zeit zwischen Tastendruck und scharfem Alarm |

Um `THRESHOLD` passend zu wählen, den Alarm einschalten und im seriellen Monitor den Lichtwert mit und ohne Licht
ablesen. Die Schwelle muss zwischen den beiden Werten liegen. `DARK_THRESHOLD` muss über dem Wert ohne Licht
liegen, sonst endet der Alarm nicht von selbst.

## Fehlersuche

| Beobachtung | Ursache |
|---|---|
| LED an D13 bleibt länger als zwei Minuten aus | Der Sketch erreicht das Linux nicht. Den Yún ganz vom Strom trennen und neu starten. |
| Hotspot fehlt, obwohl D13 leuchtet | Den Yún einmal vom Strom trennen. Die Einstellungen sind gespeichert und gelten nach dem Start. |
| Browser meldet `Could not connect to YunServer` | Der Sketch ist noch nicht bereit. Warten, bis D13 leuchtet. |
| Webseite zeigt `Keine Verbindung` | Das Gerät ist nicht mehr im WLAN `Lichtalarm`, oder Linux wurde neu gestartet. Im zweiten Fall den Yún vom Strom trennen. |

## Board

In der Arduino IDE das Board „Arduino Yún“ auswählen und im Bibliotheksverwalter „Bridge“ von Arduino
installieren.
