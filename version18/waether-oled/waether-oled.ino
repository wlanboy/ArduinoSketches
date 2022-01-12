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



  Serial.println("DHT");
  dht.readTempAndHumidity(temp_hum_val);
  sprintf(bufferZeile1, "H: %d T: %d", temp_hum_val[0], temp_hum_val[1]);
  Serial.println(bufferZeile1);

  Serial.println("Temp");
  analogtemp = analogRead(0);
  resistance = (float)(1023 - analogtemp) * 10000 / analogtemp;
  temperature = 1 / (log(resistance / 10000) / B + 1 / 298.15) - 273.15;
  sprintf(bufferZeile2, "T: %d", temperature);
  Serial.println(bufferZeile2);

  Serial.println("Bmp");
  sprintf(bufferZeile3, "T: %d, Pa: %d, Alt: %d", bmp.readTemperature(), bmp.readPressure(), bmp.readAltitude());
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
