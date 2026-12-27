# stopwatch: So funktioniert der Code

Der Sketch ist eine Stoppuhr mit zwei Tastern. Verkabelung und Bedienung beschreibt
[stopwatch.md](stopwatch.md).

## Überblick

Der Arduino zählt ab dem Einschalten die Millisekunden mit, `millis()` liefert diesen Zähler. Die Stoppuhr
merkt sich beim Start den Zählerstand. Die gemessene Zeit ist dann der aktuelle Zählerstand minus dem
Zählerstand beim Start. Damit die Uhr nach einem Stopp weiterzählen kann, hebt der Sketch die Zeit aus den
früheren Runden in einer eigenen Variablen auf.

## Variablen

| Variable | Bedeutung |
|---|---|
| `laeuft` | `true`, solange die Uhr läuft |
| `gestartet` | Wert von `millis()` beim letzten Start |
| `vorher` | Zeit aus früheren Runden bis zum letzten Stopp, in Millisekunden |
| `startVorher`, `zurueckVorher` | Zustand der Taster beim letzten Durchlauf |

`unsigned long` ist eine ganze Zahl ohne Vorzeichen mit 32 Bit. Sie reicht bis über 4 Milliarden, also für
knapp 50 Tage in Millisekunden. Ein normales `int` wäre schon nach 32 Sekunden voll.

## Taster abfragen

```cpp
bool gedrueckt(int pin) {
  return digitalRead(pin) == (TASTER_GEGEN_GND ? LOW : HIGH);
}
```

Die Funktion liefert `true`, wenn der Taster gedrückt ist. `a ? b : c` heißt: Ist `a` wahr, gilt `b`, sonst
`c`. Bei Grove-Tastern (`TASTER_GEGEN_GND` ist `false`) bedeutet `HIGH` gedrückt, bei Tastern gegen GND `LOW`.
Dieselbe Abfrage wählt in `setup()` zwischen `INPUT` und `INPUT_PULLUP`.

## Die gemessene Zeit

```cpp
unsigned long zeit() {
  if (laeuft) return vorher + (millis() - gestartet);
  return vorher;
}
```

Läuft die Uhr, kommt zur Zeit aus den früheren Runden die Zeit seit dem letzten Start dazu. Steht sie, bleibt
es bei `vorher`.

## Die Anzeige

`zeige()` teilt die Zeit in zwei Zahlen für die linke und die rechte Hälfte des Displays:

| Zeit | links | rechts |
|---|---|---|
| unter 100 000 ms | Sekunden (`ms / 1000`) | Hundertstel (`(ms / 10) % 100`) |
| ab 100 000 ms | Minuten (`ms / 60000`) | Sekunden (`(ms / 1000) % 60`) |

Der Arduino rechnet bei `/` mit ganzen Zahlen und schneidet den Rest ab. `%` liefert genau diesen Rest. Bei
12 345 ms ergibt `12345 / 1000` also 12 Sekunden und `(12345 / 10) % 100` ergibt 34 Hundertstel.

`anzeige.display(stelle, ziffer)` schreibt eine Ziffer an eine der vier Stellen, 0 ist ganz links.
`/ 10` liefert die Zehnerstelle, `% 10` die Einerstelle. `anzeige.point(POINT_ON)` schaltet den Doppelpunkt ein.

## loop()

```cpp
if (start && !startVorher) {
```

Der Sketch reagiert nur auf den Moment des Drückens. In diesem Moment ist der Taster gedrückt, beim letzten
Durchlauf war er es noch nicht. Hält jemand den Taster fest, zählt das nur einmal.

Beim Stoppen rechnet der Sketch die bisherige Zeit in `vorher` und setzt `laeuft` auf `false`. Beim Starten
merkt er sich `millis()` in `gestartet`. Der zweite Taster setzt `vorher` auf 0 und hält die Uhr an.

Am Ende jedes Durchlaufs aktualisiert der Sketch die Anzeige und wartet 20 ms. Die Pause entprellt die Taster.
Ein mechanischer Kontakt springt beim Drücken einige Millisekunden hin und her. Nach 20 ms ist das vorbei,
und ein Druck zählt nicht doppelt.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| `millis()` | Millisekunden seit dem Start des Arduino |
| `unsigned long` | ganze Zahl ohne Vorzeichen mit 32 Bit |
| `a ? b : c` | ergibt `b`, wenn `a` wahr ist, sonst `c` |
| `%` | Rest einer ganzzahligen Division |
| `INPUT_PULLUP` | Eingang mit eingeschaltetem Pull-up-Widerstand im Arduino |
| Entprellen | kurzes Warten, bis ein Taster nicht mehr zwischen an und aus schwankt |
