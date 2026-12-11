/*  [RASPBERRY PI PICO IMPLEMENTATION]
	JOS REWRITTEN v2.0.0
	src/JOS_config.h
  Central User configuration file.
	Lighteral (2026)
*/
#ifndef JOS_CONFIG
#define JOS_CONFIG
#include <Arduino.h>
/* Section A: Pin Mapping */
#define UP_BUTTON        6
#define DOWN_BUTTON      7
#define SELECT_BUTTON    8
#define BACK_BUTTON      9
#define SD_CS_PIN        17
#define BUZZER           20
#define DHTPIN           21
/* Section B: System settings */
#define SPLASHSCREEN     false   // Display the Splash screen.
#define SPLASH_LENGTH_MS 2000   // Length of the Splash screen. Time in milliseconds
#define SCREEN_WIDTH     128    // Width of OLED display
#define SCREEN_HEIGHT    64     // Height of OLED display
#define SCREEN_ADDRESS   0x3C   // Address of OLED display
#define RTC_ADDRESS      0x68   // Address of RTC module
#define DHTTYPE          DHT11  // Type of DHT module
#define USE_RTC          false  // Read a DS3231/DS1307 RTC; false uses a software clock.
/* Section C: Useful stuff */
#define GAME             true  // Show the game in the menu.
#define DEVICE_NAME      "Mainstream" // Name of the device, shown on the About page.
/* Section D: Build metadata */
#define JOS_VERSION            "2.0.2"
#define JOS_EEPROM_FS_VERSION  "0.0.5"
#define JOS_BOARD_NAME         "Raspi Pico 1"
#define JOS_PROCESSOR          "RP2040"
#define JOS_OLED_RESET         -1
/* Section E: Application-defined */
constexpr unsigned long BALL_RATE          = 16;
constexpr unsigned long PADDLE_RATE        = 64;
constexpr uint8_t       PADDLE_HEIGHT      = 12;
constexpr uint8_t       SCORE_LIMIT        = 9;
constexpr uint8_t       PLAYER_X           = 115;
constexpr uint8_t       MCU_X              = 12;
constexpr uint8_t       MENU_ITEMS         = 6;
constexpr uint8_t       HEADER_HEIGHT      = 10; // Inverted title/clock bar.
constexpr unsigned long DHT_READ_INTERVAL  = 1000;
constexpr bool          BOOT_TUNE_ENABLED  = true; // Play a jingle during the splash.
constexpr uint8_t 			MENU_VISIBLE_ROWS  = 5;
constexpr uint8_t 			MENU_ROW_HEIGHT    = 10;
constexpr uint8_t 			MENU_FIRST_ROW     = HEADER_HEIGHT + 2;
constexpr uint8_t 			MENU_ROW_WIDTH     = 120;
constexpr uint8_t 			MENU_BAR_X         = 122;
constexpr uint8_t 			MENU_BAR_Y         = MENU_FIRST_ROW - 1;
constexpr uint8_t 			MENU_BAR_WIDTH     = 6;
constexpr uint8_t 			MENU_BAR_HEIGHT    = MENU_VISIBLE_ROWS * MENU_ROW_HEIGHT;
/* Section F: SD Card & Audio Player */
struct SDConfig {
  uint32_t sdSpeedMHz = 4;
  String logPath = "/logs/";
  String untitledEntry = "";
};
extern SDConfig sysConfig;
extern bool sdMounted;

enum AudioFormat { AUDIO_MP3, AUDIO_AAC, AUDIO_WAV };
void showSDStatus(const char* title, const char* line1, const char* line2 = nullptr, uint16_t waitMs = 1200);
void playAudioFile(const String& filePath, const char* fileName, AudioFormat fmt);

#endif
