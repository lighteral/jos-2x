/*  [RASPBERRY PI PICO IMPLEMENTATION]
	JOS REWRITTEN v2.0.2
	src/2.0.2-a.ino
	Lighteral (2026)
*/
#include <SD.h>
#include <SPI.h>
#include <DHT.h>
#include <Wire.h>
#include <math.h>
#include <wasm3.h>
#include <PWMAudio.h>
#include <Adafruit_GFX.h>
#include <BackgroundAudio.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_SSD1306.h>

#include "JOS_games.h"
#include "JOS_config.h"
#include "assets/Blocks.h"
#include "assets/Title_img.h"
#include "assets/Music_img.h"
#include "assets/Keyboard_Notes.h"
#include "assets/FreeSerifBoldItalic12pt7b.h"


// Global SD configuration instance
SDConfig sysConfig;
bool sdMounted = false;

// Hardware
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, JOS_OLED_RESET);
DHT dht(DHTPIN, DHTTYPE);

// Shared application state
uint8_t  hours   = 0;
uint8_t  minutes = 0;
uint8_t  seconds = 0;
uint8_t  date    = 0;
uint8_t  month   = 0;
uint16_t year    = 0;

void printPad2(uint8_t value) {if (value < 10) display.print('0'); display.print((int)value);}
uint8_t bcdToDec(uint8_t value) {return (uint8_t)(((value >> 4) * 10) + (value & 0x0F));}

void updateRTC() {
  static unsigned long lastUpdate = 0;
  const unsigned long now = millis();
  const unsigned long elapsed = now - lastUpdate;
  if (elapsed < 1000) return;

  uint32_t ticks = elapsed / 1000;
  lastUpdate += ticks * 1000UL;

  if (USE_RTC) {
    Wire.beginTransmission(RTC_ADDRESS);
    Wire.write((uint8_t)0x00);
    if (Wire.endTransmission() == 0 &&
        Wire.requestFrom((uint8_t)RTC_ADDRESS, (uint8_t)7) == 7) {
      seconds = bcdToDec((uint8_t)Wire.read() & 0x7F);
      minutes = bcdToDec((uint8_t)Wire.read() & 0x7F);

      const uint8_t rawHour = (uint8_t)Wire.read();
      if (rawHour & 0x40) {                       // 12-hour mode
        const uint8_t hour12 = bcdToDec(rawHour & 0x1F);
        hours = (rawHour & 0x20) ? (hour12 % 12) + 12 : (hour12 % 12);
      } else {                                    // 24-hour mode
        hours = bcdToDec(rawHour & 0x3F);
      }

      Wire.read();                                // day of week (unused)
      date  = bcdToDec((uint8_t)Wire.read() & 0x3F);
      month = bcdToDec((uint8_t)Wire.read() & 0x1F);
      year  = bcdToDec((uint8_t)Wire.read());     // 0-99, rendered as 20xx
      return;
    }
    // Fall through to the software clock if the RTC does not respond.
  }

  // Software clock fallback so the clock still advances without an RTC.
  ticks %= 86400UL;
  uint32_t total = (uint32_t)hours * 3600UL +
                   (uint32_t)minutes * 60UL +
                   (uint32_t)seconds + ticks;
  total %= 86400UL;
  hours   = (short)(total / 3600UL);
  total  %= 3600UL;
  minutes = (short)(total / 60UL);
  seconds = (short)(total % 60UL);
}

// Setup / main loop
void setup() {
  Wire.setSDA(4); // Physical Pin 6
  Wire.setSCL(5); // Physical Pin 7
  Wire.begin();
  Wire.setClock(400000); // Faster updates keep the games responsive.
  dht.begin();

  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    for (;;) delay(100);
  }
  display.clearDisplay();
  pinMode(UP_BUTTON, INPUT_PULLUP);
  pinMode(DOWN_BUTTON, INPUT_PULLUP);
  pinMode(SELECT_BUTTON, INPUT_PULLUP);
  pinMode(BACK_BUTTON, INPUT_PULLUP);
  pinMode(BUZZER, OUTPUT);
  if (SPLASHSCREEN) splash();
  initSD();
}

void loop() {
  MainHome();
}

void splash() {
  display.clearDisplay();
  display.drawBitmap(0, 0, Title_img, SCREEN_WIDTH, SCREEN_HEIGHT, 1);
  display.display();

  const unsigned long start = millis();
  if (BOOT_TUNE_ENABLED) bootTune();

  // Keep the splash visible for its full length even when the tune is short.
  const unsigned long elapsed = millis() - start;
  if (elapsed < SPLASH_LENGTH_MS) delay(SPLASH_LENGTH_MS - elapsed);

  display.clearDisplay();
  display.display();
}

void staticHeader(const char *title) {
  display.clearDisplay();
  display.fillRect(0, 0, SCREEN_WIDTH, HEADER_HEIGHT, 1);
  display.setTextColor(BLACK, WHITE);
  display.setTextSize(1);
  display.setFont(NULL);
  // Center the 8 px tall text inside the taller bar.
  const int textY = (HEADER_HEIGHT - 8) / 2;
  display.setCursor(1, textY);
  if (title != nullptr) display.print(title);
  display.setCursor(98, textY);
  printPad2((uint8_t)hours);
  display.print(':');
  printPad2((uint8_t)minutes);
  display.setTextColor(WHITE);
}
