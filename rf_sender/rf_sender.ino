#include <VirtualWire.h>

#include <CmdMessenger.h>
CmdMessenger cmdMessenger = CmdMessenger(Serial);
enum
{
  kAcknowledge, // Command to acknowledge that cmd was received
  kError, // Command to report errors
  writestring,
  result
};

//Write
//2,5,Hello 433Mhz;
//2,17,Simple RF Link;
void attachCommandCallbacks()
{
  // Attach callback methods
  cmdMessenger.attach(OnUnknownCommand);
  cmdMessenger.attach(writestring, writestrings);
}

void OnUnknownCommand()
{
  Serial.println("unknown");
  cmdMessenger.sendCmd(kError, "Command without attached callback");
}
void OnArduinoReady()
{
  cmdMessenger.sendCmd(kAcknowledge, "RF Link ready");
}

// Timeout handling
long timeoutInterval = 5000; // 5 seconds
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

int RF_TX_PIN = 2;

void setup() {
  Serial.begin(9600);
  delay(50);

  // Adds newline to every command
  cmdMessenger.printLfCr();

  // Attach my application's user-defined callback methods
  attachCommandCallbacks();

  // Send the status to the PC that says the Arduino has booted
  cmdMessenger.sendCmd(kAcknowledge, "Arduino has started!");

  vw_set_tx_pin(RF_TX_PIN); // Setup transmit pin
  vw_setup(2000); // Transmission speed in bits per second.
}

void loop() {
  cmdMessenger.feedinSerialData();
  if (hasExpired(previousMillis, timeoutInterval)) // Toggle every 5 secs
  {
    timeout();
  }

}

void timeout()
{
  //char charBuf[11] = "Hello World";
  //vw_send((uint8_t *)charBuf, strlen(charBuf));  // Send 'hello' every loop and wait 400ms.
  //delay(400);
}

void writestrings()
{
  int charnumber = cmdMessenger.readInt16Arg();
  // VirtualWire sends at most VW_MAX_PAYLOAD bytes; a negative or huge length would break the buffer
  charnumber = constrain(charnumber, 1, VW_MAX_PAYLOAD);
  char charBuf[charnumber + 1];
  cmdMessenger.copyStringArg(charBuf, sizeof(charBuf));

  Serial.print("write ");
  Serial.print("\t");
  Serial.print(charBuf);
  Serial.println();

  vw_send((uint8_t *)charBuf, strlen(charBuf));
  delay(400);

  cmdMessenger.sendCmdStart(result);
  cmdMessenger.sendCmdEnd();
}
