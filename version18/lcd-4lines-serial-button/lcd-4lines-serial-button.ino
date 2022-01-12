#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 20, 4);
uint8_t currentLine = 0;

const int buttonPin = 4;
static uint8_t lastBtnState = LOW;

bool bufferReady = false;
uint8_t bufferCounter = 0;
uint8_t lastbufferCounter = 0;
char stringbuffer[21];

void setup() {
  Serial.begin(9600);
  lcd.init();
  pinMode(buttonPin, INPUT);
}

void loop() {
  uint8_t state = digitalRead(buttonPin);

  if (bufferReady)
  {
    checkLCD();
    bufferReady = false;
  } else while (Serial.available())
    {
      char c = Serial.read();
      stringbuffer[bufferCounter++] = c;
      if ((c == '\n') || (c == '\r') || (bufferCounter == sizeof(stringbuffer) - 1))
      {
        Serial.println("String found");
        //stringbuffer[bufferCounter] = '\0';
        for (int i = bufferCounter - 1; i <= sizeof(stringbuffer); i++) {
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
      Serial.println("Button pressed!");
      currentLine++;
      checkLCD();
    }
  }
  delay(100);
}

void checkLCD() {
  lcd.backlight();

  //String readStringLine(buffer);
  //int len = readStringLine.length();
  lcd.setCursor(0, currentLine);
  Serial.println(currentLine);
  Serial.println(stringbuffer);
  if (currentLine > 4) {
    lcd.clear();
    currentLine = 0;
  }
  lcd.print(stringbuffer);
  currentLine++;
}
