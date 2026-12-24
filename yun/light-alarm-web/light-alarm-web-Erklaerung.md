# light-alarm-web: So funktioniert der Code

Der Sketch erweitert den Lichtalarm um einen WLAN-Hotspot und eine Webseite. Die Zustände, die Lichtmessung und
die LEDs erklärt [light-alarm-Erklaerung.md](../light-alarm/light-alarm-Erklaerung.md). Hier geht es um die
neuen Teile. Einrichtung und Bedienung beschreibt [light-alarm-web.md](light-alarm-web.md).

## Zwei Rechner auf einem Board

Auf dem Yún sitzen zwei Prozessoren. Der kleine (ATmega32U4) führt den Sketch aus und bedient Taster, LEDs und
Sensor. Der größere läuft mit Linux und kümmert sich um WLAN und Webserver. Beide sind durch eine serielle
Leitung verbunden. Die Bibliothek „Bridge“ schickt darüber Befehle und Daten.

Der Weg eines Aufrufs:

1. Der Browser öffnet `http://192.168.240.1/arduino/alarm`.
2. Der Webserver unter Linux erkennt `/arduino/` und reicht den Rest der Adresse, hier `alarm`, weiter.
3. Der Sketch liest `alarm` und schickt die Webseite als Antwort.

## Start

```cpp
Bridge.begin();
setupHotspot();
server.listenOnLocalhost();
server.begin();
digitalWrite(LED_BUILTIN, HIGH);
```

`Bridge.begin()` wartet, bis Linux gestartet ist. `listenOnLocalhost()` legt fest, dass nur der Webserver auf
dem Yún selbst den Sketch ansprechen darf. Andere Geräte kommen damit nicht an der Anmeldung vorbei. Zum
Schluss leuchtet die LED auf dem Board.

## Hotspot einrichten

Linux speichert seine Einstellungen auf dem Yún in einem System namens `uci`. `setupHotspot()` geht die nötigen
Werte durch:

```cpp
changed |= setOption(F("wireless.@wifi-iface[0].mode"), "ap", false);
changed |= setOption(F("wireless.@wifi-iface[0].ssid"), HOTSPOT_SSID, false);
changed |= setOption(F("wireless.@wifi-iface[0].encryption"), "psk2", false);
```

`ap` steht für Access Point, also Hotspot. `psk2` bedeutet Verschlüsselung mit WPA2. Weitere Zeilen setzen das
Passwort, die feste Adresse 192.168.240.1 und den Dienst, der den verbundenen Geräten ihre Adressen gibt.

`setOption()` fragt zuerst den vorhandenen Wert ab und schreibt nur, wenn er abweicht. Das Ergebnis ist dann
`true`. `|=` merkt sich in `changed`, ob mindestens ein Wert geändert wurde. Nur in diesem Fall speichert der
Sketch und startet das Netzwerk neu. Beim nächsten Einschalten passt alles schon, und der Flash-Speicher wird
nicht unnötig beschrieben.

## Aufrufe beantworten

```cpp
BridgeClient client = server.accept();
if (!client) {
  return;
}
```

`handleWeb()` läuft in jedem Durchlauf von `loop()`. `accept()` fragt nach, ob ein Aufruf wartet. Ist keiner
da, geht es sofort weiter.

```cpp
char path[20];
size_t length = client.readBytesUntil('\r', path, sizeof(path) - 1);
path[length] = '\0';
```

Der Sketch liest höchstens 19 Zeichen in den Speicher `path`. Eine überlange Adresse kann ihn dadurch nicht
überfüllen. `'\0'` markiert das Ende des Texts. Danach vergleicht `strcmp_P()` den Text mit den vier bekannten
Adressen. Bei allen anderen antwortet der Sketch mit dem Fehler 404.

`arm()` und `disarm()` schalten den Alarm. Taster, serielle Konsole und Webseite rufen dieselben beiden
Funktionen auf und verhalten sich deshalb gleich.

## Text blockweise senden

```cpp
size_t size = min(left, sizeof(block));
memcpy_P(block, text, size);
client.write(block, size);
```

Die Webseite liegt mit `PROGMEM` im Programmspeicher, weil sie im Arbeitsspeicher zu viel Platz bräuchte.
`sendText()` kopiert jeweils bis zu 64 Zeichen heraus und sendet sie zusammen. `client.print()` würde bei
solchen Texten jedes Zeichen einzeln über die Bridge schicken und auf jede Bestätigung warten.

## Die Webseite

Die Seite besteht aus HTML für den Inhalt, CSS für das Aussehen und JavaScript für das Verhalten:

```js
function poll(){q('status',function(){setTimeout(poll,1000)})}
```

`q('status')` ruft `/arduino/alarm/status` ab und trägt die Antwort in die Seite ein. Eine Sekunde nach der
Antwort folgt die nächste Abfrage. So stauen sich keine Anfragen, auch wenn der Yún einmal langsam ist. Die
Knöpfe rufen `q('an')` und `q('aus')` auf.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| Bridge | Verbindung zwischen dem Arduino-Prozessor und Linux auf dem Yún |
| Hotspot, Access Point | WLAN, das der Yún selbst anbietet |
| `uci` | Verwaltung der Einstellungen im Linux des Yún |
| `PROGMEM` | legt Daten in den Programmspeicher statt in den knappen Arbeitsspeicher |
| JSON | Textformat für Daten, zum Beispiel `{"state":"an","light":12}` |
