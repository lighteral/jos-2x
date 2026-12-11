/*  [RASPBERRY PI PICO IMPLEMENTATION]
	JOS REWRITTEN v2.0.0
	src/Audio.ino
  ALL THE AUDIO AND MUSIC CODE HERE
	Lighteral (2026)
*/
// SECTION I: SONG DATA
// Public-domain and traditional melodies. Each entry in a tempo array is the
// number of notes per second used to derive the note length (1000 / tempo ms).
static const int16_t melody[] = {
  NOTE_E7, NOTE_E7, 0, NOTE_E7,
  0, NOTE_C7, NOTE_E7, 0,
  NOTE_G7, 0, 0,  0,
  NOTE_G6, 0, 0, 0,
  NOTE_C7, 0, 0, NOTE_G6,
  0, 0, NOTE_E6, 0,
  0, NOTE_A6, 0, NOTE_B6,
  0, NOTE_AS6, NOTE_A6, 0,
  NOTE_G6, NOTE_E7, NOTE_G7,
  NOTE_A7, 0, NOTE_F7, NOTE_G7,
  0, NOTE_E7, 0, NOTE_C7,
  NOTE_D7, NOTE_B6, 0, 0,
  NOTE_C7, 0, 0, NOTE_G6,
  0, 0, NOTE_E6, 0,
  0, NOTE_A6, 0, NOTE_B6,
  0, NOTE_AS6, NOTE_A6, 0,
  NOTE_G6, NOTE_E7, NOTE_G7,
  NOTE_A7, 0, NOTE_F7, NOTE_G7,
  0, NOTE_E7, 0, NOTE_C7,
  NOTE_D7, NOTE_B6, 0, 0
};
static const int16_t tempo[] = {
  12, 12, 12, 12,
  12, 12, 12, 12,
  12, 12, 12, 12,
  12, 12, 12, 12,
  12, 12, 12, 12,
  12, 12, 12, 12,
  12, 12, 12, 12,
  12, 12, 12, 12,
  9, 9, 9,
  12, 12, 12, 12,
  12, 12, 12, 12,
  12, 12, 12, 12,
  12, 12, 12, 12,
  12, 12, 12, 12,
  12, 12, 12, 12,
  12, 12, 12, 12,
  9, 9, 9,
  12, 12, 12, 12,
  12, 12, 12, 12,
  12, 12, 12, 12,
};
static const int16_t underworld_melody[] = {
  NOTE_C4, NOTE_C5, NOTE_A3, NOTE_A4,
  NOTE_AS3, NOTE_AS4, 0,
  0,
  NOTE_C4, NOTE_C5, NOTE_A3, NOTE_A4,
  NOTE_AS3, NOTE_AS4, 0,
  0,
  NOTE_F3, NOTE_F4, NOTE_D3, NOTE_D4,
  NOTE_DS3, NOTE_DS4, 0,
  0,
  NOTE_F3, NOTE_F4, NOTE_D3, NOTE_D4,
  NOTE_DS3, NOTE_DS4, 0,
  0, NOTE_DS4, NOTE_CS4, NOTE_D4,
  NOTE_CS4, NOTE_DS4,
  NOTE_DS4, NOTE_GS3,
  NOTE_G3, NOTE_CS4,
  NOTE_C4, NOTE_FS4, NOTE_F4, NOTE_E3, NOTE_AS4, NOTE_A4,
  NOTE_GS4, NOTE_DS4, NOTE_B3,
  NOTE_AS3, NOTE_A3, NOTE_GS3,
  0, 0, 0
};
//Underwolrd tempo
static const int16_t underworld_tempo[] = {
  12, 12, 12, 12,
  12, 12, 6,
  3,
  12, 12, 12, 12,
  12, 12, 6,
  3,
  12, 12, 12, 12,
  12, 12, 6,
  3,
  12, 12, 12, 12,
  12, 12, 6,
  6, 18, 18, 18,
  6, 6,
  6, 6,
  6, 6,
  18, 18, 18, 18, 18, 18,
  10, 10, 10,
  10, 10, 10,
  3, 3, 3
};
// STARTUP SOUND
static const uint16_t BOOT_TUNE_NOTES[] = {
    659, 784, 988, 1319, 988, 1319
};
static const uint16_t BOOT_TUNE_LENGTHS[] = {
    90, 90, 90, 160, 80, 280
};
static constexpr uint8_t BOOT_TUNE_GAP_MS = 25;

