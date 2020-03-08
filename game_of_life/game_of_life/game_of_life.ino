#include <Wire.h>
#include "Adafruit_LEDBackpack.h"

const int NUMROWS = 8;
const int NUMCOLS = 8;

const int RANDOMIZER_ANALOG_PIN = A0;
const int UNCONNECTED_ANALOG_PIN = A3;

Adafruit_8x8matrix matrix = Adafruit_8x8matrix();

boolean lifeBoard[NUMROWS][NUMCOLS] = {
  { 0, 0, 0, 0, 0, 0, 0, 0 },
  { 0, 0, 1, 1, 0, 0, 0, 0 },
  { 0, 1, 1, 0, 0, 0, 0, 0 },
  { 0, 0, 1, 0, 0, 0, 0, 0 },
  { 0, 0, 0, 0, 0, 0, 0, 0 },
  { 0, 0, 0, 0, 0, 0, 0, 0 },
  { 0, 0, 0, 0, 0, 0, 0, 0 },
  { 0, 0, 0, 0, 0, 0, 0, 0 }
};

boolean newlifeBoard[NUMROWS][NUMCOLS] = {
  { 0, 0, 0, 0, 0, 0, 0, 0 },
  { 0, 0, 0, 0, 0, 0, 0, 0 },
  { 0, 0, 0, 0, 0, 0, 0, 0 },
  { 0, 0, 0, 0, 0, 0, 0, 0 },
  { 0, 0, 0, 0, 0, 0, 0, 0 },
  { 0, 0, 0, 0, 0, 0, 0, 0 },
  { 0, 0, 0, 0, 0, 0, 0, 0 },
  { 0, 0, 0, 0, 0, 0, 0, 0 },
};

void setup() {
  Serial.begin(9600);
  matrix.begin(0x70);
  clearMatrix();
  setUpInitialBoard();
}

//Event loop
void loop() {
  long time = millis();

  do {
    writeMatrix();
  }
  while (millis() < time + 250);
  calculateNewLifeBoard();
}

void clearMatrix() {
  matrix.clear();
  matrix.writeDisplay();
}

void writeMatrix() {
  for (byte row = 0; row < NUMROWS; row++) {
    for (byte col = 0; col < NUMCOLS; col++) {
      if (lifeBoard[row][col]) {
        pulseLed(row, col);
      }
    }
  }
}

void setUpInitialBoard() {
  int seed = analogRead(UNCONNECTED_ANALOG_PIN);

  pinMode(RANDOMIZER_ANALOG_PIN, INPUT);
  int randomizerPinValue = analogRead(RANDOMIZER_ANALOG_PIN);
  if (randomizerPinValue > 900) {
    randomSeed(seed);
  } else if (randomizerPinValue > 300) {
    randomSeed(seed);
  }
  int numChanges = random(20, 100);
  for (int i = 0; i < numChanges; i++) {
    int row = random(0, NUMROWS);
    int col = random(0, NUMCOLS);
    lifeBoard[row][col] = !lifeBoard[row][col];
  }
}

byte countNeighbors(byte row, byte col) {
  byte count = 0;
  for (char rowDelta = -1; rowDelta <= 1; rowDelta++) {
    for (char colDelta = -1; colDelta <= 1; colDelta++) {
      // skip the center cell
      if (!(colDelta == 0 && rowDelta == 0)) {
        if (isCellAlive(rowDelta + row, colDelta + col)) {
          count++;
        }
      }
    }
  }
  return count;
}

boolean isCellAlive(char row, char col) {
  if (row < 0 || col < 0 || row >= NUMROWS || col >= NUMCOLS) {
    return false;
  }
  return (lifeBoard[row][col] == 1);
}

void calculateNewLifeBoard() {
  int countLife = 0;

  for (byte row = 0; row < NUMROWS; row++) {
    for (byte col = 0; col < NUMCOLS; col++) {
      byte numNeighbors = countNeighbors(row, col);

      if (lifeBoard[row][col] && numNeighbors < 2) {
        // Any live cell with fewer than two live neighbours dies, as if caused by under-population.
        newlifeBoard[row][col] = false;
      } else if (lifeBoard[row][col] && (numNeighbors == 2 || numNeighbors == 3)) {
        // Any live cell with two or three live neighbours lives on to the next generation.
        newlifeBoard[row][col] = true;
      } else if (lifeBoard[row][col] && numNeighbors > 3) {
        // Any live cell with more than three live neighbours dies, as if by overcrowding.
        newlifeBoard[row][col] = false;
      } else if (!lifeBoard[row][col] && numNeighbors == 3) {
        // Any dead cell with exactly three live neighbours becomes a live cell, as if by reproduction.
        newlifeBoard[row][col] = true;
      } else {
        // All other cells will remain off
        newlifeBoard[row][col] = false;
      }
      //Check Life
      if (newlifeBoard[row][col] == true) {
        countLife++;
      }
    }
  }

  if (countLife > 0)
    for (byte row = 0; row < NUMROWS; row++) {
      for (byte col = 0; col < NUMCOLS; col++) {
        lifeBoard[row][col] = newlifeBoard[row][col];
      }
    } else {
    setUpInitialBoard();
    delay(4000);
  }
}

void pulseLed(byte row, byte col) {
  setLedOn(row, col);
  delayMicroseconds(100000);
  setLedOff(row, col);
}

void setLedOn(byte row, byte col) {
  matrix.drawPixel(row, col, LED_ON);
  matrix.writeDisplay();
}
void setLedOff(byte row, byte col) {
  matrix.drawPixel(row, col, LED_OFF);
  matrix.writeDisplay();
}
