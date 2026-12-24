# i2c_eeprom

Testprogramm für ein externes I2C-EEPROM (z. B. 24LC256) an Adresse `0x50`.

## Funktionsweise

Der Sketch läuft einmal in `setup()` durch und gibt alles über den seriellen Monitor (9600 Baud) aus:

1. Er ermittelt die Größe des EEPROMs und gibt sie in Bytes aus, beim 24LC256 also 32768. `0` heißt, dass
   der Sketch die Größe nicht bestimmen konnte, zum Beispiel weil kein EEPROM antwortet.
2. Er liest die ersten 320 Bytes und gibt sie in Zeilen zu je 10 Bytes aus.
3. Er überschreibt diese 320 Bytes mit Nullen, in Blöcken zu 10 Bytes.
4. Er liest den Bereich noch einmal aus, damit man das Ergebnis prüfen kann.

`loop()` ist leer.

**Achtung:** Der Sketch löscht die ersten 320 Bytes des EEPROMs.

## Verkabelung

| EEPROM (24LCxx, DIP-8) | Arduino Uno |
|---|---|
| A0, A1, A2 (Pin 1 bis 3) | GND (ergibt Adresse `0x50`) |
| GND (Pin 4) | GND |
| SDA (Pin 5) | A4 (SDA) |
| SCL (Pin 6) | A5 (SCL) |
| WP (Pin 7) | GND (Schreiben erlaubt) |
| VCC (Pin 8) | 5V |

SDA und SCL brauchen Pull-up-Widerstände nach 5V (z. B. 4,7 kΩ). Fertige EEPROM-Module haben diese meist
schon eingebaut.
