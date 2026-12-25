# lucky-wheel: So funktioniert der Code

Der Sketch spielt Glücksrad auf dem RGB-LED-Stick. Verkabelung und Bedienung beschreibt
[lucky-wheel.md](lucky-wheel.md). Wie der Stick und die Farbtöne funktionieren, erklärt
[rgb-stick-rainbow-Erklaerung.md](../../grove/rgb-stick-rainbow/rgb-stick-rainbow-Erklaerung.md).

## Überblick

Jeder Durchlauf von `loop()` bewegt das Licht um ein Feld weiter und wartet dann `pause` Millisekunden. Am
Anfang ist `pause` 40, das Rad dreht sich also schnell. Nach einem Tastendruck wird `pause` bei jedem Schritt
etwas größer, und das Rad dreht sich langsamer. Wird `pause` zu groß, ist das Spiel aus.

## Variablen

| Variable | Bedeutung |
|---|---|
| `feld` | Nummer der LED, auf der das Licht gerade steht, 0 bis 9 |
| `pause` | Wartezeit nach jedem Schritt in Millisekunden |
| `bremst` | `true`, sobald der Taster gedrückt wurde |

## Die Farbe eines Feldes

```cpp
uint32_t farbe(int nummer) {
  return stick.ColorHSV(nummer * (65536L / ANZAHL));
}
```

Die Funktion verteilt die 10 Felder gleichmäßig auf den Farbkreis. Feld 0 ist rot, die folgenden gehen über
Gelb, Grün und Blau bis Lila. `uint32_t` ist eine Zahl mit 32 Bit. Darin passen die drei Werte für Rot, Grün
und Blau zusammen, so liefert `ColorHSV()` sie.

`zeige()` schaltet alle LEDs aus und nur das aktuelle Feld in seiner Farbe ein.

## setup()

```cpp
randomSeed(analogRead(A0));
```

`random()` liefert Zahlen, die zufällig aussehen, aber nach jedem Start in derselben Folge kommen.
`randomSeed()` legt einen anderen Startpunkt fest. Am offenen Pin A0 misst `analogRead()` nur Rauschen, also
bei jedem Start einen etwas anderen Wert. Deshalb endet das Rad nach jedem Start anders.

## loop()

```cpp
digitalWrite(TASTER_LED, !bremst);

if (!bremst && digitalRead(TASTER) == LOW) {
  bremst = true;
}
```

Die LED im Taster leuchtet, solange `bremst` noch `false` ist. Ein Druck setzt `bremst` auf `true`. Weitere
Drücke ändern nichts mehr, bis das Rad steht.

```cpp
feld = (feld + 1) % ANZAHL;
zeige();
tone(SUMMER, 1500, 5);
delay(pause);
```

`%` ist der Rest einer Division. `(9 + 1) % 10` ergibt 0, nach dem letzten Feld kommt also wieder das erste.
`tone(SUMMER, 1500, 5)` spielt einen Ton mit 1500 Hertz für 5 Millisekunden, das klingt wie ein Klicken. Der
Sketch muss darauf nicht warten, der Ton läuft im Hintergrund.

## Bremsen und Gewinnen

```cpp
if (bremst) {
  pause = pause + 5 + random(15);
  if (pause > 400) {
    ...
  }
}
```

`random(15)` liefert eine Zahl von 0 bis 14. Jeder Schritt dauert also 5 bis 19 Millisekunden länger. Im
Schnitt wächst `pause` um 12 Millisekunden, von 40 bis über 400 sind das rund 30 Schritte.

Ist `pause` größer als 400, steht das Rad. Der Sketch meldet das Feld im seriellen Monitor. Er schreibt
`feld + 1`, weil Menschen ab 1 zählen und nicht ab 0. Dann spielt er einen tiefen Ton und lässt das Feld
sechsmal blinken: 200 ms alles aus, 200 ms das Feld an. Zum Schluss setzt er `pause` auf 40 und `bremst` auf
`false`, und das Rad dreht sich wieder schnell.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| `%` | Rest einer Division, `7 % 3` ergibt 1 |
| `random(n)` | Zufallszahl von 0 bis `n - 1` |
| `randomSeed()` | legt den Startpunkt der Zufallszahlen fest |
| `tone(pin, hertz, ms)` | spielt einen Ton, ohne dass der Sketch warten muss |
| `uint32_t` | ganze Zahl ohne Vorzeichen mit 32 Bit |
