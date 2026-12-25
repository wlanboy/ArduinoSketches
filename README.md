# ArduinoSketches

Sammlung von Arduino-Sketches für verschiedene Sensoren, Displays und Funkmodule. Die meisten Sketches sind für
den Arduino Uno geschrieben, die Sketches unter `version18` und `grove` nutzen überwiegend Grove-Module.

Neben jeder `.ino`-Datei liegt eine `.md`-Datei mit gleichem Namen. Sie beschreibt das Programm und, soweit
bekannt, die Verkabelung. Die Datei `<Sketch>-Erklaerung.md` daneben erklärt Schritt für Schritt, wie der Code
funktioniert, auch für Leser ohne Programmiererfahrung.

## Arduino Web Editor

* https://create.arduino.cc/editor

## Inhalt

| Sketch | Beschreibung | Code | Erklärung |
|---|---|---|---|
| [Clabber](Clabber/Clabber.md) | Klatschschalter, der Klatscher über einen Geräuschsensor an A1 erkennt. | [.ino](Clabber/Clabber.ino) | [Code erklärt](Clabber/Clabber-Erklaerung.md) |
| [clock/display_scan](clock/display_scan/display_scan.md) | Sucht das 4-stellige 7-Segment-Display (TM1637) an D2 bis D9 und schaltet alle Segmente ein. | [.ino](clock/display_scan/display_scan.ino) | [Code erklärt](clock/display_scan/display_scan-Erklaerung.md) |
| [clock/i2c_scan](clock/i2c_scan/i2c_scan.md) | Listet die Adressen aller Bausteine am I2C-Bus seriell auf und meldet blockierte Leitungen. | [.ino](clock/i2c_scan/i2c_scan.ino) | [Code erklärt](clock/i2c_scan/i2c_scan-Erklaerung.md) |
| [clock/stopwatch](clock/stopwatch/stopwatch.md) | Stoppuhr für den Seeeduino Lotus mit 4-stelligem 7-Segment-Display (TM1637), ein Taster startet und stoppt, ein zweiter setzt zurück. | [.ino](clock/stopwatch/stopwatch.ino) | [Code erklärt](clock/stopwatch/stopwatch-Erklaerung.md) |
| [clock/time](clock/time/time.md) | Uhr für den Seeeduino Lotus mit RTC (DS1307) und 4-stelligem 7-Segment-Display (TM1637). | [.ino](clock/time/time.ino) | [Code erklärt](clock/time/time-Erklaerung.md) |
| [console/console-lcd-rgb-backlite](console/console-lcd-rgb-backlite/console-lcd-rgb-backlite.md) | Zeigt Texte vom PC auf einem Grove-RGB-LCD (16x2), die erste Ziffer (0-9) wählt die Farbe oder schaltet das Licht aus, `#` schaltet das Blinken um. | [.ino](console/console-lcd-rgb-backlite/console-lcd-rgb-backlite.ino) | [Code erklärt](console/console-lcd-rgb-backlite/console-lcd-rgb-backlite-Erklaerung.md) |
| [game_of_life](game_of_life/game_of_life/game_of_life.md) | Conways Game of Life auf einer 8x8-LED-Matrix (Adafruit LED Backpack). | [.ino](game_of_life/game_of_life/game_of_life.ino) | [Code erklärt](game_of_life/game_of_life/game_of_life-Erklaerung.md) |
| [games/lcd-tamagotchi](games/lcd-tamagotchi/lcd-tamagotchi.md) | Haustier auf einem I2C-LCD (20x4), das über einen Taster gefüttert, bespielt und schlafen gelegt wird, mit LED, Buzzer und Spielstand im EEPROM. | [.ino](games/lcd-tamagotchi/lcd-tamagotchi.ino) | [Code erklärt](games/lcd-tamagotchi/lcd-tamagotchi-Erklaerung.md) |
| [games/lucky-wheel](games/lucky-wheel/lucky-wheel.md) | Glücksrad auf einem Grove RGB LED Stick, ein Druck auf den Grove LED Button bremst das kreisende Licht, Klicken und Gewinnton über einen Buzzer. | [.ino](games/lucky-wheel/lucky-wheel.ino) | [Code erklärt](games/lucky-wheel/lucky-wheel-Erklaerung.md) |
| [games/matrix-dice](games/matrix-dice/matrix-dice.md) | Würfel, Münzwurf und Lotto auf einer 8x8-LED-Matrix mit Rollanimation, bedient über einen Taster, Verlauf und Statistik auf einem Grove-LCD mit RGB-Backlight. | [.ino](games/matrix-dice/matrix-dice.ino) | [Code erklärt](games/matrix-dice/matrix-dice-Erklaerung.md) |
| [games/reaction-duel](games/reaction-duel/reaction-duel.md) | Reaktionstest allein oder zu zweit mit Ampel-LEDs, Fehlstart-Erkennung und Bestzeit im EEPROM, Anzeige auf 7-Segment-Display (TM1637) und Grove-RGB-LCD. | [.ino](games/reaction-duel/reaction-duel.ino) | [Code erklärt](games/reaction-duel/reaction-duel-Erklaerung.md) |
| [grove/led-button](grove/led-button/led-button.md) | Der Grove LED Button schaltet bei jedem Druck seine eigene LED ein oder aus, mit Entprellen. | [.ino](grove/led-button/led-button.ino) | [Code erklärt](grove/led-button/led-button-Erklaerung.md) |
| [grove/rgb-stick-light](grove/rgb-stick-light/rgb-stick-light.md) | Ein Grove-Lichtsensor misst die Helligkeit, ein Grove RGB LED Stick zeigt sie als Balken von Blau nach Gelb. | [.ino](grove/rgb-stick-light/rgb-stick-light.ino) | [Code erklärt](grove/rgb-stick-light/rgb-stick-light-Erklaerung.md) |
| [grove/rgb-stick-rainbow](grove/rgb-stick-rainbow/rgb-stick-rainbow.md) | Die Farben des Regenbogens wandern über einen Grove RGB LED Stick (10 x WS2813). | [.ino](grove/rgb-stick-rainbow/rgb-stick-rainbow.ino) | [Code erklärt](grove/rgb-stick-rainbow/rgb-stick-rainbow-Erklaerung.md) |
| [grove/rgb-stick-sound](grove/rgb-stick-sound/rgb-stick-sound.md) | Ein Grove-Geräuschsensor misst die Lautstärke, ein Grove RGB LED Stick zeigt sie als Balken von Grün nach Rot. | [.ino](grove/rgb-stick-sound/rgb-stick-sound.ino) | [Code erklärt](grove/rgb-stick-sound/rgb-stick-sound-Erklaerung.md) |
| [i2c_eeprom](i2c_eeprom/i2c_eeprom.md) | Testet ein I2C-EEPROM: Größe ermitteln, Inhalt auslesen und die ersten 320 Bytes löschen. | [.ino](i2c_eeprom/i2c_eeprom.ino) | [Code erklärt](i2c_eeprom/i2c_eeprom-Erklaerung.md) |
| [i2c_eeprom_counter](i2c_eeprom_counter/i2c_eeprom_counter.md) | Zählt die Starts des Arduino in einem I2C-EEPROM und merkt sich einen Namen aus der seriellen Konsole über den Reset hinaus. | [.ino](i2c_eeprom_counter/i2c_eeprom_counter.ino) | [Code erklärt](i2c_eeprom_counter/i2c_eeprom_counter-Erklaerung.md) |
| [lcd_command](lcd_command/lcd_command.md) | Beschreibt ein I2C-LCD (20x4) über serielle Kommandos per CmdMessenger. | [.ino](lcd_command/lcd_command.ino) | [Code erklärt](lcd_command/lcd_command-Erklaerung.md) |
| [lcd_rom](lcd_rom/lcd_rom.md) | Grove-RGB-LCD, dessen zwei Zeilen per CmdMessenger gesetzt und in einem I2C-EEPROM gespeichert werden. | [.ino](lcd_rom/lcd_rom.ino) | [Code erklärt](lcd_rom/lcd_rom-Erklaerung.md) |
| [morse](morse/morse.md) | Morsezeichen in beide Richtungen: Text aus der seriellen Konsole als Piepen und Blinken ausgeben, per Taster getastete Zeichen als Klartext anzeigen. | [.ino](morse/morse.ino) | [Code erklärt](morse/morse-Erklaerung.md) |
| [radio/lcd-radio](radio/lcd-radio/lcd-radio.md) | FM-Radio (RDA5807) mit Taster, Drehregler und Steuerung über die serielle Konsole, Anzeige auf einem Grove-RGB-LCD. | [.ino](radio/lcd-radio/lcd-radio.ino) | [Code erklärt](radio/lcd-radio/lcd-radio-Erklaerung.md) |
| [random/rnd-lcd-otp-checker](random/rnd-lcd-otp-checker/rnd-lcd-otp-checker.md) | Erzeugt aus dem Rauschen offener Analogeingänge alle 60 Sekunden oder per Taster ein Einmalpasswort, zeigt es auf einem I2C-LCD (20x4) und prüft Eingaben über die serielle Konsole. | [.ino](random/rnd-lcd-otp-checker/rnd-lcd-otp-checker.ino) | [Code erklärt](random/rnd-lcd-otp-checker/rnd-lcd-otp-checker-Erklaerung.md) |
| [rf_receiver](rf_receiver/rf_receiver.md) | Empfängt Nachrichten über ein 433-MHz-Modul (VirtualWire) und zeigt sie auf einem I2C-LCD an. | [.ino](rf_receiver/rf_receiver.ino) | [Code erklärt](rf_receiver/rf_receiver-Erklaerung.md) |
| [rf_sender](rf_sender/rf_sender.md) | Sendet Texte vom PC über ein 433-MHz-Modul (VirtualWire), gesteuert per CmdMessenger. | [.ino](rf_sender/rf_sender.ino) | [Code erklärt](rf_sender/rf_sender-Erklaerung.md) |
| [umwelt](umwelt/umwelt.md) | Gibt Temperatur (Grove-Thermistor), Luftdruck (BMP180) und Luftfeuchtigkeit (DHT11) auf Befehl seriell aus und merkt sich auf Wunsch eine Messung. | [.ino](umwelt/umwelt.ino) | [Code erklärt](umwelt/umwelt-Erklaerung.md) |
| [version18/2buttons-3leds](version18/2buttons-3leds/2buttons-3leds.md) | Zwei Taster schalten zwischen einer roten, grünen und blauen LED weiter. | [.ino](version18/2buttons-3leds/2buttons-3leds.ino) | [Code erklärt](version18/2buttons-3leds/2buttons-3leds-Erklaerung.md) |
| [version18/empty](version18/empty/empty.md) | Leeres Grundgerüst (`setup`/`loop`) für neue Sketches. | [.ino](version18/empty/empty.ino) | [Code erklärt](version18/empty/empty-Erklaerung.md) |
| [version18/i2x-4lcd-button](version18/i2x-4lcd-button/i2x-4lcd-button.md) | Zählt Tastendrücke und zeigt Namen und Zählerstand auf einem I2C-LCD (20x4). | [.ino](version18/i2x-4lcd-button/i2x-4lcd-button.ino) | [Code erklärt](version18/i2x-4lcd-button/i2x-4lcd-button-Erklaerung.md) |
| [version18/lcd-4lines-serial-button](version18/lcd-4lines-serial-button/lcd-4lines-serial-button.md) | Zeigt serielle Texte und die Zeit einer RTC (DS1307) auf einem I2C-LCD (20x4), mit Taster für die Beleuchtung. | [.ino](version18/lcd-4lines-serial-button/lcd-4lines-serial-button.ino) | [Code erklärt](version18/lcd-4lines-serial-button/lcd-4lines-serial-button-Erklaerung.md) |
| [version18/led-matrix-duo](version18/led-matrix-duo/led-matrix-duo.md) | Text, Füllmuster und Laufschrift auf einer HT1632- und einer 8x8-LED-Matrix. | [.ino](version18/led-matrix-duo/led-matrix-duo.ino) | [Code erklärt](version18/led-matrix-duo/led-matrix-duo-Erklaerung.md) |
| [version18/rtc-timer-lcd](version18/rtc-timer-lcd/rtc-timer-lcd.md) | Uhr mit RTC (DS1307), 7-Segment-Display (TM1637) und RGB-LCD, getaktet über TimerOne. | [.ino](version18/rtc-timer-lcd/rtc-timer-lcd.ino) | [Code erklärt](version18/rtc-timer-lcd/rtc-timer-lcd-Erklaerung.md) |
| [version18/time-read](version18/time-read/time-read.md) | Liest Datum und Uhrzeit von einer RTC (DS1307) und zeigt sie auf einem I2C-LCD (20x4). | [.ino](version18/time-read/time-read.ino) | [Code erklärt](version18/time-read/time-read-Erklaerung.md) |
| [version18/waether-oled](version18/waether-oled/waether-oled.md) | Wetterstation mit DHT11, Thermistor und BMP085, Ausgabe seriell. Die OLED-Ausgabe ist auskommentiert. | [.ino](version18/waether-oled/waether-oled.ino) | [Code erklärt](version18/waether-oled/waether-oled-Erklaerung.md) |
| [yun/light-alarm](yun/light-alarm/light-alarm.md) | Lichtalarm für den Arduino Yún mit Grove-Lichtsensor, zwei Tastern zum Scharfschalten und Ausschalten und zwei Status-LEDs. | [.ino](yun/light-alarm/light-alarm.ino) | [Code erklärt](yun/light-alarm/light-alarm-Erklaerung.md) |
| [yun/light-alarm-web](yun/light-alarm-web/light-alarm-web.md) | Lichtalarm wie `light-alarm`, zusätzlich mit eigenem WLAN-Hotspot und einer Webseite zum Beobachten und Schalten. Aufruf im Hotspot: <http://192.168.240.1/arduino/alarm> | [.ino](yun/light-alarm-web/light-alarm-web.ino) | [Code erklärt](yun/light-alarm-web/light-alarm-web-Erklaerung.md) |
| [yun/light-alarm-mailbox](yun/light-alarm-mailbox/light-alarm-mailbox.md) | Lichtalarm wie `light-alarm-web`, zusätzlich lassen sich auf der Webseite bis zu 10 Nachrichten speichern und wieder abholen. | [.ino](yun/light-alarm-mailbox/light-alarm-mailbox.ino) | [Code erklärt](yun/light-alarm-mailbox/light-alarm-mailbox-Erklaerung.md) |

