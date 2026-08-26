# ArduinoSketches

Sammlung von Arduino Sketches (überwiegend für Arduino Uno), gesammelt für verschiedene Sensoren, Displays und Funkmodule.

## Arduino Web Editor

* https://create.arduino.cc/editor

## Inhalt

| Sketch | Beschreibung |
|---|---|
| [Clabber](Clabber/Clabber.ino) | Clap-Detector: erkennt über einen Mikrofon-/Analogeingang Klatschgeräusche anhand von Hintergrundrauschen und Schwellwert. |
| [game_of_life](game_of_life/game_of_life/game_of_life.ino) | Conway's Game of Life auf einer 8x8-LED-Matrix (Adafruit LED Backpack). |
| [i2c_eeprom](i2c_eeprom/i2c_eeprom.ino) | Testet ein I2C-EEPROM (Größe ermitteln, Inhalt auslesen/löschen). |
| [lcd_command](lcd_command/lcd_command.ino) | Steuerung eines I2C-LCD (20x4) über serielle Kommandos via CmdMessenger (Lesen/Schreiben von Zeilen). |
| [lcd_rom](lcd_rom/lcd_rom.ino) | RGB-LCD (Grove) mit I2C-EEPROM zur persistenten Speicherung der letzten Nachrichten. |
| [rf_receiver](rf_receiver/rf_receiver.ino) | Empfängt Nachrichten über ein 433-MHz-RF-Modul (VirtualWire) und zeigt sie auf einem I2C-LCD an. |
| [rf_sender](rf_sender/rf_sender.ino) | Sendet Nachrichten über ein 433-MHz-RF-Modul (VirtualWire), gesteuert über serielle Kommandos via CmdMessenger. |
| [version18/2buttons-3leds](version18/2buttons-3leds/2buttons-3leds.ino) | Steuert eine RGB-LED und einen Buzzer über zwei Taster. |
| [version18/empty](version18/empty/empty.ino) | Leeres Grundgerüst (setup/loop) als Ausgangspunkt für neue Sketches. |
| [version18/i2x-4lcd-button](version18/i2x-4lcd-button/i2x-4lcd-button.ino) | Zählt Tasterdrücke und zeigt den Zählerstand auf einem I2C-LCD (20x4) an. |
| [version18/lcd-4lines-serial-button](version18/lcd-4lines-serial-button/lcd-4lines-serial-button.ino) | I2C-LCD (20x4) mit RTC (DS1307), das über seriellen Puffer und Taster befüllt/gescrollt wird. |
| [version18/led-matrix-duo](version18/led-matrix-duo/led-matrix-duo.ino) | Ansteuerung von HT1632- und 8x8-LED-Matrizen (Adafruit HT1632/GFX/LEDBackpack), inkl. Bitmap-Beispiel. |
| [version18/rtc-timer-lcd](version18/rtc-timer-lcd/rtc-timer-lcd.ino) | Uhrzeitanzeige mit RTC (DS1307) auf TM1637-7-Segment-Display und RGB-LCD, per TimerOne getaktet. |
| [version18/time-read](version18/time-read/time-read.ino) | Liest Datum/Uhrzeit von einer RTC (DS1307) und zeigt sie auf einem I2C-LCD (20x4) an. |
| [version18/waether-oled](version18/waether-oled/waether-oled.ino) | Wetterstation: liest Temperatur/Luftfeuchtigkeit (DHT11) sowie Druck/Temperatur (BMP085) aus. |

## Voraussetzungen

* [Arduino IDE](https://www.arduino.cc/en/Main/Software)

### Benötigte Bibliotheken

* [CmdMessenger](https://github.com/thijse/Arduino-CmdMessenger) – serielles Kommandoprotokoll (lcd_command, rf_sender)
* Grove_4Digital_Display-master – 4-stelliges 7-Segment-Display (Grove)
* Grove_LCD_RGB_Backlight-master (`rgb_lcd`) – RGB-LCD von Grove (lcd_rom, rtc-timer-lcd)
* [I2C_eeprom](https://github.com/RobTillaart/I2C_EEPROM) – I2C-EEPROM-Zugriff (i2c_eeprom, lcd_rom)
* [LiquidCrystal_I2C](https://github.com/johnrickman/LiquidCrystal_I2C) – I2C-LCD-Ansteuerung (lcd_command, rf_receiver, time-read, i2x-4lcd-button, lcd-4lines-serial-button)
* RTC_DS1307-master (`DS1307`) – Real-Time-Clock (time-read, rtc-timer-lcd, lcd-4lines-serial-button)
* [TimerOne](https://github.com/PaulStoffregen/TimerOne) – Timer-Interrupts (rtc-timer-lcd, time-read)
* [TM1637](https://github.com/avishorp/TM1637) – 7-Segment-Display-Ansteuerung (rtc-timer-lcd)
* [VirtualWire](https://www.airspayce.com/mikem/arduino/VirtualWire/) – 433-MHz-RF-Übertragung (rf_receiver, rf_sender)
* [Adafruit LED Backpack](https://github.com/adafruit/Adafruit-LED-Backpack-Library) / [Adafruit GFX](https://github.com/adafruit/Adafruit-GFX-Library) – LED-Matrix-Ansteuerung (game_of_life, led-matrix-duo)
* [Adafruit HT1632](https://github.com/adafruit/HT1632) – HT1632-LED-Matrix (led-matrix-duo)
* [DHT sensor library](https://github.com/adafruit/DHT-sensor-library) – Temperatur-/Luftfeuchtigkeitssensor DHT11 (waether-oled)
* [Adafruit BMP085](https://github.com/adafruit/Adafruit-BMP085-Library) / [Adafruit Sensor](https://github.com/adafruit/Adafruit_Sensor) – Luftdrucksensor BMP085 (waether-oled)

## Lizenz

Siehe [LICENSE](LICENSE).
