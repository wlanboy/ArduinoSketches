#include <Wire.h>
#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(0x27, 20, 4);

#include <CmdMessenger.h>
CmdMessenger cmdMessenger = CmdMessenger(Serial);
enum
{
  kAcknowledge, // Command to acknowledge that cmd was received
  kError, // Command to report errors
  readstring,
  writestring,
  result
};

//Read
//2,0,20;
//Write
//3,1,21,Hello World;
//3,2,21,github.com/wlanboy;
//3,3,21,.....................;
void attachCommandCallbacks()
{
  // Attach callback methods
  cmdMessenger.attach(OnUnknownCommand);
  cmdMessenger.attach(readstring, readstrings);
  cmdMessenger.attach(writestring, writestrings);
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

// Timeout handling
long timeoutInterval = 2000; // 2 seconds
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

void setup() {
  Serial.begin(9600);

  // Clean LCD
  lcd.init();
  lcd.backlight();
  lcd.clear();
  
  // Adds newline to every command
  cmdMessenger.printLfCr();

  // Attach my application's user-defined callback methods
  attachCommandCallbacks();

  // Send the status to the PC that says the Arduino has booted
  cmdMessenger.sendCmd(kAcknowledge, "Arduino has started!");
}

typedef struct
{
  String one;
  String two;
  String three;
  String four;
}  server_type;

const int recordlen = 1;
server_type record[recordlen + 1];
int recordnumber = 0;
int line = 0;
int charnumber = 0;

void loop() {
  cmdMessenger.feedinSerialData();
  if (hasExpired(previousMillis, timeoutInterval)) // Toggle every 2 secs
  {
    timeout();
  }
}

void timeout()
{
  writeLCD();
}

void printLine(uint8_t row, const String &text)
{
  lcd.setCursor(0, row);
  lcd.print(text);
  // overwrite leftovers of a previous, longer text
  for (int i = text.length(); i < 20; i++) {
    lcd.print(' ');
  }
}

void writeLCD()
{
  printLine(0, record[recordnumber].one);
  printLine(1, record[recordnumber].two);
  printLine(2, record[recordnumber].three);
  printLine(3, record[recordnumber].four);
}

void readstrings()
{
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
    case 3:
      returnString = record[recordnumber].three;
      break;
    case 4:
      returnString = record[recordnumber].four;
      break;
    default:
      returnString = record[recordnumber].one;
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
  line = cmdMessenger.readInt16Arg();
  charnumber = cmdMessenger.readInt16Arg();
  // buffer size comes from the PC: keep it between 1 and 21 (20 LCD chars plus terminator)
  charnumber = constrain(charnumber, 1, 21);
  char charBuf[charnumber + 1];
  cmdMessenger.copyStringArg(charBuf, charnumber);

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
    case 3:
      record[recordnumber].three = charBuf;
      break;
    case 4:
      record[recordnumber].four = charBuf;
      break;
  }

  cmdMessenger.sendCmdStart(result);
  cmdMessenger.sendCmdArg(line);
  cmdMessenger.sendCmdEnd();
}
