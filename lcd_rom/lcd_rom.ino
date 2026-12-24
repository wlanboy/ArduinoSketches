#include <Wire.h>
#include "rgb_lcd.h"
rgb_lcd lcd;
const int colorFull = 255;
const int colorZero = 0;
const int colorGrey = 100;
bool updatelcd = true;

#include <I2C_eeprom.h>
I2C_eeprom ee(0x50);
int eepromoffset = 61;

//DataTypes
typedef struct
{
  String one;
  String two;
}  server_type;

const int recordlen = 1;
server_type record[recordlen + 1];
int recordnumber = 0;
int line = 0;
int charnumber = 0;
int blocksize = 20;

#include <CmdMessenger.h>
CmdMessenger cmdMessenger = CmdMessenger(Serial);
enum
{
  kAcknowledge, // Command to acknowledge that cmd was received
  kError, // Command to report errors
  readstring,
  writestring,
  readromt,
  writeromt,
  result
};

//Read
//2,1,20;
//Write
//3,1,20,Hallo;
//3,2,20,1357911131517190;
//ROM
//4,1,20;
//4,2,20;
//5,1,20,:-);
//5,2,20,....................;
void attachCommandCallbacks()
{
  // Attach callback methods
  cmdMessenger.attach(OnUnknownCommand);
  cmdMessenger.attach(readstring, readstrings);
  cmdMessenger.attach(writestring, writestrings);
  cmdMessenger.attach(readromt, readroms);
  cmdMessenger.attach(writeromt, writeroms);
}

void OnUnknownCommand()
{
  Serial.println("unknown");
  cmdMessenger.sendCmd(kError, "Command without attached callback");
}
void OnArduinoReady()
{
  cmdMessenger.sendCmd(kAcknowledge, "Arduino ready");
}

//SETUP drivers
void setup() {
  lcd.begin(16, 2);
  //RED,GREEN,BLUE
  lcd.setRGB(colorZero, colorZero, colorFull);

  ee.begin();
  //ee.setBlock(0, 0, blocksize);

  Serial.begin(9600);
  // Adds newline to every command
  cmdMessenger.printLfCr();

  // Attach my application's user-defined callback methods
  attachCommandCallbacks();

  // Send the status to the PC that says the Arduino has booted
  cmdMessenger.sendCmd(kAcknowledge, "Arduino has started!");

  initfromrom();
}

// Timeout handling
long timeoutInterval = 3000; // 3 seconds
unsigned long previousMillis = 0;

// Returns if it has been more than interval (in ms) ago. Used for periodic actions
bool hasExpired(unsigned long &prevTime, unsigned long interval) {
  if (  millis() - prevTime > interval ) {
    prevTime = millis();
    return true;
  }
  else
    return false;
}

//MAIN LOOP
void loop() {

  //Look for Serial Data
  cmdMessenger.feedinSerialData();
  if (hasExpired(previousMillis, timeoutInterval)) // Toggle every 2 secs
  {
    timeout();
  }
}

void timeout()
{
  //update LCD
  if (updatelcd) {
    writeLCD();
  }
}

void printLine(uint8_t row, const String &text)
{
  lcd.setCursor(0, row);
  lcd.print(text);
  // overwrite leftovers of a previous, longer text
  for (int i = text.length(); i < 16; i++) {
    lcd.print(' ');
  }
}

void writeLCD()
{
  printLine(0, record[recordnumber].one);
  printLine(1, record[recordnumber].two);

  lcd.setRGB(colorGrey, colorGrey, colorGrey);
  updatelcd = false;
}

void readstrings()
{
  //RED,GREEN,BLUE
  lcd.setRGB(colorZero, colorZero, colorFull);
  line = cmdMessenger.readInt16Arg();
  charnumber = cmdMessenger.readInt16Arg();
  String returnString;

  switch (line) {
    case 1:
      returnString = record[recordnumber].one;
      break;
    case 2:
      returnString = record[recordnumber].two;
      break;
  }

  Serial.print("read ");
  Serial.print(line);
  Serial.print("\t");
  Serial.print(returnString);
  Serial.println();

  cmdMessenger.sendCmdStart(result);
  cmdMessenger.sendCmdArg(line);
  cmdMessenger.sendCmdEnd();
}