## Verkabelung allgemein

Viele Sketches nutzen I2C. Beim Arduino Uno liegt SDA auf A4 und SCL auf A5, neuere Uno-Boards führen beide
Leitungen zusätzlich neben AREF heraus. Mehrere I2C-Geräte hängen parallel an denselben zwei Leitungen und
unterscheiden sich über ihre Adresse.

| Gerät | I2C-Adresse |
|---|---|
| FM-Radio (RDA5807) | `0x10` |
| LCD mit I2C-Adapter (PCF8574) | `0x27` |
| Grove-RGB-LCD, Farbe (ab Version 5) | `0x30` |
| Grove-RGB-LCD, Text | `0x3E` |
| I2C-EEPROM (24LCxx) | `0x50` |
| Grove-RGB-LCD, Farbe (bis Version 4) | `0x62` |
| Echtzeituhr DS1307 | `0x68` |
| Adafruit LED Backpack 8x8 | `0x70` |
| Luftdrucksensor BMP085/BMP180 | `0x77` |

## Voraussetzungen

* [Arduino IDE](https://www.arduino.cc/en/Main/Software)

### Benötigte Bibliotheken

* [Bridge](https://github.com/arduino-libraries/Bridge): Verbindung zum Linux des Arduino Yún (light-alarm-web, light-alarm-mailbox)
* [CmdMessenger](https://github.com/thijse/Arduino-CmdMessenger): serielles Kommandoprotokoll (lcd_command, lcd_rom, rf_sender)
* [Grove_LCD_RGB_Backlight](https://github.com/Seeed-Studio/Grove_LCD_RGB_Backlight) (`rgb_lcd.h`): RGB-LCD von Grove (lcd_rom, rtc-timer-lcd, console-lcd-rgb-backlite, lcd-radio, reaction-duel, matrix-dice)
* [Grove_4Digital_Display](https://github.com/Seeed-Studio/Grove_4Digital_Display) (`TM1637.h`): 4-stelliges 7-Segment-Display (clock/time, clock/stopwatch, rtc-timer-lcd, reaction-duel)
* [RTC_DS1307](https://github.com/Seeed-Studio/RTC_DS1307) (`DS1307.h`): Echtzeituhr (clock/time, time-read, rtc-timer-lcd, lcd-4lines-serial-button)
* [I2C_EEPROM](https://github.com/RobTillaart/I2C_EEPROM): I2C-EEPROM-Zugriff (i2c_eeprom, i2c_eeprom_counter, lcd_rom)
* [LiquidCrystal_I2C](https://github.com/johnrickman/LiquidCrystal_I2C): I2C-LCD-Ansteuerung (lcd_command, rf_receiver, time-read, i2x-4lcd-button, lcd-4lines-serial-button, rnd-lcd-otp-checker, lcd-tamagotchi)
* [TimerOne](https://github.com/PaulStoffregen/TimerOne): Timer-Interrupts (rtc-timer-lcd, time-read)
* [VirtualWire](https://www.airspayce.com/mikem/arduino/VirtualWire/): 433-MHz-Funkübertragung (rf_receiver, rf_sender)
* [Adafruit LED Backpack](https://github.com/adafruit/Adafruit-LED-Backpack-Library) und [Adafruit GFX](https://github.com/adafruit/Adafruit-GFX-Library): LED-Matrix-Ansteuerung (game_of_life, led-matrix-duo, matrix-dice)
* [Adafruit NeoPixel](https://github.com/adafruit/Adafruit_NeoPixel): RGB-LED-Stick mit WS2813, Einstellung `NEO_GRB + NEO_KHZ800` (rgb-stick-rainbow, rgb-stick-light, rgb-stick-sound, lucky-wheel)
* [Adafruit HT1632](https://github.com/adafruit/HT1632): HT1632-LED-Matrix (led-matrix-duo)
* [Grove Temperature And Humidity Sensor](https://github.com/Seeed-Studio/Grove_Temperature_And_Humidity_Sensor) (`DHT.h`): DHT11 (waether-oled, umwelt)
* [Adafruit BMP085](https://github.com/adafruit/Adafruit-BMP085-Library) und [Adafruit Sensor](https://github.com/adafruit/Adafruit_Sensor): Luftdrucksensor BMP085 und BMP180 (waether-oled, umwelt)

Die Bibliotheken von Seeed (Grove) und andere Bibliotheken mit gleichem Header-Namen sind nicht
austauschbar. `TM1637.h` von avishorp und `DHT.h` von Adafruit haben eine andere API als die hier verwendeten
Seeed-Versionen.

## CI

GitHub Actions kompiliert bei jedem Pull Request die geänderten Sketches. Ändert sich die CI selbst, sind es
alle. Von Hand gestartet (*Actions > Sketches kompilieren > Run workflow*) kompiliert der Workflow die
angegebenen Ordner oder ohne Angabe alle Sketches. Lokal läuft dasselbe Skript [ci/compile.sh](ci/compile.sh):

```bash
ci/compile.sh                   # alle Sketches
ci/compile.sh clock/time        # nur dieser Ordner
ci/compile.sh --changed master  # nur Änderungen gegenüber master
```

Neue Sketches findet das Skript selbst. Sketches unter `clock` kompiliert es für den Seeeduino Lotus, Sketches
unter `yun` für den Arduino Yún und alle anderen für den Arduino Uno. Eine neue Bibliothek muss mit Version in
die Liste `LIBRARIES` im Skript.
Ablauf und Anpassungen beschreibt [ci/compile.md](ci/compile.md).

## Lizenz

Siehe [LICENSE](LICENSE).
