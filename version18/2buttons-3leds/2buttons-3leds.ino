const uint8_t buttonPin = 6;
const uint8_t buttonPin2 = 7;
const uint8_t buzzer = 5;

const uint8_t ledred = 2;
const uint8_t ledgreen = 3;
const uint8_t ledblue = 4;

static uint8_t lastBtnState = LOW;
static uint8_t lastBtnState2 = LOW;

bool red = false;
bool green = false;
bool blue = false;

uint8_t global = 4;
bool buzzeron = false;

void setup() {
  Serial.begin(9600);

  pinMode(buttonPin, INPUT);
  pinMode(buttonPin2, INPUT);

  pinMode(ledred, OUTPUT);
  pinMode(ledgreen, OUTPUT);
  pinMode(ledblue, OUTPUT);

  pinMode(buzzer, OUTPUT);
}

void loop() {
  uint8_t state = digitalRead(buttonPin);
  uint8_t state2 = digitalRead(buttonPin2);

  if (state != lastBtnState) {
    lastBtnState = state;
    if (state == HIGH) {
      global++;
      checkLED();
    }
  }
  if (state2 != lastBtnState2) {
    lastBtnState2 = state2;
    if (state2 == HIGH) {
      if (global > 0) {
        global--;
      }
      checkLED();
    }
  }
  delay(100);
}

void checkLED() {
  uint8_t mod = global % 4;
  if (mod == 0) {
    digitalWrite(ledgreen, HIGH);
  }
  else {
    digitalWrite(ledgreen, LOW);
  }

  if (mod == 1) {
    digitalWrite(ledred, HIGH);
  }
  else {
    digitalWrite(ledred, LOW);
  }

  if (mod == 2) {
    digitalWrite(ledblue, HIGH);

    if (buzzeron) {
      digitalWrite(buzzer, HIGH);
      delay(150);
      digitalWrite(buzzer, LOW);
    }
  }
  else {
    digitalWrite(ledblue, LOW);
  }
}
