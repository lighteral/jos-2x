/*  [RASPBERRY PI PICO IMPLEMENTATION]
    JOS REWRITTEN v2.0.2
    src/SDAudio.ino
    MP3 / AAC / WAV Player via PWMAudio on Passive Buzzer (GP20)
*/

template <typename DecoderT>
void runAudioPlayer(fs::File& f, const char* shortTitle, const char* headerLabel) {
  PWMAudio pwm(BUZZER, false); // false = Mono output on GP20 (fixes sample interleaving screech)
  pwm.setFrequency(64000);     // Push PWM carrier frequency high above buzzer resonance
  DecoderT player(pwm);
  uint8_t volume = 100;
  bool paused = false;
  uint8_t fileBuf[512];

  player.begin();
  player.setGain((float)volume / 100.0f);

  // Wait for SELECT/BACK release from the file browser
  while (digitalRead(SELECT_BUTTON) == LOW || digitalRead(BACK_BUTTON) == LOW) {
    delay(10);
  }

  unsigned long startTime = millis();
  unsigned long pausedTime = 0;
  unsigned long pauseStart = 0;
  unsigned long lastDraw = 0;
  bool dirty = true;

  while (true) {
    updateRTC();

    // Feed audio decoder buffer while playing
    if (!paused) {
      while (f.available() && player.availableForWrite() >= sizeof(fileBuf)) {
        int bytesRead = f.read(fileBuf, sizeof(fileBuf));
        if (bytesRead > 0) {
          player.write(fileBuf, bytesRead);
        } else {
          break;
        }
      }
      if (!f.available() && player.available() == 0) {
        break;
      }
    }

    // Stop and exit
    if (digitalRead(BACK_BUTTON) == LOW) {
      while (digitalRead(BACK_BUTTON) == LOW) delay(10);
      break;
    }

    // Pause / Resume
    if (digitalRead(SELECT_BUTTON) == LOW) {
      paused = !paused;
      if (paused) {
        pauseStart = millis();
        player.pause();
      } else {
        pausedTime += (millis() - pauseStart);
        player.unpause();
      }
      dirty = true;
      while (digitalRead(SELECT_BUTTON) == LOW) delay(10);
    }

    // Volume Up
    if (digitalRead(UP_BUTTON) == LOW) {
      if (volume < 100) {
        volume = min(100, volume + 10);
        player.setGain((float)volume / 100.0f);
        dirty = true;
      }
      delay(120);
    }

    // Volume Down
    if (digitalRead(DOWN_BUTTON) == LOW) {
      if (volume > 0) {
        volume = (volume >= 10) ? (volume - 10) : 0;
        player.setGain((float)volume / 100.0f);
        dirty = true;
      }
      delay(120);
    }

    // Refresh OLED every 500ms or on input
    if (dirty || (millis() - lastDraw >= 500)) {
      lastDraw = millis();
      dirty = false;

      staticHeader(headerLabel);
      display.setTextSize(1);
      display.setTextColor(SSD1306_WHITE);

      display.setCursor(2, MENU_FIRST_ROW);
      display.print(shortTitle);

      unsigned long elapsedSec = ((paused ? pauseStart : millis()) - startTime - pausedTime) / 1000;
      char statusBuf[24];
      snprintf(statusBuf, sizeof(statusBuf), "%s  %02lu:%02lu",
               paused ? "[PAUSED]" : "[PLAYING]",
               elapsedSec / 60, elapsedSec % 60);
      display.setCursor(2, MENU_FIRST_ROW + 12);
      display.print(statusBuf);

      display.setCursor(2, MENU_FIRST_ROW + 24);
      display.print("Vol:");
      display.drawRect(30, MENU_FIRST_ROW + 24, 72, 7, SSD1306_WHITE);
      display.fillRect(32, MENU_FIRST_ROW + 26, (68 * volume) / 100, 3, SSD1306_WHITE);

      display.setCursor(2, MENU_FIRST_ROW + 38);
      display.print("SEL:Pause  BACK:Stop");

      display.display();
    }

    delay(2);
    yield();
  }

  // Release GP20 PWM so tone(BUZZER, ...) works normally again
  player.end();
  pwm.end();
}

void playAudioFile(const String& filePath, const char* fileName, AudioFormat fmt) {
  fs::File f = SD.open(filePath.c_str(), FILE_READ);
  if (!f) {
    showSDStatus("AUDIO ERR", "Cannot open file!", nullptr, 1000);
    return;
  }

  char shortTitle[16];
  strncpy(shortTitle, fileName, 15);
  shortTitle[15] = '\0';

  if (fmt == AUDIO_MP3) {
    runAudioPlayer<BackgroundAudioMP3>(f, shortTitle, "MP3 PLAYER");
  } else if (fmt == AUDIO_AAC) {
    runAudioPlayer<BackgroundAudioAAC>(f, shortTitle, "AAC PLAYER");
  } else {
    runAudioPlayer<BackgroundAudioWAV>(f, shortTitle, "WAV PLAYER");
  }

  f.close();
}
