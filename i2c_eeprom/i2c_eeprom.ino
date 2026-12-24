#include <Wire.h>
#include <I2C_eeprom.h>

I2C_eeprom ee(0x50);

uint32_t totals = 0;

void setup() 
{
  Wire.begin(); // I2C_eeprom::begin() startet den Bus nicht selbst
  ee.begin();

  Serial.begin(9600);

  Serial.println("\nTEST: determine size");
  uint32_t size = ee.determineSize(); // Groesse in Bytes, 0 = unbekannt
  Serial.print("SIZE: ");
  Serial.print(size);
  Serial.println(" Bytes");

  int len= 320;

  dumpEEPROM(0,len);
  cleanEEPROM(0,len);
  dumpEEPROM(0,len);

  Serial.println("\tDone.");
}

void loop() 
{
}

void dumpEEPROM(uint16_t addr, uint16_t length)
{
  Serial.println();
  // block of 10
  addr = addr / 10 * 10;
  length = (length + 9)/10 * 10;

  byte b = ee.readByte(addr); 
  for (int i = 0; i < length; i++) 
  {
    if (addr % 10 == 0)
    {
      Serial.println();
      Serial.print(addr);
      Serial.print(":\t");
    }
    Serial.print(b);
    b = ee.readByte(++addr); 
    Serial.print("  ");
  }
  Serial.println();
  Serial.println();
}

void cleanEEPROM(uint16_t addr, uint16_t length)
{
  Serial.println();
  Serial.println("Nulling EEPROM");
  // block of 10
  addr = addr / 10 * 10;
  length = (length + 9)/10 * 10;

  for (int i = 0; i < length; i++) 
  {
    if (addr % 10 == 0)
    {
    uint8_t data2[10] = {0,0,0,0,0,0,0,0,0,0};
    Serial.println("writing line: " + String(addr, DEC));
    ee.writeBlock(addr, (uint8_t *) &data2, 10);
    }
    addr++;
  }
  Serial.println();
}
