/*  [RASPBERRY PI PICO IMPLEMENTATION]
    JOS REWRITTEN v2.0.2
    src/FS.ino
    SD Card Linux-Style Boot Console, Config Loader & File Browser
*/

static constexpr uint8_t MAX_DIR_ITEMS  = 64;
static constexpr uint8_t MAX_LABEL_LEN  = 22;
static constexpr uint8_t BOOT_MAX_LINES = 5;
static constexpr uint8_t BOOT_LINE_LEN  = 22;

static char    bootLines[BOOT_MAX_LINES][BOOT_LINE_LEN];
static uint8_t bootLineCount = 0;

struct FileAssoc {
  String ext;
  String appPath;
};

static constexpr uint8_t MAX_ASSOC = 12;
static FileAssoc fileAssocs[MAX_ASSOC];
static uint8_t   fileAssocCount = 0;

const char* findWasmHandler(const String& lowerFileName) {
  int dot = lowerFileName.lastIndexOf('.');
  if (dot == -1) return nullptr;
  String ext = lowerFileName.substring(dot + 1);

  for (uint8_t i = 0; i < fileAssocCount; i++) {
    if (fileAssocs[i].ext == ext) {
      return fileAssocs[i].appPath.c_str();
    }
  }
  return nullptr;
}

void renderBootConsole() {
  updateRTC();
  staticHeader("Filesystem");
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  for (uint8_t i = 0; i < bootLineCount; i++) {
    display.setCursor(2, MENU_FIRST_ROW + (i * MENU_ROW_HEIGHT));
    display.print(bootLines[i]);
  }
  display.display();
}

void bootPrint(const char* text) {
  if (bootLineCount < BOOT_MAX_LINES) {
    strncpy(bootLines[bootLineCount], text, BOOT_LINE_LEN - 1);
    bootLines[bootLineCount][BOOT_LINE_LEN - 1] = '\0';
    bootLineCount++;
  } else {
    for (uint8_t i = 0; i < BOOT_MAX_LINES - 1; i++) {
      memcpy(bootLines[i], bootLines[i + 1], BOOT_LINE_LEN);
    }
    strncpy(bootLines[BOOT_MAX_LINES - 1], text, BOOT_LINE_LEN - 1);
    bootLines[BOOT_MAX_LINES - 1][BOOT_LINE_LEN - 1] = '\0';
  }
  renderBootConsole();
}

void bootAppend(const char* suffix) {
  if (bootLineCount == 0) return;
  uint8_t idx = bootLineCount - 1;
  strncat(bootLines[idx], suffix, BOOT_LINE_LEN - strlen(bootLines[idx]) - 1);
  renderBootConsole();
}

void showSDStatus(const char* title, const char* line1, const char* line2, uint16_t waitMs) {
  staticHeader(title);
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(3, MENU_FIRST_ROW);
  display.println(line1);
  if (line2 != nullptr) {
    display.setCursor(3, MENU_FIRST_ROW + 12);
    display.println(line2);
  }
  display.display();
  if (waitMs > 0) delay(waitMs);
}



