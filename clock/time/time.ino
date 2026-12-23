#include "DS1307.h"
#include "TM1637.h"

#define CLK 2 // Grove-Port D2: CLK an D2, DIO an D3
#define DIO 3

// Uhr stellen: auf true setzen und hochladen, danach wieder auf false setzen und noch einmal hochladen.
// Bleibt der Wert auf true, stellt jeder Reset die Uhr auf die Zeit des Kompilierens zurück.
const bool settime = false;

// Datum und Uhrzeit des Kompilierens, z. B. "Dec 23 2026 21:04:00"
const char BUILD_STAMP[] = __DATE__ " " __TIME__;

DS1307 rtc;
TM1637 display(CLK, DIO);
uint8_t lastSecond = 255;

void setup() {
  Serial.begin(9600);
  Serial.println(F("Uhr startet"));
  rtc.begin();
  display.set(BRIGHT_TYPICAL);
  display.init();
  display.point(POINT_ON);

  if (settime) {
    setTimeFromBuild();
    Serial.println(F("RTC gestellt"));
  }

  updateClock(); // Aktuelle Uhrzeit sofort anzeigen und ausgeben
}

void loop() {
  delay(200);
  updateClock();
}

// Display und Serial bei jedem Sekundenwechsel aktualisieren
void updateClock() {
  rtc.getTime();
  if (!timeValid()) {
    Serial.println(F("Keine gueltige Zeit von der RTC"));
    int8_t dashes[] = {'-', '-', '-', '-'};
    display.display(dashes);
    lastSecond = 255;
    return;
  }

  if (rtc.second != lastSecond) {
    lastSecond = rtc.second;
    showTime();
    printTime();
  }
}

void showTime() {
  int8_t digits[] = {
    (int8_t)(rtc.hour / 10), (int8_t)(rtc.hour % 10),
    (int8_t)(rtc.minute / 10), (int8_t)(rtc.minute % 10)
  };
  display.display(digits);
}

void printTime() {
  char buffer[24];
  snprintf(buffer, sizeof(buffer), "%02u.%02u.%04u %02u:%02u:%02u",
           rtc.dayOfMonth, rtc.month, rtc.year + 2000, rtc.hour, rtc.minute, rtc.second);
  Serial.println(buffer);
}

void setTimeFromBuild() {
  const char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
  char monthName[4];
  int day, year, hour, minute, second;
  sscanf(BUILD_STAMP, "%3s %d %d %d:%d:%d", monthName, &day, &year, &hour, &minute, &second);
  int month = (strstr(months, monthName) - months) / 3 + 1;

  rtc.fillByYMD(year, month, day);
  rtc.fillByHMS(hour, minute, second);
  rtc.fillDayOfWeek(dayOfWeek(year, month, day));
  rtc.setTime();
}

// 1 = Montag ... 7 = Sonntag
uint8_t dayOfWeek(int year, int month, int day) {
  const uint8_t offsets[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
  if (month < 3) year--;
  uint8_t dow = (year + year / 4 - year / 100 + year / 400 + offsets[month - 1] + day) % 7;
  return dow == 0 ? SUN : dow;
}

// Antwortet die RTC nicht, liefert die Bibliothek unmögliche Werte wie Monat 165.
bool timeValid() {
  return rtc.hour < 24 && rtc.minute < 60 && rtc.second < 60
         && rtc.month >= 1 && rtc.month <= 12
         && rtc.dayOfMonth >= 1 && rtc.dayOfMonth <= 31;
}
