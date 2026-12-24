#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "DS1307.h"

LiquidCrystal_I2C lcd(0x27, 20, 4);
uint8_t currentLine = 0;

const int buttonPin = 4;
static uint8_t lastBtnState = LOW;
bool clicked = false;

bool bufferReady = false;
uint8_t bufferCounter = 0;
uint8_t lastbufferCounter = 0;
char stringbuffer[21];

DS1307 clock;

void setup() {
  Serial.begin(9600);
  lcd.init();
  pinMode(buttonPin, INPUT);

  bool settime = false;
  clock.begin();
  if (settime) {
    clock.fillByYMD(2022, 1, 12);
    clock.fillByHMS(17, 12, 0);
    clock.fillDayOfWeek(WED);
    clock.setTime();//write time to the RTC chip
  }
}

void loop() {
  uint8_t state = digitalRead(buttonPin);

  if (bufferReady)
  {
    checkLCD();
    bufferReady = false;
  } else while (Serial.available() && !bufferReady)
    {
      char c = Serial.read();
      bool lineEnd = (c == '\n') || (c == '\r');
      if (lineEnd && bufferCounter == 0) continue; // empty line or second char of CR+LF
      if (!lineEnd) stringbuffer[bufferCounter++] = c;
      if (lineEnd || (bufferCounter == sizeof(stringbuffer) - 1))
      {
        Serial.println("String found");
        for (int i = bufferCounter; i < sizeof(stringbuffer) - 1; i++) {
          stringbuffer[i] = ' ';
        }
        stringbuffer[sizeof(stringbuffer) - 1] = '\0';

        lastbufferCounter = bufferCounter;
        bufferCounter = 0;
        bufferReady = true;
      }
    }

  if (state != lastBtnState) {
    lastBtnState = state;
    if (state == HIGH) {
      clicked = !clicked;
      Serial.println("Button pressed!");
      clearLCD();
    }
  }
  delay(100);
}

void checkLCD() {
  if (stringbuffer[0] == '#') {
    actionTime();
  }
  else if (stringbuffer[0] == '*') {
    actionDelete();
  }
  else if (stringbuffer[0] == '+') {
    actionLight();
  }
  else {
    writeToLCD(stringbuffer, true);
  }
}

void actionLight() {
  clicked = true;
  lcd.backlight();
}

void actionDelete() {
  currentLine = 0;
  clicked = false;
  lcd.clear();
  lcd.noBacklight();
}

void actionTime() {
  clock.getTime();

  unsigned char hour = clock.hour;
  unsigned char minute = clock.minute;
  unsigned char days = clock.dayOfMonth;
  unsigned char year = clock.year ;
  unsigned char month = clock.month;

  char datebuffer[16];
  sprintf(datebuffer, "%d.%d.%d", days, month, year);

  char timebuffer[16];
  sprintf(timebuffer, "%d:%d", hour, minute);

  writeToLCD(datebuffer, true);
  writeToLCD(timebuffer, true);
}

void writeToLCD(String text, bool withserial) {
  if (withserial) {
    Serial.println(text);
  }
  if (currentLine > 3) {
    lcd.clear();
    currentLine = 0;
  }
  lcd.setCursor(0, currentLine);
  lcd.print(text);
  currentLine++;
}

void clearLCD() {
  if (clicked) {
    actionLight();
  }
  else {
    actionDelete();
  }

}
