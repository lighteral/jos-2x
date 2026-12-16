# JOS 2.0.2
![Static Badge](https://img.shields.io/badge/-Raspberry_Pi_Pico-lightcyan?style=for-the-badge&logo=raspberrypi&logoColor=lightcyan&labelColor=darkcyan)
![Static Badge](https://img.shields.io/badge/C%2B%2B-lightcyan?style=for-the-badge&logo=cplusplus&logoColor=lightcyan&labelColor=darkcyan)

This is a GUI based operating system for the Raspberry Pi Pico made by an 8th grader.  
This operating system is based on the JOS 1x project (`github.com/literal-object-variable/jos`)

### Inbuilt Applications
**Utilities**
- Clock
- Calculator
- Music player (both inbuilt and from SD card)
- File manager
- Text viewer

**Games**
- Flappy bird clone
- Isometric Minecraft clone
- Noughts and Crosses (With AI)
- Side scrolling platformer
- Pong (same as 1x versions)

### Features
**Major Changes from Version 1.7**
- [x] Home screen
- [x] Menu with scrollbars
- [x] SD Card support
- [x] WASM3 binary execution off the SD card

**In Development**
- [ ] Fix RTC
- [ ] HTML, MD and RTF parser
- [ ] Wallpapers
- [ ] Light theme
- [ ] Preferences Application
- [ ] An IDE to develop applications for this operating system.
- [ ] A kernel
- [ ] Preemption

## Installation
### You will need:
- 4 Buttons
- 1 Breadboard
- 1 Raspberry Pi Pico
- 1 SSD1306 128x64 Monochrome OLED display
- 1 DHT11 (OPTIONAL)
- 1 SD card holder (OPTIONAL)
- 1 Passive Buzzer (OPTIONAL)

### Step 0: Wiring Diagram
<!-- ADD A SCHEMATIC DIAGRAM-->
```
MODULE PIN        PI PICO DIGITAL PIN
-------------------------------------
SSD1306 SDA       4
SSD1306 SCL       5
DS1307  SDA       4  [RTC OPTIONAL]
DS1307  SCL       5  [RTC OPTIONAL]
UP      BUTTON    6
DOWN    BUTTON    7
SELECT  BUTTON    8
BACK    BUTTON    9
SD      MISO      16 [SD OPTIONAL]
SD      CS        17 [SD OPTIONAL]
SD      SCK       18 [SD OPTIONAL]
SD      MOSI      19 [SD OPTIONAL]
BUZZER            20 [BUZZER OPTIONAL]
DHT               21 [DHT OPTIONAL]
```
### Step 1: Install the Arduino-Pico core by Earle Philhower
*Source: https://github.com/earlephilhower/arduino-pico*

Open up the Arduino IDE and go to **File --> Preferences**.  
In the dialog that pops up, enter the following URL in the "**Additional Boards Manager URLs**" field:  
`https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json`  
Click OK in the Preferences window to close it.

Open the Boards manager, search for `Pico` and click ADD.

### Step 2: Download the libraries
Open the Arduino IDE and open the library manager.  
Search and install the following libraries:
- WASM3
- SD (by Arduino, Sparkfun)
- Adafruit SSD1306 (by Adafruit)
- BackgroundAudio (by Earle F. Philhower III)
- DHT Sensor Library (by Adafruit)

### Step 3: Compiling this code
- Download the source code: https://github.com/lighteral/jos-2x/releases/latest  
- Extract the zip file and open `JOS_2.0.2-a.ino` in Arduino IDE
- Select the `Raspberry Pi Pico` board
- Hold the BOOTSEL button while plugging in the pi.
- Click on the UPLOAD button to flash the code.
