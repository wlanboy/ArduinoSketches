# time-read

Der Sketch liest Datum und Uhrzeit von einer RTC (DS1307) und zeigt sie auf einem 20x4-LCD (I2C, Adresse
`0x27`) an.

## Funktionsweise

TimerOne löst jede Sekunde einen Interrupt aus, danach liest der Sketch die RTC. Wechselt die Minute, schaltet
er die LCD-Beleuchtung ein und schreibt das Datum (`T.M.JJ`) in Zeile 1 und die Uhrzeit (`H:M`) in Zeile 2.
`serialdebug` steht auf `true`. Der Sketch gibt deshalb jede Sekunde „Event“ und die volle Zeit seriell mit
9600 Baud aus.

Zum Stellen der Uhr setzt man `settime` auf `true`, trägt Datum und Uhrzeit in `setup()` ein und lädt den
Sketch einmal hoch. Danach setzt man `settime` wieder auf `false`.

## Verkabelung

LCD und RTC hängen beide am I2C-Bus.

| Bauteil | Arduino Uno |
|---|---|
| LCD und RTC VCC | 5V |
| LCD und RTC GND | GND |
| LCD und RTC SDA | A4 (SDA) |
| LCD und RTC SCL | A5 (SCL) |
