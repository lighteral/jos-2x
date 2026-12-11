/*  [RASPBERRY PI PICO IMPLEMENTATION]
  JOS REWRITTEN v2.0.0
  src/JOS_games.h
  Shared game headers, structs, and prototypes
  Lighteral (2026)
*/
#ifndef JOS_GAMES_H
#define JOS_GAMES_H

#include <Arduino.h>

// ==========================================
// 1. GAME DATA STRUCTURES
// ==========================================

// Used in Flappy_Bird.ino
struct FlappyPipe {
  int16_t x;
  uint8_t gapY;
  bool    scored;
};

// Used in Platfomer.ino
struct PfPlatform {
  int32_t x;
  uint8_t y;
  uint8_t w;
};

// ==========================================
// 2. ISOMETRICA BLOCK BITMAPS (PROGMEM)
// ==========================================
extern const unsigned char Block_mask[]   PROGMEM;
extern const unsigned char Block_grass[]  PROGMEM;
extern const unsigned char Block_stone[]  PROGMEM;
extern const unsigned char Block_wood[]   PROGMEM;
extern const unsigned char Block_brick[]  PROGMEM;
extern const unsigned char Block_sand[]   PROGMEM;
extern const unsigned char Block_glass[]  PROGMEM;
extern const unsigned char Block_leaves[] PROGMEM;
extern const unsigned char Block_tnt[]    PROGMEM;

// ==========================================
// 3. PUBLIC GAME ENTRY POINTS
// ==========================================
void MainFlappy();
void MainIsometrica();
void MainPlatformer();
void MainGame();        // Pong
void MainTicTacToe();

// ==========================================
// 4. SHARED / NON-STATIC HELPER PROTOTYPES
// ==========================================

// Isometrica.ino helpers
int8_t  findEditIndex(int32_t x, uint8_t y, int32_t z);
void    setBlockAt(int32_t x, uint8_t y, int32_t z, uint8_t blockID);
uint8_t hash2D(int32_t x, int32_t z, uint16_t seed);
uint8_t valueNoise2D(int32_t x, int32_t z, uint16_t seed);
uint8_t getBlockAt(int32_t x, uint8_t y, int32_t z);
int8_t  getTopSolidY(int32_t x, int32_t z);
void    renderTitleScreen();
void    drawCursorHighlight(int16_t sx, int16_t sy);
void    renderWorld();
void    playTone(uint16_t freq, uint16_t ms);

// Pong_game.ino helpers (beep is also shared with Flappy, Platformer, and XO)
void gameloop();
void beep(uint16_t frequency, uint16_t duration);
void playerPaddleTone();
void mcuPaddleTone();
void wallTone();
void player_scoreTone();
void mcu_scoreTone();
void drawCourt();

#endif // JOS_GAMES_H