bool loadConfig(const char* filename) {
  fs::File file = SD.open(filename, FILE_READ);
  if (!file) return false;
  bool inAssoc = false;
  fileAssocCount = 0;

  while (file.available()) {
    String line = file.readStringUntil('\n');
    line.trim();

    if (line.length() == 0 || line.startsWith("#") || line.startsWith(";")) {
      continue;
    }
    if (line.startsWith("[")) {
      inAssoc = line.equalsIgnoreCase("[ASSOC]");
      continue;
    }
    int sepIndex = line.indexOf('=');
    if (sepIndex == -1) continue;

    String key = line.substring(0, sepIndex);
    String val = line.substring(sepIndex + 1);
    key.trim();
    val.trim();

    if (inAssoc) {
      if (fileAssocCount < MAX_ASSOC && key.length() > 0 && val.length() > 0) {
        key.toLowerCase();
        if (key.startsWith(".")) key.remove(0, 1);
        if (!val.startsWith("/")) val = "/" + val;
        fileAssocs[fileAssocCount].ext = key;
        fileAssocs[fileAssocCount].appPath = val;
        fileAssocCount++;
      }
      continue;
    }
    if (key == "SD_SPEED") {
      int parsedSpeed = val.toInt();
      if (parsedSpeed > 0 && parsedSpeed <= 50) {
        sysConfig.sdSpeedMHz = parsedSpeed;
      }
    } 
    else if (key == "LOG_PATH") {
      if (val.startsWith("sdcard/")) {
        val.remove(0, 6);
      }
      sysConfig.logPath = val;
    } 
    else if (key == "UNTITLED_ENTRY") {
      sysConfig.untitledEntry = val;
    }
  }

  file.close();
  return true;
}

