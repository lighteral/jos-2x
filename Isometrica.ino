/*  [RASPBERRY PI PICO IMPLEMENTATION]
	JOS REWRITTEN v2.0.0
	src/Isometrica.ino
  The Isometrica world creator
	Lighteral (2026)
*/
#define BLOCK_AIR    0
#define BLOCK_GRASS  1
#define BLOCK_STONE  2
#define BLOCK_WOOD   3
#define BLOCK_BRICK  4
#define BLOCK_SAND   5
#define BLOCK_GLASS  6
#define BLOCK_LEAVES 7
#define BLOCK_TNT    8
#define NUM_BLOCKS   8

const unsigned char* const Block_textures[] = {
  nullptr,
  Block_grass,
  Block_stone,
  Block_wood,
  Block_brick,
  Block_sand,
  Block_glass,
  Block_leaves,
  Block_tnt
};

const char* const Block_names[] = {
  "AIR",
  "GRASS",
  "STONE",
  "WOOD",
  "BRICK",
  "SAND",
  "GLASS",
  "LEAF",
  "TNT"
};
enum GameState {
  STATE_TITLE,
  STATE_PLAYING
};

GameState currentState = STATE_TITLE;
uint16_t worldSeed = 2037;

int32_t curX = 0;
int32_t curZ = 0;
uint8_t selectedBlock = BLOCK_GRASS;

#define MAX_EDITS 96
struct BlockEdit {
  int16_t x;
  int8_t  y;
  int16_t z;
  uint8_t blockID;
};

BlockEdit edits[MAX_EDITS];
uint8_t editCount = 0;

int8_t findEditIndex(int32_t x, uint8_t y, int32_t z) {
  for (uint8_t i = 0; i < editCount; i++) {
    if (edits[i].x == (int16_t)x && edits[i].y == (int8_t)y && edits[i].z == (int16_t)z) {
      return i;
    }
  }
  return -1;
}

void setBlockAt(int32_t x, uint8_t y, int32_t z, uint8_t blockID) {
  int8_t idx = findEditIndex(x, y, z);
  if (idx != -1) {
    edits[idx].blockID = blockID;
    return;
  }
  if (editCount < MAX_EDITS) {
    edits[editCount++] = { (int16_t)x, (int8_t)y, (int16_t)z, blockID };
  } else {
    for (uint8_t i = 1; i < MAX_EDITS; i++) edits[i - 1] = edits[i];
    edits[MAX_EDITS - 1] = { (int16_t)x, (int8_t)y, (int16_t)z, blockID };
  }
}

// ==========================================
// 3. SEEDED INFINITE TERRAIN GENERATOR
// ==========================================
uint8_t hash2D(int32_t x, int32_t z, uint16_t seed) {
  uint32_t h = (uint32_t)x * 374761393UL + (uint32_t)z * 668265263UL + (uint32_t)seed * 1442695041UL;
  h = (h ^ (h >> 13)) * 1274126177UL;
  return (uint8_t)((h ^ (h >> 16)) & 0xFF);
}

uint8_t valueNoise2D(int32_t x, int32_t z, uint16_t seed) {
  int32_t gx = (x >= 0) ? (x >> 2) : ((x - 3) >> 2);
  int32_t gz = (z >= 0) ? (z >> 2) : ((z - 3) >> 2);
  uint8_t fx = (uint8_t)(x - (gx << 2));
  uint8_t fz = (uint8_t)(z - (gz << 2));

  uint8_t v00 = hash2D(gx,     gz,     seed);
  uint8_t v10 = hash2D(gx + 1, gz,     seed);
  uint8_t v01 = hash2D(gx,     gz + 1, seed);
  uint8_t v11 = hash2D(gx + 1, gz + 1, seed);

  uint16_t top    = v00 * (4 - fx) + v10 * fx;
  uint16_t bottom = v01 * (4 - fx) + v11 * fx;
  return (uint8_t)((top * (4 - fz) + bottom * fz) >> 4);
}

uint8_t getBlockAt(int32_t x, uint8_t y, int32_t z) {
  int8_t idx = findEditIndex(x, y, z);
  if (idx != -1) return edits[idx].blockID;

  uint8_t n = valueNoise2D(x, z, worldSeed);
  uint8_t height = (n / 55) + 1;
  if (height > 4) height = 4;

  if (y < height - 1) return BLOCK_STONE;
  if (y == height - 1) return (height == 1 && (n & 0x08)) ? BLOCK_SAND : BLOCK_GRASS;

  bool hasTree = (height >= 2 && height <= 3) && (hash2D(x, z, worldSeed + 99) < 16);
  if (hasTree) {
    if (y == height) return BLOCK_WOOD;
    if (y == height + 1) return BLOCK_LEAVES;
  }

  return BLOCK_AIR;
}

