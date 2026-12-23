#include "DHT.h"
#include <math.h>
#define DHTTYPE DHT11
#define DHTPIN 2
DHT dht(DHTPIN, DHTTYPE);

float temperature;
int B = 3975;                //B value of the thermistor
float resistance;
int analogtemp;

#include <Adafruit_Sensor.h>
#include <Adafruit_BMP085.h>
Adafruit_BMP085 bmp;

#include <Wire.h>
//#include <SeeedOLED.h>

void setup() {
  Serial.begin(9600);
  Wire.begin();
  //SeeedOled.init();
  //SeeedOled.clearDisplay();
  //SeeedOled.setNormalDisplay();
  //SeeedOled.setPageMode();

  dht.begin();
  bmp.begin();

}

void loop() {
  delay(3000);
  readValues();
}

void readValues() {
  float temp_hum_val[2] = {0};
  char bufferZeile1[40];
  char bufferZeile2[40];
  char bufferZeile3[40];
  // sprintf on AVR does not support %f, floats are converted with dtostrf
  char val1[10];
  char val2[10];

  Serial.println("DHT");
  dht.readTempAndHumidity(temp_hum_val);
  dtostrf(temp_hum_val[0], 1, 1, val1);
  dtostrf(temp_hum_val[1], 1, 1, val2);
  sprintf(bufferZeile1, "H: %s T: %s", val1, val2);
  Serial.println(bufferZeile1);

  Serial.println("Temp");
  analogtemp = analogRead(0);
  resistance = (float)(1023 - analogtemp) * 10000 / analogtemp;
  temperature = 1 / (log(resistance / 10000) / B + 1 / 298.15) - 273.15;
  dtostrf(temperature, 1, 1, val1);
  sprintf(bufferZeile2, "T: %s", val1);
  Serial.println(bufferZeile2);

  Serial.println("Bmp");
  dtostrf(bmp.readTemperature(), 1, 1, val1);
  dtostrf(bmp.readAltitude(), 1, 1, val2);
  sprintf(bufferZeile3, "T: %s, Pa: %ld, Alt: %s", val1, (long)bmp.readPressure(), val2);
  Serial.println(bufferZeile3);

  Serial.println();
  Serial.println();

  //SeeedOled.setTextXY(0, 0);
  //SeeedOled.putString(bufferZeile1);
  //SeeedOled.setTextXY(0, 2);
  //SeeedOled.putString(bufferZeile2);
  //SeeedOled.setTextXY(0, 3);
  //SeeedOled.putString(bufferZeile3);
}
