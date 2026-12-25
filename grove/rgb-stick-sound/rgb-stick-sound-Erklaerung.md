# rgb-stick-sound: So funktioniert der Code

Der Sketch zeigt die Lautstärke als Balken auf dem RGB-LED-Stick. Verkabelung und Bibliothek beschreibt
[rgb-stick-sound.md](rgb-stick-sound.md). Wie der Stick und die Farbtöne funktionieren, erklärt
[rgb-stick-rainbow-Erklaerung.md](../rgb-stick-rainbow/rgb-stick-rainbow-Erklaerung.md) ausführlicher.

## Überblick

Ein Geräusch ist oft sehr kurz. Würde der Balken jeden Messwert direkt zeigen, wäre ein Klatschen nur für einen
Augenblick zu sehen. Der Sketch merkt sich deshalb die Höhe des Balkens in der Variablen `hoehe` und lässt sie
langsam sinken.

## Konstanten und Variablen

| Name | Bedeutung |
|---|---|
| `LAUT` | Messwert, ab dem der Balken voll ist (900) |
| `ABFALLEN` | Millisekunden, bis der Balken eine LED sinkt (80) |
| `GRUEN`, `ROT` | Farbtöne der untersten und der obersten LED |
| `hoehe` | wie viele LEDs gerade leuchten |
| `zuletzt` | Zeitpunkt der letzten Änderung von `hoehe` |

## Messen und umrechnen

```cpp
int pegel = analogRead(SENSOR);
int neu = map(constrain(pegel, 0, LAUT), 0, LAUT, 0, ANZAHL);
```

`analogRead()` liefert eine Zahl von 0 bis 1023. `constrain()` begrenzt sie auf 0 bis 900, größere Werte
werden zu 900. `map()` rechnet das in 0 bis 10 LEDs um. `neu` ist also die Höhe, die der Balken für diesen
Messwert hätte.

## Springen und sinken

```cpp
if (neu > hoehe) {
  hoehe = neu;
  zuletzt = millis();
} else if (neu < hoehe && millis() - zuletzt > ABFALLEN) {
  hoehe = hoehe - 1;
  zuletzt = millis();
}
```

Ist `neu` größer als die bisherige Höhe, springt der Balken sofort hoch. Ist `neu` kleiner, sinkt er um eine
LED, aber nur, wenn seit der letzten Änderung mehr als 80 ms vergangen sind. `millis()` liefert die
Millisekunden seit dem Start, die Differenz zu `zuletzt` ist also die vergangene Zeit. Bleibt es gleich laut,
ändert sich nichts.

Nach einem Klatschen von voller Höhe dauert es etwa 10 × 80 ms, also 0,8 Sekunden, bis der Balken wieder leer
ist.

## Anzeigen

```cpp
stick.clear();
for (int i = 0; i < hoehe; i++) {
  unsigned int farbton = map(i, 0, ANZAHL - 1, GRUEN, ROT);
  stick.setPixelColor(i, stick.ColorHSV(farbton));
}
stick.show();
```

Die Schleife schaltet die ersten `hoehe` LEDs ein. `map()` verteilt die Farbtöne von Grün (21845) bis Rot (0)
auf die 10 LEDs, die mittleren werden dabei gelb. `stick.show()` schickt das Ergebnis an den Stick.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| `constrain(x, a, b)` | begrenzt `x` auf den Bereich von `a` bis `b` |
| `map()` | rechnet eine Zahl von einem Bereich in einen anderen um |
| `millis()` | Millisekunden seit dem Start des Arduino |
| `else if` | wird nur geprüft, wenn die Bedingung davor nicht zutraf |