int8_t getTopSolidY(int32_t x, int32_t z) {
  for (int8_t y = 6; y >= 0; y--) {
    if (getBlockAt(x, y, z) != BLOCK_AIR) return y;
  }
  return -1;
}
// ==========================================
// 4. TITLE SCREEN & IN-GAME RENDERERS
// ==========================================
void renderTitleScreen() {
  display.clearDisplay();

  // Isometric Diorama Preview
  int16_t px = 94, py = 12;
  display.drawBitmap(px,     py,     Block_mask,   16, 16, SSD1306_BLACK);
  display.drawBitmap(px,     py,     Block_stone,  16, 16, SSD1306_WHITE);
  display.drawBitmap(px - 8, py + 4, Block_mask,   16, 16, SSD1306_BLACK);
  display.drawBitmap(px - 8, py + 4, Block_grass,  16, 16, SSD1306_WHITE);
  display.drawBitmap(px + 8, py + 4, Block_mask,   16, 16, SSD1306_BLACK);
  display.drawBitmap(px + 8, py + 4, Block_brick,  16, 16, SSD1306_WHITE);
  display.drawBitmap(px,     py + 8, Block_mask,   16, 16, SSD1306_BLACK);
  display.drawBitmap(px,     py + 8, Block_grass,  16, 16, SSD1306_WHITE);
  display.drawBitmap(px,     py - 7, Block_mask,   16, 16, SSD1306_BLACK);
  display.drawBitmap(px,     py - 7, Block_wood,   16, 16, SSD1306_WHITE);
  display.drawBitmap(px,     py - 14, Block_mask,  16, 16, SSD1306_BLACK);
  display.drawBitmap(px,     py - 14, Block_leaves,16, 16, SSD1306_WHITE);

  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(4, 4);
  display.println(F("ISOMETRICA"));
  display.setCursor(4, 14);
  display.println(F("Ver. 0.2"));
  display.drawLine(4, 24, 72, 24, SSD1306_WHITE);

  display.setCursor(4, 30);
  display.print(F("SEED: "));
  display.print(worldSeed);

  display.setCursor(4, 44);
  display.println(F("UP/DN:Seed U+D:Rnd"));
  display.setCursor(4, 54);
  display.println(F("SEL: Enter World >"));

  display.display();
}

void drawCursorHighlight(int16_t sx, int16_t sy) {
  display.drawLine(sx + 7, sy + 1, sx + 14, sy + 4, SSD1306_WHITE);
  display.drawLine(sx + 14, sy + 4, sx + 7, sy + 7, SSD1306_WHITE);
  display.drawLine(sx + 7, sy + 7, sx + 1, sy + 4, SSD1306_WHITE);
  display.drawLine(sx + 1, sy + 4, sx + 7, sy + 1, SSD1306_WHITE);
  display.drawPixel(sx + 7, sy + 4, SSD1306_WHITE);
  display.drawPixel(sx + 8, sy + 4, SSD1306_WHITE);
}

void renderWorld() {
  display.clearDisplay();

  int8_t cursorTopY = getTopSolidY(curX, curZ);
  uint8_t cursorY = (cursorTopY < 0) ? 0 : (uint8_t)cursorTopY;

  int32_t camX = (curX - curZ) * 8 - 56;
  int32_t camY = (curX + curZ) * 4 - (cursorY * 7) - 24;

  const int32_t radius = 8;

  for (int32_t z = curZ - radius; z <= curZ + radius; z++) {
    for (int32_t x = curX - radius; x <= curX + radius; x++) {
      int32_t screenX = (x - z) * 8 - camX;
      int32_t baseScreenY = (x + z) * 4 - camY;

      if (screenX <= -16 || screenX >= SCREEN_WIDTH) continue;

      for (uint8_t y = 0; y <= 6; y++) {
        uint8_t blockID = getBlockAt(x, y, z);
        int16_t drawY = (int16_t)(baseScreenY - (y * 7));

        if (blockID != BLOCK_AIR) {
          if (drawY > -16 && drawY < SCREEN_HEIGHT) {
            if (blockID != BLOCK_GLASS) {
              display.drawBitmap((int16_t)screenX, drawY, Block_mask, 16, 16, SSD1306_BLACK);
            }
            display.drawBitmap((int16_t)screenX, drawY, Block_textures[blockID], 16, 16, SSD1306_WHITE);
          }
        }

        if (x == curX && z == curZ && y == cursorY) {
          drawCursorHighlight((int16_t)screenX, drawY);
        }
      }
    }
  }

  // HUD: Coordinates (Top-Left) & Inventory Hotbar (Top-Right)
  display.fillRect(0, 0, 56, 10, SSD1306_BLACK);
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(2, 1);
  display.print(curX);
  display.print(F(","));
  display.print(curZ);

  display.fillRect(74, 0, 54, 18, SSD1306_BLACK);
  display.drawRect(74, 0, 54, 18, SSD1306_WHITE);
  display.drawBitmap(76, 1, Block_textures[selectedBlock], 16, 16, SSD1306_WHITE);
  display.setCursor(94, 5);
  display.print(Block_names[selectedBlock]);

  display.display();
}

