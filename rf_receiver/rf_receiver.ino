#include <string.h>
#include <VirtualWire.h>
int RF_RX_PIN = 2;

#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(0x27, 20, 4);

void setup() {
  Serial.begin(9600);

  lcd.init();
  lcd.backlight();
  lcd.clear();

  vw_set_rx_pin(RF_RX_PIN);  // Setup receive pin.
  vw_setup(2000); // Transmission speed in bits per second.
  vw_rx_start(); // Start the PLL receiver.
}

void loop()
{
  uint8_t buf[VW_MAX_MESSAGE_LEN + 1];
  uint8_t buflen = VW_MAX_MESSAGE_LEN;
  if (vw_get_message(buf, &buflen)) // non-blocking I/O
  {
    // Message with a good checksum received, the sender does not transmit the terminating null
    buf[buflen] = '\0';
    String str = (char*)buf;
    writeLCD(str);
  }
}

int line = 0;
const int LCD_COLS = 20;

void writeLCD(String message)
{
  // clear the line first, otherwise a shorter message leaves the end of the previous one visible
  lcd.setCursor(0, line);
  for (int i = 0; i < LCD_COLS; i++) {
    lcd.print(' ');
  }
  // longer messages would continue in another row of the display
  lcd.setCursor(0, line);
  lcd.print(message.substring(0, LCD_COLS));
  line++;
  if (line > 3) {
    line = 0;
  }
  Serial.println(message);
}