static const int16_t tetris_melody[] = {
  NOTE_E5, NOTE_B4, NOTE_C5, NOTE_D5, NOTE_C5, NOTE_B4, NOTE_A4, NOTE_A4,
  NOTE_C5, NOTE_E5, NOTE_D5, NOTE_C5, NOTE_B4, NOTE_B4, NOTE_C5, NOTE_D5,
  NOTE_E5, NOTE_C5, NOTE_A4, NOTE_A4,
  NOTE_D5, NOTE_F5, NOTE_A5, NOTE_G5, NOTE_F5, NOTE_E5, NOTE_E5, NOTE_C5,
  NOTE_E5, NOTE_D5, NOTE_C5, NOTE_B4, NOTE_B4, NOTE_C5, NOTE_D5, NOTE_E5,
  NOTE_C5, NOTE_A4, NOTE_A4, 0
};
static const int16_t tetris_tempo[] = {
  8, 8, 8, 8, 8, 8, 8, 8,
  8, 8, 8, 8, 8, 8, 8, 8,
  8, 8, 8, 8,
  8, 8, 8, 8, 8, 8, 8, 8,
  8, 8, 8, 8, 8, 8, 8, 8,
  8, 8, 8, 4
};

static const int16_t ode_melody[] = {
  NOTE_E4, NOTE_E4, NOTE_F4, NOTE_G4, NOTE_G4, NOTE_F4, NOTE_E4, NOTE_D4,
  NOTE_C4, NOTE_C4, NOTE_D4, NOTE_E4, NOTE_E4, NOTE_D4, NOTE_D4, 0,
  NOTE_E4, NOTE_E4, NOTE_F4, NOTE_G4, NOTE_G4, NOTE_F4, NOTE_E4, NOTE_D4,
  NOTE_C4, NOTE_C4, NOTE_D4, NOTE_E4, NOTE_D4, NOTE_C4, NOTE_C4, 0
};
static const int16_t ode_tempo[] = {
  8, 8, 8, 8, 8, 8, 8, 8,
  8, 8, 8, 8, 8, 8, 8, 4,
  8, 8, 8, 8, 8, 8, 8, 8,
  8, 8, 8, 8, 8, 8, 8, 4
};

static const int16_t birthday_melody[] = {
  NOTE_G4, NOTE_G4, NOTE_A4, NOTE_G4, NOTE_C5, NOTE_B4,
  NOTE_G4, NOTE_G4, NOTE_A4, NOTE_G4, NOTE_D5, NOTE_C5,
  NOTE_G4, NOTE_G4, NOTE_G5, NOTE_E5, NOTE_C5, NOTE_B4, NOTE_A4,
  NOTE_F5, NOTE_F5, NOTE_E5, NOTE_C5, NOTE_D5, NOTE_C5
};
static const int16_t birthday_tempo[] = {
  8, 14, 8, 8, 8, 6,
  8, 14, 8, 8, 8, 6,
  8, 14, 8, 8, 8, 8, 6,
  8, 14, 8, 8, 8, 6
};

static const int16_t nokia_melody[] = {
  NOTE_E5, NOTE_D5, NOTE_FS4, NOTE_GS4,
  NOTE_CS5, NOTE_B4, NOTE_D4, NOTE_E4,
  NOTE_B4, NOTE_A4, NOTE_CS4, NOTE_E4, NOTE_A4
};
static const int16_t nokia_tempo[] = {
  8, 8, 6, 6, 8, 8, 6, 6, 8, 8, 6, 6, 4
};

static const int16_t jingle_melody[] = {
  NOTE_E5, NOTE_E5, NOTE_E5, 0,
  NOTE_E5, NOTE_E5, NOTE_E5, 0,
  NOTE_E5, NOTE_G5, NOTE_C5, NOTE_D5, NOTE_E5, 0,
  NOTE_F5, NOTE_F5, NOTE_F5, NOTE_F5,
  NOTE_F5, NOTE_E5, NOTE_E5, NOTE_E5, NOTE_E5,
  NOTE_E5, NOTE_D5, NOTE_D5, NOTE_E5, NOTE_D5, NOTE_G5
};
static const int16_t jingle_tempo[] = {
  8, 8, 8, 8,
  8, 8, 8, 8,
  8, 8, 8, 8, 8, 8,
  8, 8, 8, 8,
  8, 8, 8, 8, 8,
  8, 8, 8, 8, 8, 4
};

struct MusicSong {
  const int16_t *notes;
  const int16_t *tempos;
  uint16_t length;
};

#define JOS_SONG_COUNT(array) (sizeof(array) / sizeof(array[0]))

static_assert(JOS_SONG_COUNT(melody) == JOS_SONG_COUNT(tempo),
              "Super Mario note and tempo counts differ.");
static_assert(JOS_SONG_COUNT(underworld_melody) == JOS_SONG_COUNT(underworld_tempo),
              "Underworld note and tempo counts differ.");