void initSD() {
  bootLineCount = 0;

  SPI.setRX(16);   // MISO -> GP16
  SPI.setSCK(18);  // SCK  -> GP18
  SPI.setTX(19);   // MOSI -> GP19
  SPI.begin();

  // 1. Mount SD card
  bootPrint("Mounting SD...");
  delay(200);
  if (!SD.begin(SD_CS_PIN, SD_SCK_MHZ(1))) {
    bootAppend(" FAIL");
    bootPrint("Check wiring/card!");
    bootPrint("Press SELECT/BACK...");
    sdMounted = false;

    while (digitalRead(SELECT_BUTTON) == LOW || digitalRead(BACK_BUTTON) == LOW) {
      delay(10);
    }

    int lastHeaderTime = hours * 60 + minutes;
    while (digitalRead(SELECT_BUTTON) == HIGH && digitalRead(BACK_BUTTON) == HIGH) {
      updateRTC();
      const int headerTime = hours * 60 + minutes;
      if (headerTime != lastHeaderTime) {
        lastHeaderTime = headerTime;
        renderBootConsole();
      }
      delay(10);
      yield();
    }

    while (digitalRead(SELECT_BUTTON) == LOW || digitalRead(BACK_BUTTON) == LOW) {
      delay(10);
    }
    return;
  }
  bootAppend(" DONE");
  sdMounted = true;
  delay(250);

  // 2. Parse config.txt
  bootPrint("Read config.txt..");
  delay(200);
  if (loadConfig("config.txt")) {
    bootAppend(" DONE");
  } else {
    bootAppend(" SKIP");
  }
  delay(250);

  // 3. Print configured speed
  char buf[BOOT_LINE_LEN];
  snprintf(buf, sizeof(buf), "SD_SPEED: %luMHz", (unsigned long)sysConfig.sdSpeedMHz);
  bootPrint(buf);
  delay(250);

  // 4. Re-mount SD at configured speed
  if (sysConfig.sdSpeedMHz != 4) {
    snprintf(buf, sizeof(buf), "Remount %luMHz...", (unsigned long)sysConfig.sdSpeedMHz);
    bootPrint(buf);
    delay(200);

    SD.end();
    if (!SD.begin(SD_CS_PIN, SD_SCK_MHZ(sysConfig.sdSpeedMHz))) {
      bootAppend(" FAIL");
      bootPrint("Fallback 4MHz...");
      SD.begin(SD_CS_PIN, SD_SCK_MHZ(4));
      bootAppend(" DONE");
    } else {
      bootAppend(" DONE");
    }
    delay(300);
  }

  // 5. Ensure LOG_PATH directory exists
  if (!SD.exists(sysConfig.logPath.c_str())) {
    SD.mkdir(sysConfig.logPath.c_str());
  }

  delay(600);
}
void viewSDFile(const String& filePath, const char* fileName) {
  fs::File f = SD.open(filePath.c_str(), FILE_READ);
  if (!f) {
    showSDStatus("ERROR", "Cannot open file!", nullptr, 1000);
    return;
  }

  static constexpr uint8_t MAX_VIEW_LINES = 40;
  String lines[MAX_VIEW_LINES];
  uint8_t lineCount = 0;

  while (f.available() && lineCount < MAX_VIEW_LINES) {
    String l = f.readStringUntil('\n');
    l.replace("\r", "");
    while (l.length() > 20 && lineCount < MAX_VIEW_LINES) {
      lines[lineCount++] = l.substring(0, 20);
      l = l.substring(20);
    }
    if (lineCount < MAX_VIEW_LINES) {
      lines[lineCount++] = l;
    }
  }
  f.close();

  if (lineCount == 0) {
    lines[0] = "(Empty file)";
    lineCount = 1;
  }

  const uint8_t maxTop = (lineCount > MENU_VISIBLE_ROWS)
                             ? (uint8_t)(lineCount - MENU_VISIBLE_ROWS)
                             : 0;
  uint8_t top = 0;
  bool upHeld = false, downHeld = false;
  unsigned long lastUp = 0, lastDown = 0;
  bool dirty = true;
  int lastHeaderTime = -1;

  while (digitalRead(SELECT_BUTTON) == LOW || digitalRead(BACK_BUTTON) == LOW) {
    delay(10);
  }

  while (true) {
    updateRTC();

    const int headerTime = hours * 60 + minutes;
    if (headerTime != lastHeaderTime) {
      lastHeaderTime = headerTime;
      dirty = true;
    }

    const bool up   = digitalRead(UP_BUTTON) == LOW;
    const bool down = digitalRead(DOWN_BUTTON) == LOW;
    const bool back = digitalRead(BACK_BUTTON) == LOW;
    const unsigned long now = millis();

    if (up) {
      if (!upHeld || (now - lastUp >= 300)) {
        if (top > 0) { --top; dirty = true; }
        upHeld = true;
        lastUp = now;
      }
    } else {
      upHeld = false;
    }

    if (down) {
      if (!downHeld || (now - lastDown >= 300)) {
        if (top < maxTop) { ++top; dirty = true; }
        downHeld = true;
        lastDown = now;
      }
    } else {
      downHeld = false;
    }

    if (back) {
      while (digitalRead(BACK_BUTTON) == LOW) delay(10);
      return;
    }

    if (dirty) {
      char shortTitle[16];
      strncpy(shortTitle, fileName, 15);
      shortTitle[15] = '\0';
      staticHeader(shortTitle);

      display.setTextSize(1);
      display.setTextColor(SSD1306_WHITE);

      for (uint8_t row = 0; row < MENU_VISIBLE_ROWS; ++row) {
        const uint8_t index = top + row;
        if (index >= lineCount) break;
        display.setCursor(3, MENU_FIRST_ROW + row * MENU_ROW_HEIGHT);
        display.print(lines[index]);
      }

      const uint8_t innerY      = MENU_BAR_Y + 1;
      const uint8_t innerHeight = MENU_BAR_HEIGHT - 2;
      uint8_t thumbHeight = innerHeight;
      if (maxTop > 0) {
        thumbHeight = (uint8_t)(((uint16_t)MENU_VISIBLE_ROWS * innerHeight) / lineCount);
        if (thumbHeight < 4) thumbHeight = 4;
      }
      const uint8_t travel = innerHeight - thumbHeight;
      const uint8_t thumbY = innerY + (maxTop ? (uint8_t)(((uint16_t)top * travel) / maxTop) : 0);

      display.drawRect(MENU_BAR_X, MENU_BAR_Y, MENU_BAR_WIDTH, MENU_BAR_HEIGHT, SSD1306_WHITE);
      display.fillRect(MENU_BAR_X + 1, thumbY, MENU_BAR_WIDTH - 2, thumbHeight, SSD1306_WHITE);

      display.display();
      dirty = false;
    }

    delay(5);
    yield();
  }
}

