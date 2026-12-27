# rgb-stick-light: So funktioniert der Code

Der Sketch zeigt die Helligkeit als Balken auf dem RGB-LED-Stick. Verkabelung und Bibliothek beschreibt
[rgb-stick-light.md](rgb-stick-light.md). Wie der Stick und die Farbtöne funktionieren, erklärt
[rgb-stick-rainbow-Erklaerung.md](../rgb-stick-rainbow/rgb-stick-rainbow-Erklaerung.md) ausführlicher.

## Überblick

In jedem Durchlauf von `loop()` misst der Sketch das Licht, rechnet den Messwert in eine Zahl von LEDs um und
schaltet genau so viele LEDs ein.

## Konstanten

```cpp
const unsigned int BLAU = 43690;
const unsigned int GELB = 10922;
```

Die beiden Zahlen sind Farbtöne im Farbkreis von 0 bis 65535. Die erste LED bekommt Blau, die letzte Gelb, die
LEDs dazwischen die Farbtöne dazwischen.

## Messen

```cpp
int licht = analogRead(SENSOR);
```

`analogRead()` misst die Spannung am Pin A0 und liefert eine Zahl von 0 (0 Volt) bis 1023 (5 Volt). Der
Lichtsensor liefert mehr Spannung, je heller es ist.

## Umrechnen mit `map()`

```cpp
int leuchten = map(licht, 0, 1023, 0, ANZAHL);
```

`map()` rechnet eine Zahl von einem Bereich in einen anderen um. Hier wird aus 0 bis 1023 der Bereich 0 bis
10. Ein Messwert von 512 ergibt zum Beispiel 5. `map()` schneidet die Nachkommastellen ab, deshalb ergibt nur
der Höchstwert 1023 die volle 10.

## Anzeigen

```cpp
stick.clear();
for (int i = 0; i < leuchten; i++) {
  unsigned int farbton = map(i, 0, ANZAHL - 1, BLAU, GELB);
  stick.setPixelColor(i, stick.ColorHSV(farbton));
}
stick.show();
```

`stick.clear()` schaltet im Speicher alle LEDs aus. Die Schleife schaltet danach die ersten `leuchten` LEDs
wieder ein. Auch die Farbe berechnet `map()`. LED 0 bekommt `BLAU`, LED 9 bekommt `GELB`. Der Bereich darf
dabei rückwärts laufen, weil `BLAU` die größere Zahl ist. `stick.show()` schickt das Ergebnis an den Stick.

Weil jede LED immer dieselbe Farbe hat, sieht man schon an der Farbe der obersten LED, wie hell es ist.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| `analogRead()` | misst eine Spannung und liefert 0 bis 1023 |
| `map()` | rechnet eine Zahl von einem Bereich in einen anderen um |
| `stick.clear()` | setzt im Speicher alle LEDs auf aus |
| `stick.show()` | schickt die Farben aus dem Speicher an den Stick |
