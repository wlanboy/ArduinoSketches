#define ON 1
#define OFF 0
#include <TimerOne.h>
#include <Wire.h>
#include "TM1637.h"
#include "DS1307.h"
#include "rgb_lcd.h"

#define CLK 2//pins definitions for TM1637 and can be changed to other ports
#define DIO 3
TM1637 tm1637(CLK, DIO);
DS1307 clock;
rgb_lcd lcd;

int8_t TimeDisp[] = {0x00, 0x00, 0x00, 0x00};
unsigned char ClockPoint = 1;
volatile unsigned char Update = OFF;
unsigned char halfsecond = 0;
unsigned char second;
unsigned char minute = 0;
unsigned char lastminutes = 100;
unsigned char hour = 12;
unsigned char days;
unsigned char month;
unsigned char year;
bool settime = false;
bool serialdebug = false;

const int colorR = 0;
const int colorG = 0;
const int colorB = 255;

void setup() {
  Serial.begin(9600);
  tm1637.set();
  tm1637.init();
  Timer1.initialize(1000000);
  Timer1.attachInterrupt(TimingISR);
  clock.begin();
  if (settime) {
    clock.fillByYMD(2022, 1, 8);
    clock.fillByHMS(7, 30, 0);
    clock.fillDayOfWeek(SAT);
    clock.setTime();//write time to the RTC chip
  }

  lcd.begin(16, 2);
  lcd.setRGB(colorR, colorG, colorB);
}

void loop() {
  if (Update == ON)
  {
    TimeUpdate();
  }
}

void TimingISR()
{
  Update = ON;
  if (serialdebug) {
    Serial.println("Event");
  }
}

void TimeUpdate(void)
{
  clock.getTime();
  if (serialdebug) {
    Serial.print(clock.hour, DEC);
    Serial.print(":");
    Serial.print(clock.minute, DEC);
    Serial.print(":");
    Serial.print(clock.second, DEC);
    Serial.print("  ");
    Serial.print(clock.month, DEC);
    Serial.print("/");
    Serial.print(clock.dayOfMonth, DEC);
    Serial.print("/");
    Serial.print(clock.year + 2000, DEC);
    Serial.println("");
  }
  hour = clock.hour;
  minute = clock.minute;
  days = clock.dayOfMonth;
  year = clock.year ;
  month = clock.month;
  ClockPoint = (~ClockPoint) & 0x01;

  if (ClockPoint)tm1637.point(POINT_ON);
  else tm1637.point(POINT_OFF);
  TimeDisp[0] = hour / 10;
  TimeDisp[1] = hour % 10;
  TimeDisp[2] = minute / 10;
  TimeDisp[3] = minute % 10;
  Update = OFF;
  tm1637.display(TimeDisp);

  if (lastminutes != minute) {
    lcd.clear(); // Reste laengerer alter Texte entfernen
    lcd.setCursor(0, 0);
    char buffer[16];
    sprintf(buffer, "%d.%d.%d", days, month, year);
    Serial.println(buffer);
    lcd.print(buffer);
    lcd.setCursor(0, 1);
    char buffer2[16];
    sprintf(buffer2, "%d:%d", hour, minute);
    Serial.println(buffer2);
    lcd.print(buffer2);
    lastminutes = minute;
  }
}
