# rnd-lcd-otp-checker

Erzeugt aus dem Rauschen offener Analogeingänge ein Einmalpasswort mit 10 Zeichen und zeigt es auf einem
20x4-LCD (I2C, Adresse `0x27`). Nach 60 Sekunden oder per Taster kommt ein neues. Über die serielle Konsole
lässt sich prüfen, ob ein Passwort stimmt.

## Anzeige

```
OTP Generator
K7WMX2RPAF
Restzeit: 42 s
Token: 9HTB4ZKWEN
```

Der Token ist ein zweiter Zufallswert mit 10 Zeichen. Er wechselt immer zusammen mit dem Passwort. Die
Konsole schickt ihn zurück, wenn das Passwort stimmt. Ein Druck auf den Taster startet auch die 60 Sekunden neu.

## Konsole

Im seriellen Monitor der Arduino IDE 9600 Baud und als Zeilenende *Neue Zeile* einstellen, dann das Passwort
eintippen und abschicken. Groß- und Kleinschreibung sowie Leerzeichen spielen keine Rolle.

| Antwort | Bedeutung |
|---|---|
| `Bereit, Passwort eingeben` | der Sketch ist gestartet |
| `OK 9HTB4ZKWEN` | das Passwort stimmt, dahinter steht der zugehörige Token. Beide sind damit verbraucht und werden sofort ersetzt |
| `Falsch oder abgelaufen` | das Passwort passt nicht zum aktuellen, dieses bleibt gültig |

Ein `#` schaltet die Hintergrundbeleuchtung aus, das nächste `#` schaltet sie wieder ein. Passwort und Restzeit
laufen dabei normal weiter.

Ein Programm auf dem PC kann den Token aus der `OK`-Zeile lesen. Der Sketch gibt das Passwort selbst nie seriell
aus. Beim Öffnen des Monitors startet der Uno neu und zeigt ein
neues Passwort.

## Funktionsweise

Der Sketch liest laufend A0 bis A3 und mischt die Messwerte samt Zeitpunkt (`micros()`) mit der
ChaCha20-Permutation in einen Pool von 64 Byte. Vor dem ersten Passwort sammelt er 512 Messrunden, das LCD zeigt
so lange nur die erste Zeile.

Das Passwort besteht aus Großbuchstaben und Ziffern ohne `I`, `O`, `0` und `1`, weil man sie leicht
verwechselt. Das sind 32 mögliche Zeichen, also höchstens 50 Bit pro Passwort.

Wie viel Zufall im Rauschen der Eingänge steckt, ist nicht gemessen. Für echte Zugänge ist der Generator deshalb
nicht gedacht. Er ist auch kein TOTP, kein anderes Gerät kann das Passwort berechnen.

## Verkabelung

| Bauteil | Arduino Uno |
|---|---|
| Taster | D4 |
| LCD-I2C-Adapter VCC | 5V |
| LCD-I2C-Adapter GND | GND |
| LCD-I2C-Adapter SDA | A4 (SDA) |
| LCD-I2C-Adapter SCL | A5 (SCL) |
| Rauschquelle | A0, A1, A2 und A3 offen lassen |

A4 taugt beim Uno nicht als Rauschquelle, weil dort die Datenleitung des LCD liegt.

Der Tastereingang hat keinen internen Pull-up und wertet HIGH als gedrückt. Der Taster liegt deshalb zwischen
5V und D4, ein Pull-down-Widerstand (z. B. 10 kΩ) zieht D4 nach GND. Ein Grove-Button-Modul liefert dieses
Signal bereits.
