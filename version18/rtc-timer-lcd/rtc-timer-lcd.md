# rtc-timer-lcd

Eine Uhr mit RTC (DS1307), die die Uhrzeit auf einem 4-stelligen 7-Segment-Display (TM1637, Grove 4-Digit
Display) und Datum und Uhrzeit auf einem Grove-RGB-LCD (16x2) anzeigt.

## Funktionsweise

TimerOne löst jede Sekunde einen Interrupt aus. Danach liest der Sketch die RTC und schreibt Stunden und
Minuten auf das 7-Segment-Display. Der Doppelpunkt blinkt im Sekundentakt. Wechselt die Minute, schreibt der
Sketch das Datum (`T.M.JJ`) in Zeile 1 und die Uhrzeit (`H:M`) in Zeile 2 des LCD. Beides gibt er auch seriell
mit 9600 Baud aus. Die LCD-Beleuchtung ist blau.

Zum Stellen der Uhr setzt man `settime` auf `true`, trägt Datum und Uhrzeit in `setup()` ein und lädt den
Sketch einmal hoch. Danach setzt man `settime` wieder auf `false`. Mit `serialdebug = true` gibt der Sketch
jede Sekunde die volle Zeit seriell aus.

## Verkabelung

| Bauteil | Arduino Uno |
|---|---|
| TM1637 CLK | D2 |
| TM1637 DIO | D3 |
| TM1637 VCC | 5V |
| TM1637 GND | GND |
| RTC und RGB-LCD VCC | 5V |
| RTC und RGB-LCD GND | GND |
| RTC und RGB-LCD SDA | A4 (SDA) |
| RTC und RGB-LCD SCL | A5 (SCL) |

Mit einem Grove Base Shield kommt das 4-Digit Display an Port D2, RTC und LCD an die I2C-Ports.
