# Arduino IDE unter Linux einrichten

Diese Anleitung beschreibt die Installation der Arduino IDE 2 unter Linux und die Boards und Bibliotheken, die
die Sketches in diesem Repository brauchen. Die Paketnamen gelten für Ubuntu ab 24.04.

Offizielle Dokumentation: <https://docs.arduino.cc/software/ide/#ide-v2>

## IDE installieren

1. Das AppImage für Linux (64 Bit) von <https://www.arduino.cc/en/software> herunterladen.

2. FUSE 2 installieren. Ohne diese Bibliothek startet das AppImage nicht.

   ```bash
   sudo apt install libfuse2t64
   ```

   Unter Ubuntu 22.04 heißt das Paket `libfuse2`.

3. Das AppImage unter einem festen Namen ablegen, ausführbar machen und starten:

   ```bash
   mkdir -p ~/Applications
   mv ~/Downloads/arduino-ide_*_Linux_64bit.AppImage ~/Applications/arduino-ide.AppImage
   chmod +x ~/Applications/arduino-ide.AppImage
   ~/Applications/arduino-ide.AppImage
   ```

### IDE beendet sich sofort (Ubuntu ab 24.04)

Erscheint im Terminal die Meldung `The SUID sandbox helper binary was found, but is not configured correctly`,
blockiert Ubuntu die Sandbox der IDE. Ein AppArmor-Profil gibt sie für dieses Programm frei:

```bash
sudo tee /etc/apparmor.d/arduino-ide > /dev/null <<PROFIL
abi <abi/4.0>,
include <tunables/global>

profile arduino-ide $HOME/Applications/arduino-ide.AppImage flags=(unconfined) {
  userns,
  include if exists <local/arduino-ide>
}
PROFIL
sudo apparmor_parser -r /etc/apparmor.d/arduino-ide
```

Das Profil gilt nur für genau diesen Pfad. Wer das AppImage verschiebt oder umbenennt, muss den Pfad im Profil
anpassen und den letzten Befehl wiederholen. Arduino rät davon ab, die IDE stattdessen mit `--no-sandbox` zu
starten.

### Zugriff auf den USB-Port

Zum Hochladen braucht der eigene Benutzer Zugriff auf `/dev/ttyACM0` oder `/dev/ttyUSB0`. Diese Geräte gehören
unter Ubuntu und Debian der Gruppe `dialout`:

```bash
sudo usermod -aG dialout $USER
```

Die Änderung gilt erst nach dem Ab- und erneuten Anmelden.

## Sprache umstellen

Die Menünamen in dieser Anleitung entsprechen der deutschen Oberfläche. Umstellen lässt sie sich unter
*File > Preferences > Language*.

## Board installieren

Die Sketches sind überwiegend für den Arduino Uno geschrieben. Er gehört zum Paket „Arduino AVR Boards“ und
braucht keine zusätzliche Boardverwalter-URL.

1. *Werkzeuge > Board > Board-Verwaltung* öffnen.
2. Nach `Arduino AVR Boards` suchen und das Paket von Arduino installieren, falls es noch fehlt.
3. Den Arduino per USB anschließen.
4. Unter *Werkzeuge > Board > Arduino AVR Boards* den Eintrag *Arduino Uno* wählen.
5. Unter *Werkzeuge > Port* den Port des Arduino wählen, zum Beispiel `/dev/ttyACM0`.

### Boards von Seeed Studio

Boards von Seeed Studio, zum Beispiel Seeeduino, findet die Board-Verwaltung erst mit einer zusätzlichen URL.
Seeed verteilt die Pakete auf zwei Listen:

| Liste | Boards | URL |
|---|---|---|
| Aktuell | SAMD (z. B. XIAO M0, Wio Terminal), nRF52, i.MX RT | `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json` |
| Legacy | ältere Boards: Seeeduino AVR (z. B. V3, V4, Lotus, Nano), Stalker V3, Wio LTE, Wio Link, RePhone, LinkIt ONE | `https://raw.githubusercontent.com/Seeed-Studio/Seeed_Platform/master/package_legacy_seeeduino_boards_index.json` |

1. *Datei > Einstellungen* öffnen.
2. Unter *Zusätzliche Boardverwalter-URLs* die passende URL eintragen und mit *OK* bestätigen. Beide
   Listen lassen sich zusammen nutzen, jede URL steht dann in einer eigenen Zeile.