void MainFS() {
  if (!sdMounted) {
    initSD();
    if (!sdMounted) return;
  }

  String currentPath = "/";
  int8_t selection = 0;

  static String rawNames[MAX_DIR_ITEMS];
  static bool   isDir[MAX_DIR_ITEMS];
  static char   labels[MAX_DIR_ITEMS][MAX_LABEL_LEN];
  static const char* menuPtrs[MAX_DIR_ITEMS];

  for (;;) {
    fs::File dir = SD.open(currentPath.c_str());
    if (!dir || !dir.isDirectory()) {
      if (dir) dir.close();
      showSDStatus("SD ERROR", "Invalid directory!", nullptr, 1000);
      return;
    }

    uint8_t count = 0;
    while (count < MAX_DIR_ITEMS) {
      fs::File entry = dir.openNextFile();
      if (!entry) break;

      String name = String(entry.name());
      int lastSlash = name.lastIndexOf('/');
      if (lastSlash != -1) {
        name = name.substring(lastSlash + 1);
      }

      if (!name.startsWith(".")) {
        rawNames[count] = name;
        isDir[count] = entry.isDirectory();

        if (isDir[count]) {
          snprintf(labels[count], MAX_LABEL_LEN, "%s/", name.c_str());
        } else {
          uint32_t sz = entry.size();
          if (sz < 1024) {
            snprintf(labels[count], MAX_LABEL_LEN, "%-13.13s %luB", name.c_str(), (unsigned long)sz);
          } else {
            snprintf(labels[count], MAX_LABEL_LEN, "%-13.13s %luK", name.c_str(), (unsigned long)(sz / 1024));
          }
        }
        menuPtrs[count] = labels[count];
        count++;
      }
      entry.close();
    }
    dir.close();

    if (count == 0) {
      snprintf(labels[0], MAX_LABEL_LEN, "(Empty)");
      menuPtrs[0] = labels[0];
      rawNames[0] = "";
      isDir[0] = false;
      count = 1;
    }

    String headerTitle = "SD ROOT";
    if (currentPath != "/") {
      int slash = currentPath.lastIndexOf('/');
      headerTitle = currentPath.substring(slash + 1);
      headerTitle.toUpperCase();
      if (headerTitle.length() > 14) headerTitle = headerTitle.substring(0, 14);
    }

    if (selection >= count) selection = 0;
    const int8_t choice = runMenu(menuPtrs, count, headerTitle.c_str(), selection);

    if (choice < 0) {
      if (currentPath == "/") {
        return;
      } else {
        int lastSlash = currentPath.lastIndexOf('/');
        currentPath = (lastSlash <= 0) ? "/" : currentPath.substring(0, lastSlash);
        selection = 0;
        continue;
      }
    }

    selection = choice;
    if (rawNames[choice].length() == 0) continue;

    String target = currentPath;
    if (!target.endsWith("/")) target += "/";
    target += rawNames[choice];

    if (isDir[choice]) {
      currentPath = target;
      selection = 0;
    } else {
      String lowerName = rawNames[choice];
      lowerName.toLowerCase();
      if (lowerName.endsWith(".mp3")) {
        playAudioFile(target, rawNames[choice].c_str(), AUDIO_MP3);
      } else if (lowerName.endsWith(".aac")) {
        playAudioFile(target, rawNames[choice].c_str(), AUDIO_AAC);
      } else if (lowerName.endsWith(".wav")) {
        playAudioFile(target, rawNames[choice].c_str(), AUDIO_WAV);
      } else if (lowerName.endsWith(".wasm")) {
        runWasmFile(target, rawNames[choice].c_str(), "");
      } else {
        const char* handler = findWasmHandler(lowerName);
        if (handler != nullptr && SD.exists(handler)) {
          runWasmFile(handler, rawNames[choice].c_str(), target.c_str());
        } else {
          viewSDFile(target, rawNames[choice].c_str());
        }
      }
    }
  }
}