static_assert(JOS_SONG_COUNT(tetris_melody) == JOS_SONG_COUNT(tetris_tempo),
              "Tetris note and tempo counts differ.");
static_assert(JOS_SONG_COUNT(ode_melody) == JOS_SONG_COUNT(ode_tempo),
              "Ode to Joy note and tempo counts differ.");
static_assert(JOS_SONG_COUNT(birthday_melody) == JOS_SONG_COUNT(birthday_tempo),
              "Happy Birthday note and tempo counts differ.");
static_assert(JOS_SONG_COUNT(nokia_melody) == JOS_SONG_COUNT(nokia_tempo),
              "Nokia Tune note and tempo counts differ.");
static_assert(JOS_SONG_COUNT(jingle_melody) == JOS_SONG_COUNT(jingle_tempo),
              "Jingle Bells note and tempo counts differ.");

static const MusicSong MUSIC_SONGS[] = {
  { melody, tempo,
    JOS_SONG_COUNT(melody) },
  { underworld_melody, underworld_tempo,
    JOS_SONG_COUNT(underworld_melody) },
  { tetris_melody, tetris_tempo,
    JOS_SONG_COUNT(tetris_melody) },
  { ode_melody, ode_tempo,
    JOS_SONG_COUNT(ode_melody) },
  { birthday_melody, birthday_tempo,
    JOS_SONG_COUNT(birthday_melody) },
  { nokia_melody, nokia_tempo,
    JOS_SONG_COUNT(nokia_melody) },
  { jingle_melody, jingle_tempo,
    JOS_SONG_COUNT(jingle_melody) }
};

static const char *const MUSIC_TITLES[] = {
  "Super Mario",
  "Underworld",
  "Tetris Theme",
  "Ode to Joy",
  "Happy Birthday",
  "Nokia Tune",
  "Jingle Bells"
};

constexpr uint8_t MUSIC_COUNT = JOS_SONG_COUNT(MUSIC_TITLES);
static_assert(MUSIC_COUNT == JOS_SONG_COUNT(MUSIC_SONGS),
              "Music titles and song data must stay in sync.");

// SECTION II: MUSIC PLAYER
void MainMusic() {
  int8_t selection = 0;

  for (;;) {
    const int8_t choice = runMenu(MUSIC_TITLES, MUSIC_COUNT, "MUSIC", selection);
    if (choice < 0) return; // BACK returns to the root menu.

    selection = choice;
    playSong((uint8_t)choice);
  }
}

void playSong(uint8_t index) {
  if (index >= MUSIC_COUNT) return;

  const MusicSong &song = MUSIC_SONGS[index];

  display.clearDisplay();
  display.drawBitmap(0, 0, Music_img, SCREEN_WIDTH, SCREEN_HEIGHT, 1);
  display.display();

  for (uint16_t i = 0; i < song.length; ++i) {
    if (digitalRead(BACK_BUTTON) == LOW) return;

    const int16_t tempoValue = song.tempos[i];
    if (tempoValue <= 0) continue;

    const uint16_t noteDuration = 1000 / tempoValue;
    if (!buzz(BUZZER, song.notes[i], noteDuration)) return;

    // 1.3 * noteDuration, without floating point.
    delay(noteDuration + (noteDuration * 3) / 10);

    if (!buzz(BUZZER, 0, noteDuration)) return;
  }

  delay(150);
}

bool buzz(uint8_t targetPin, int16_t frequency, uint16_t length) {
  if (digitalRead(BACK_BUTTON) == LOW) return false;

  // A zero-frequency note is a rest. The old code divided by zero here.
  if (frequency <= 0) {
    delay(length);
    return digitalRead(BACK_BUTTON) != LOW;
  }

  const uint32_t halfPeriod = 500000UL / (uint16_t)frequency;
  const uint32_t cycles = ((uint32_t)frequency * length) / 1000UL;

  for (uint32_t i = 0; i < cycles; ++i) {
    digitalWrite(targetPin, HIGH);
    delayMicroseconds(halfPeriod);
    digitalWrite(targetPin, LOW);
    delayMicroseconds(halfPeriod);
    if (digitalRead(BACK_BUTTON) == LOW) return false;
  }
  return true;
}
// SECTION III: STARTUP SOUND
// Short rising jingle played while the splash screen is visible.

void bootTune() {
  const uint8_t count = sizeof(BOOT_TUNE_NOTES) / sizeof(BOOT_TUNE_NOTES[0]);

  for (uint8_t i = 0; i < count; ++i) {
    beep(BOOT_TUNE_NOTES[i], BOOT_TUNE_LENGTHS[i]);
    delay(BOOT_TUNE_GAP_MS);
  }
}