3. In der Board-Verwaltung nach `Seeed` suchen und das Paket für das eigene Board installieren.

## Bibliotheken installieren

*Werkzeuge > Bibliotheken verwalten* öffnen, den Namen aus der ersten Spalte suchen und die Bibliothek
installieren. Fragt die IDE nach Abhängigkeiten, *Alle installieren* wählen. Es reicht, die Bibliotheken für
die Sketches zu installieren, die man benutzen will.

| Name im Bibliotheksverwalter | Autor | Header | Sketches |
|---|---|---|---|
| CmdMessenger | Thijs Elenbaas | `CmdMessenger.h` | lcd_command, lcd_rom, rf_sender |
| LiquidCrystal I2C | Frank de Brabander | `LiquidCrystal_I2C.h` | lcd_command, rf_receiver, i2x-4lcd-button, lcd-4lines-serial-button, time-read |
| I2C_EEPROM | Rob Tillaart | `I2C_eeprom.h` | i2c_eeprom, lcd_rom |
| TimerOne | Stoyko Dimitrov u. a. | `TimerOne.h` | rtc-timer-lcd, time-read |
| Grove - LCD RGB Backlight | Seeed Studio | `rgb_lcd.h` | lcd_rom, rtc-timer-lcd |
| Grove - RTC DS1307 | Seeed Studio | `DS1307.h` | lcd-4lines-serial-button, rtc-timer-lcd, time-read |
| Grove 4-Digit Display | Seeed Studio | `TM1637.h` | rtc-timer-lcd |
| Grove Temperature And Humidity Sensor | Seeed Studio | `DHT.h` | waether-oled |
| Adafruit LED Backpack Library | Adafruit | `Adafruit_LEDBackpack.h` | game_of_life, led-matrix-duo |
| Adafruit GFX Library | Adafruit | `Adafruit_GFX.h` | led-matrix-duo |
| HT1632 | Adafruit | `Adafruit_HT1632.h` | led-matrix-duo |
| Adafruit BMP085 Library | Adafruit | `Adafruit_BMP085.h` | waether-oled |
| Adafruit Unified Sensor | Adafruit | `Adafruit_Sensor.h` | waether-oled |

`Wire.h` gehört zum Board-Paket. Clabber, 2buttons-3leds und empty brauchen keine zusätzlichen Bibliotheken.

### VirtualWire als ZIP einbinden

rf_receiver und rf_sender brauchen VirtualWire. Die Bibliothek fehlt im Bibliotheksverwalter und wird als
ZIP-Datei installiert:

1. [VirtualWire-1.27.zip](https://www.airspayce.com/mikem/arduino/VirtualWire/VirtualWire-1.27.zip)
   herunterladen und nicht entpacken.
2. *Sketch > Bibliothek einbinden > .ZIP-Bibliothek hinzufügen* öffnen und die Datei auswählen.

### Bibliotheken mit gleichem Header

Mehrere Bibliotheken liefern `DHT.h`, `TM1637.h` oder `DS1307.h`, haben aber unterschiedliche Funktionen. Die
Sketches brauchen die Versionen von Seeed Studio. Die „DHT sensor library“ von Adafruit führt bei waether-oled
zum Fehler `'class DHT' has no member named 'readTempAndHumidity'`. In diesem Fall die Adafruit-Bibliothek
entfernen und die von Seeed installieren.

## Installation prüfen

1. *Datei > Öffnen* wählen und [version18/empty/empty.ino](version18/empty/empty.ino) laden.
2. Mit *Sketch > Überprüfen/Kompilieren* testen, ob das Board-Paket funktioniert.
3. Mit *Sketch > Hochladen* testen, ob der Zugriff auf den USB-Port funktioniert.
4. Den gewünschten Sketch öffnen und ebenfalls kompilieren. Meldet die IDE `No such file or directory` für eine
   `.h`-Datei, fehlt die passende Bibliothek aus der Tabelle.

Der serielle Monitor (*Werkzeuge > Serieller Monitor*) muss auf 9600 Baud stehen.

Clabber kompiliert auch mit vollständiger Installation nicht, weil `prevButton` und `getcap()` im Code nicht
definiert sind.
