#define ON 1
#define OFF 0
#include <TimerOne.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "DS1307.h"

LiquidCrystal_I2C lcd(0x27, 20, 4);
uint8_t currentLine = 0;

DS1307 clock;

unsigned char Update;
unsigned char second;
unsigned char minute = 0;
unsigned char lastminutes = 100;
unsigned char hour = 12;
unsigned char days;
unsigned char month;
unsigned char year;
bool settime = false;
bool serialdebug = true;

void setup() {
  Serial.begin(9600);
  Timer1.initialize(1000000);
  Timer1.attachInterrupt(TimingISR);
  clock.begin();
  if (settime) {
    clock.fillByYMD(2022, 1, 12);
    clock.fillByHMS(17, 12, 0);
    clock.fillDayOfWeek(WED);
    clock.setTime();//write time to the RTC chip
  }
  lcd.init();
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
    Serial.print(clock.dayOfMonth, DEC);
    Serial.print(".");
    Serial.print(clock.month, DEC);
    Serial.print(".");
    Serial.print(clock.year + 2000, DEC);
    Serial.println("");
  }
  hour = clock.hour;
  minute = clock.minute;
  days = clock.dayOfMonth;
  year = clock.year ;
  month = clock.month;

  Update = OFF;

  if (lastminutes != minute) {
    char buffer[16];
    sprintf(buffer, "%d.%d.%d", days, month, year);
    Serial.println(buffer);

    char buffer2[16];
    sprintf(buffer2, "%d:%d", hour, minute);
    Serial.println(buffer2);
    lastminutes = minute;

    lcd.backlight();
    writeToLCD(buffer);
    writeToLCD(buffer2);
  }
}

void writeToLCD(String text) {
  if (currentLine > 4) {
    lcd.clear();
    currentLine = 0;
  }
  lcd.setCursor(0, currentLine);
  lcd.print(text);
  currentLine++;
}
