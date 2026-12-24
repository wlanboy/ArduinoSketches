#define inPin A1
#define outPin LED_BUILTIN

uint8_t isOn = false;
uint8_t prevIsOn = false;
unsigned long sensorValue = 0;
unsigned char counter = 0;
unsigned long backgroundNoise = 0;
unsigned char claps = 0;
unsigned long clapAt = 0;     // Zeitpunkt des letzten Klatschers
unsigned long waitMs = 0;     // Wartezeit nach dem letzten Klatscher, 0 = keine

void setup()
{
  pinMode(inPin, INPUT);
  pinMode(outPin, OUTPUT);
  digitalWrite(outPin, LOW);
}

void loop()
{
  sensorValue += analogRead(inPin);
  counter++;
  if (counter > 125)
  {
    if (backgroundNoise > 0 && sensorValue > (backgroundNoise+1400))
    {
      claps++;
      clapAt = millis();
      if (claps == 2) waitMs = 1000; else waitMs = 4000;
    }
    if (sensorValue > backgroundNoise) backgroundNoise = sensorValue;
      else if (backgroundNoise > sensorValue && backgroundNoise >= 400) backgroundNoise -= 400;
    counter = 0;
    sensorValue = 0;
  }
  delayMicroseconds(250);

  if (waitMs > 0 && millis() - clapAt >= waitMs)
  {
    if (claps == 2)
    {
      isOn = !isOn;
      checkNewOn();
    }

    claps = 0;
    waitMs = 0;
  }
}

void checkNewOn()
{
  if (isOn != prevIsOn)
  {
    prevIsOn = isOn;
    digitalWrite(outPin, isOn ? HIGH : LOW);
    sensorValue = backgroundNoise = claps = counter = waitMs = 0;
    delay(2000);
  }
}
