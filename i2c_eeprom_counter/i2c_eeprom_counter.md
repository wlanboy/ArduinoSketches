# i2c_eeprom_counter

Ein externes I2C-EEPROM (z. B. 24LC256) an Adresse `0x50` zählt, wie oft der Arduino gestartet wurde, und
merkt sich einen Namen. Beides bleibt auch ohne Strom erhalten.

## Funktionsweise

Bei jedem Start liest der Sketch den Zähler aus dem EEPROM, erhöht ihn um eins und schreibt ihn zurück. Im
seriellen Monitor (9600 Baud) erscheint dann zum Beispiel „Das ist Start Nummer 3“. Jeder Druck auf den
Reset-Knopf und jedes Aus- und Einschalten zählt als Start.

Danach liest er den gespeicherten Namen und grüßt mit „Hallo Anna! Ich habe dich nicht vergessen.“ Ist noch
kein Name gespeichert, fragt er danach. Ein Text im seriellen Monitor, abgeschickt mit Enter, wird zum neuen
Namen. Der Sketch speichert höchstens 20 Zeichen und schneidet längere Namen ab. Umlaute belegen zwei
Zeichen.

| Adresse | Inhalt |
|---|---|
| 0 und 1 | Zähler, höherwertiges Byte zuerst. Nach 65535 beginnt er wieder bei 1 |
| 10 bis 30 | Name, ein Byte je Zeichen, dahinter eine 0 als Ende |

Ein neues EEPROM enthält überall 255, der Sketch beginnt dann bei Start Nummer 1. Der Sketch
[i2c_eeprom](../i2c_eeprom/i2c_eeprom.md) überschreibt die ersten 320 Bytes mit Nullen. Danach beginnt der
Zähler ebenfalls bei 1, und der Name ist gelöscht.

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

## Bibliothek

„I2C_EEPROM“ von Rob Tillaart.