// ==========================================
// 5. AUDIO & 3-BUTTON CONTROLS
// ==========================================
void playTone(uint16_t freq, uint16_t ms) { tone(BUZZER, freq, ms); }

// ==========================================
//  ISOMETRICA 0.2
// ==========================================
void MainIsometrica() {
  currentState = STATE_TITLE;
  randomSeed(analogRead(0) + millis());
  worldSeed = random(1, 9999);
  playTone(523, 60); delay(70);
  playTone(784, 90);
  renderTitleScreen();
  while(true){
    bool up     = (digitalRead(UP_BUTTON) == LOW);
    bool down   = (digitalRead(DOWN_BUTTON) == LOW);
    bool select = (digitalRead(SELECT_BUTTON) == LOW);

    // ----------------------------------------
    // TITLE SCREEN (3 Buttons)
    // ----------------------------------------
    if (currentState == STATE_TITLE) {
      if (up && down) {
        randomSeed(micros());
        worldSeed = random(1, 9999);
        playTone(900, 30);
        renderTitleScreen();
        delay(220);
      } else if (up) {
        worldSeed++;
        playTone(600, 20);
        renderTitleScreen();
        delay(120);
      } else if (down) {
        worldSeed--;
        playTone(500, 20);
        renderTitleScreen();
        delay(120);
      } else if (select) {
        playTone(659, 60); delay(70);
        playTone(1046, 100);
        curX = 0;
        curZ = 0;
        editCount = 0;
        currentState = STATE_PLAYING;
        renderWorld();
        delay(250);
      } else if (digitalRead(BACK_BUTTON) == LOW) return;
    }

    // ----------------------------------------
    // IN-GAME SANDBOX MODE (3 Buttons)
    // ----------------------------------------
    if (currentState == STATE_PLAYING) {
      // BACK: Return to Title Screen
      if (digitalRead(BACK_BUTTON) == LOW) {
        playTone(523, 60); delay(70);
        playTone(392, 90);
        currentState = STATE_TITLE;
        renderTitleScreen();
        delay(300);
        continue ;
      }

      // SELECT Button Handler
      if (select) {
        uint32_t pressStart = millis();
        bool usedModifier = false;
        uint8_t holdStage = 0;

        while (digitalRead(SELECT_BUTTON) == LOW) {
          bool u = (digitalRead(UP_BUTTON) == LOW);
          bool d = (digitalRead(DOWN_BUTTON) == LOW);

          // Modifier movement: SELECT + UP (+X) or SELECT + DOWN (-X)
          if (u || d) {
            if (u) curX++;
            if (d) curX--;
            playTone(480, 15);
            renderWorld();
            usedModifier = true;
            delay(140);
            pressStart = millis();
            continue;
          }

          uint32_t held = millis() - pressStart;

          // Stage 1 (400ms): Cycle Inventory Block
          if (!usedModifier && holdStage == 0 && held >= 400) {
            selectedBlock++;
            if (selectedBlock > NUM_BLOCKS) selectedBlock = 1;
            playTone(980, 35);
            renderWorld();
            holdStage = 1;
          }

          // Stage 2 (900ms): Break Top Block
          if (!usedModifier && holdStage == 1 && held >= 900) {
            selectedBlock--;
            if (selectedBlock < 1) selectedBlock = NUM_BLOCKS;

            int8_t topY = getTopSolidY(curX, curZ);
            if (topY >= 0) {
              setBlockAt(curX, (uint8_t)topY, curZ, BLOCK_AIR);
              playTone(220, 50);
            }
            renderWorld();
            holdStage = 2;
          }

          delay(10);
        }

        // Released SELECT quickly without moving or holding -> PLACE BLOCK
        if (!usedModifier && holdStage == 0) {
          int8_t topY = getTopSolidY(curX, curZ);
          uint8_t placeY = (topY < 0) ? 0 : (uint8_t)(topY + 1);
          if (placeY <= 6) {
            setBlockAt(curX, placeY, curZ, selectedBlock);
            playTone(740, 35);
          } else {
            playTone(150, 60);
          }
          renderWorld();
        }

        delay(70);
        continue;
      }

      // Standard Z-axis Movement (UP = -Z, DOWN = +Z)
      if (up) {
        curZ--;
        playTone(440, 15);
        renderWorld();
        delay(130);
      } else if (down) {
        curZ++;
        playTone(440, 15);
        renderWorld();
        delay(130);
      }
    }
  }
}