void writestrings()
{
  //RED,GREEN,BLUE
  lcd.setRGB(colorFull, colorZero, colorZero);

  line = cmdMessenger.readInt16Arg();
  charnumber = cmdMessenger.readInt16Arg();
  // a negative or huge length would break the buffer, so use the same limit as the EEPROM lines
  char charBuf[blocksize + 1];
  memset(charBuf, 0, sizeof(charBuf));
  cmdMessenger.copyStringArg(charBuf, constrain(charnumber, 0, blocksize) + 1);

  Serial.print("write ");
  Serial.print(line);
  Serial.print("\t");
  Serial.print(charBuf);
  Serial.println();

  switch (line) {
    case 1:
      record[recordnumber].one = charBuf;
      break;
    case 2:
      record[recordnumber].two = charBuf;
      break;
  }

  cmdMessenger.sendCmdStart(result);
  cmdMessenger.sendCmdArg(line);
  cmdMessenger.sendCmdEnd();

  updatelcd = true;
}

// only lines 1 and 2 have an EEPROM area
bool validLine(int line)
{
  if (line == 1 || line == 2) return true;
  cmdMessenger.sendCmd(kError, "Line must be 1 or 2");
  return false;
}

// EEPROM address of line 1 or 2
int romAddress(int line)
{
  return (line - 1) * (blocksize + 1) + eepromoffset;
}

void initfromrom() {
  char charBuf[blocksize + 1];
  ee.readBlock(romAddress(1), (uint8_t *) charBuf, blocksize);
  charBuf[blocksize] = '\0';
  record[recordnumber].one = charBuf;

  ee.readBlock(romAddress(2), (uint8_t *) charBuf, blocksize);
  charBuf[blocksize] = '\0';
  record[recordnumber].two = charBuf;

  updatelcd = true;
}

void readroms()
{
  //RED,GREEN,BLUE
  lcd.setRGB(colorZero, colorFull, colorZero);

  line = cmdMessenger.readInt16Arg();
  charnumber = cmdMessenger.readInt16Arg();
  char charBuf[blocksize + 1];

  if (!validLine(line)) return;
  ee.readBlock(romAddress(line), (uint8_t *) charBuf, blocksize);
  charBuf[blocksize] = '\0';

  Serial.print("read ");
  Serial.print(line);
  Serial.print("\t");
  Serial.print(charBuf);
  Serial.println();

  cmdMessenger.sendCmdStart(result);
  cmdMessenger.sendCmdArg(line);
  cmdMessenger.sendCmdEnd();
}

void writeroms()
{
  //RED,GREEN,BLUE
  lcd.setRGB(colorFull, colorZero, colorZero);

  line = cmdMessenger.readInt16Arg();
  charnumber = cmdMessenger.readInt16Arg();
  // any other line number would overwrite foreign EEPROM data
  if (!validLine(line)) return;
  // always blocksize bytes are written to the EEPROM, so the buffer must be at least that large
  char charBuf[blocksize + 1];
  memset(charBuf, 0, sizeof(charBuf));
  cmdMessenger.copyStringArg(charBuf, constrain(charnumber, 0, blocksize) + 1);

  Serial.print("write ");
  Serial.print(line);
  Serial.print("\t");
  Serial.print(charBuf);
  Serial.println();

  switch (line) {
    case 1:
      record[recordnumber].one = charBuf;
      break;
    case 2:
      record[recordnumber].two = charBuf;
      break;
  }

  ee.writeBlock(romAddress(line), (uint8_t *) charBuf, blocksize);

  cmdMessenger.sendCmdStart(result);
  cmdMessenger.sendCmdArg(line);
  cmdMessenger.sendCmdEnd();

  updatelcd = true;
}
