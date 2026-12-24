#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 20, 4);
const int buttonPin = 4;
int counter = 0;
int global = 0;

static uint8_t lastBtnState = LOW;

void setup() {
  Serial.begin(9600);
  lcd.init();
  pinMode(buttonPin, INPUT);
}

void loop() {
  uint8_t state = digitalRead(buttonPin);

  if (state != lastBtnState) {
    lastBtnState = state;
    if (state == HIGH) {
      Serial.println("Button pressed!");
      counter++;
      global++;
      checkCounter();
    }
  }
  delay(100);
}

void checkCounter() {
  lcd.backlight();
  lcd.clear();

  if (counter == 1)
  {
    lcd.setCursor(0, 0);
  }
  else if (counter == 2)
  {
    lcd.setCursor(0, 0);
    lcd.print("JAKOB");

  }
  else if (counter == 3)
  {
    lcd.setCursor(0, 0);
    lcd.print("JAKOB");
  }
  else if (counter == 4)
  {
    lcd.setCursor(0, 1);
    lcd.print("ANTON");
  }
  else if (counter == 5)
  {
    lcd.setCursor(0, 2);
    lcd.print("PAPA");
  }
  else {
    counter = 0;
  }

  lcd.setCursor(0, 3);
  lcd.print(global);
}
