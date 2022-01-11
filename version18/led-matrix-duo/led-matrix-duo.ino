#include <Adafruit_HT1632.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_LEDBackpack.h>

#define HT_DATA 2
#define HT_WR   3
#define HT_CS   4
#define HT_CS2  5

static const uint8_t PROGMEM
  smile_bmp[] =
  { B00111100,
    B01000010,
    B10100101,
    B10000001,
    B10100101,
    B10011001,
    B01000010,
    B00111100 };

Adafruit_HT1632LEDMatrix matrix = Adafruit_HT1632LEDMatrix(HT_DATA, HT_WR, HT_CS);
Adafruit_8x8matrix matrix8 = Adafruit_8x8matrix();

void setup() {
  Serial.begin(9600);
  matrix.begin(ADA_HT1632_COMMON_16NMOS);
  matrix.fillScreen();
  delay(500);
  matrix.clearScreen();
  matrix.setTextWrap(false);

  matrix8.begin(0x70);
}

void loop() {
  big();
  small();
}

void big() {

    matrix.setRotation(0);
    matrix.clearScreen();
    matrix.setTextWrap(true);
    matrix.setCursor(0, 0);
    matrix.print("JAKOB");
    matrix.writeScreen();
    delay(3000);

    matrix.clearScreen();
    matrix.setTextWrap(true);
    matrix.setCursor(0, 0);
    matrix.print("ANTON");
    matrix.writeScreen();
    delay(3000);
  
    for(uint8_t i=0; i<1; i++) {
    matrix.setRotation(i);
    matrix.clearScreen();

    for (uint8_t y=0; y<matrix.height(); y++) {
      for (uint8_t x=0; x< matrix.width(); x++) {
        matrix.setPixel(x, y);
        matrix.writeScreen();
      }
    }

    for (uint8_t y=0; y<matrix.height(); y++) {
      for (uint8_t x=0; x< matrix.width(); x++) {
        matrix.clrPixel(x, y);
        matrix.writeScreen();
      }
    }
  }
}

void small() {
  matrix8.clear();
  matrix8.drawBitmap(0, 0, smile_bmp, 8, 8, LED_ON);
  matrix8.writeDisplay();
  delay(2000);

  matrix8.clear();      // clear display

  matrix8.setTextSize(1);
  matrix8.setTextWrap(false);  // we dont want text to wrap so it scrolls nicely
  matrix8.setTextColor(LED_ON);
  for (int8_t x=0; x>=-72; x--) {
    matrix8.clear();
    matrix8.setCursor(x,0);
    matrix8.print("     JAKOB");
    matrix8.writeDisplay();
    delay(100);
  }

  delay(2000);
    
  //matrix8.setRotation(3);
  for (int8_t x=7; x>=-72; x--) {
    matrix8.clear();
    matrix8.setCursor(x,0);
    matrix8.print("     ANTON");
    matrix8.writeDisplay();
    delay(100);
  }
  matrix8.setRotation(0);

  matrix8.clear();
}
