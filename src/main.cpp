// ============================================================
//  Tilt Maze  —  M5Stack FIRE (ESP32)
// ------------------------------------------------------------
//  Tilt the board to roll the ball from the start corner to the
//  glowing goal. Mazes are generated fresh every round, so you
//  never play the same one twice.
//
//  Controls (the three face buttons, left -> right):
//    A  : Re-center tilt  (hold the board however you like, then
//         press A to make that orientation "flat")
//    B  : New maze / restart
//    C  : Pause / resume
//
//  Hardware used: ILI9342 screen, MPU6886 IMU, speaker, SK6812
//  side-bar LEDs. Nothing to wire up — it is all on the FIRE.
// ============================================================

#include <M5Unified.h>
#include <math.h>

// ---- RGB side bars -----------------------------------------
// Set to 0 if the LED library ever gives you trouble; the game
// plays fine without it.
#define USE_LEDS   1
#define LED_PIN    15      // FIRE side bars are on GPIO15
// FIRE has a bar on each side. On most units the two bars are a
// single 10-LED chain; if only half of them light, try 20 here.
#define NUM_LEDS   10

#if USE_LEDS
  #include <FastLED.h>
  static CRGB leds[NUM_LEDS];
#endif

// ---- Tilt feel (tweak if direction feels wrong) ------------
// If left/right is reversed, flip AX_SIGN. If up/down is
// reversed, flip AY_SIGN. If the ball moves at 90 degrees to
// your tilt, set SWAP_AXES to 1.
static const float AX_SIGN   = -1.0f;
static const float AY_SIGN   =  1.0f;
static const int   SWAP_AXES =  0;

// ---- Physics -----------------------------------------------
static const float ACCEL_SCALE = 1500.0f; // tilt -> acceleration
static const float FRICTION    = 0.90f;   // per-frame velocity keep
static const float RESTITUTION = 0.25f;   // wall bounciness (0..1)
static const float MAX_SPEED   = 260.0f;  // px/s cap (prevents tunneling)
static const float BALL_R      = 5.0f;    // ball radius, px
static const float DEADZONE    = 0.02f;   // ignore tiny tilts (g)

// ---- Maze grid ---------------------------------------------
// Cell grid MW x MH -> tile grid (MW*2+1) x (MH*2+1).
#define MW 9
#define MH 7
#define TCOLS (MW * 2 + 1)   // 19 tiles wide
#define TROWS (MH * 2 + 1)   // 15 tiles tall
static const int TILE = 16;  // px per tile

static uint8_t grid[TROWS][TCOLS];           // 1 = wall, 0 = open
static int originX, originY;                 // maze top-left on screen

// ---- Screen ------------------------------------------------
static const int SCREEN_W = 320;
static const int SCREEN_H = 240;
static M5Canvas canvas(&M5.Display);         // off-screen frame buffer
static bool haveCanvas = false;

// ---- Palette (RGB565) --------------------------------------
static uint16_t COL_BG, COL_WALL, COL_WALL_HI, COL_BALL, COL_GOAL, COL_TEXT;

// ---- Game state --------------------------------------------
enum State { PLAYING, WON, PAUSED };
static State state = PLAYING;

static float x, y, vx, vy;                   // ball position / velocity
static float goalX, goalY;                   // goal center
static float offAx = 0, offAy = 0;           // tilt calibration offsets

static int   level    = 1;
static uint32_t startMs = 0;                 // level start time
static uint32_t levelMs = 0;                 // finished-level time
static uint32_t bestMs  = 0;                 // best (fastest) win
static uint32_t lastBeepMs = 0;

// ------------------------------------------------------------
//  Maze generation (recursive backtracker, explicit stack)
// ------------------------------------------------------------
static void generateMaze() {
  for (int r = 0; r < TROWS; r++)
    for (int c = 0; c < TCOLS; c++)
      grid[r][c] = 1;                        // start solid

  static bool visited[MH][MW];
  for (int r = 0; r < MH; r++)
    for (int c = 0; c < MW; c++) visited[r][c] = false;

  static int stX[MW * MH], stY[MW * MH];
  int sp = 0;

  int cx = 0, cy = 0;
  visited[cy][cx] = true;
  grid[1][1] = 0;
  stX[sp] = cx; stY[sp] = cy; sp++;

  const int dx[4] = {0, 1, 0, -1};
  const int dy[4] = {-1, 0, 1, 0};

  while (sp > 0) {
    cx = stX[sp - 1]; cy = stY[sp - 1];

    // shuffle the four directions
    int dir[4] = {0, 1, 2, 3};
    for (int i = 3; i > 0; i--) {
      int j = random(i + 1);
      int t = dir[i]; dir[i] = dir[j]; dir[j] = t;
    }

    bool moved = false;
    for (int i = 0; i < 4; i++) {
      int nx = cx + dx[dir[i]];
      int ny = cy + dy[dir[i]];
      if (nx < 0 || nx >= MW || ny < 0 || ny >= MH) continue;
      if (visited[ny][nx]) continue;

      visited[ny][nx] = true;
      int tcx = cx * 2 + 1, tcy = cy * 2 + 1;   // current cell tile
      int tnx = nx * 2 + 1, tny = ny * 2 + 1;   // neighbour cell tile
      grid[(tcy + tny) / 2][(tcx + tnx) / 2] = 0; // knock out wall between
      grid[tny][tnx] = 0;                         // open neighbour

      stX[sp] = nx; stY[sp] = ny; sp++;
      moved = true;
      break;
    }
    if (!moved) sp--;                           // dead end: backtrack
  }
}

// Center of a tile, in screen coordinates.
static inline float tileCenterX(int col) { return originX + col * TILE + TILE * 0.5f; }
static inline float tileCenterY(int row) { return originY + row * TILE + TILE * 0.5f; }

static inline bool isWall(int col, int row) {
  if (col < 0 || col >= TCOLS || row < 0 || row >= TROWS) return true;
  return grid[row][col] != 0;
}

// ------------------------------------------------------------
//  Start / restart a level
// ------------------------------------------------------------
static void newLevel(bool advance) {
  if (advance) level++;
  generateMaze();

  // Ball starts at the top-left cell, goal at the bottom-right cell.
  x  = tileCenterX(1);        y  = tileCenterY(1);
  goalX = tileCenterX(TCOLS - 2); goalY = tileCenterY(TROWS - 2);
  vx = vy = 0;

  state   = PLAYING;
  startMs = millis();
}

// ------------------------------------------------------------
//  Sound
// ------------------------------------------------------------
static void beep(float freq, uint32_t ms) {
  if (M5.Speaker.isEnabled()) M5.Speaker.tone(freq, ms);
}

static void victoryJingle() {
  const float notes[] = {523, 659, 784, 1047}; // C5 E5 G5 C6
  for (int i = 0; i < 4; i++) { beep(notes[i], 120); delay(140); }
}

// ------------------------------------------------------------
//  LEDs
// ------------------------------------------------------------
static void updateLeds() {
#if USE_LEDS
  if (state == WON) {
    fill_solid(leds, NUM_LEDS, CRGB(0, 180, 40));     // steady green
  } else if (state == PAUSED) {
    fill_solid(leds, NUM_LEDS, CRGB(40, 40, 60));     // dim blue-grey
  } else {
    float speed = sqrtf(vx * vx + vy * vy);
    uint8_t val = (uint8_t)constrain(speed / MAX_SPEED * 220.0f, 8.0f, 220.0f);
    uint8_t hue = (uint8_t)(fmodf(atan2f(vy, vx) * 57.2958f + 360.0f, 360.0f) / 360.0f * 255.0f);
    fill_solid(leds, NUM_LEDS, CHSV(hue, 255, val));
  }
  FastLED.show();
#endif
}

static void flashWinLeds() {
#if USE_LEDS
  for (int k = 0; k < 3; k++) {
    fill_solid(leds, NUM_LEDS, CRGB(0, 220, 60)); FastLED.show(); delay(120);
    fill_solid(leds, NUM_LEDS, CRGB::Black);       FastLED.show(); delay(100);
  }
#endif
}

// ------------------------------------------------------------
//  Physics + collision (resolve one axis at a time)
// ------------------------------------------------------------
static void stepPhysics(float dt) {
  float ax, ay, az;
  {
    auto d = M5.Imu.getImuData();
    ax = d.accel.x; ay = d.accel.y; az = d.accel.z;
  }
  (void)az;

  // Apply calibration, then map device axes to screen axes.
  float tiltX = ax - offAx;
  float tiltY = ay - offAy;
  if (fabsf(tiltX) < DEADZONE) tiltX = 0;
  if (fabsf(tiltY) < DEADZONE) tiltY = 0;

  float sx = tiltX, sy = tiltY;
  if (SWAP_AXES) { float t = sx; sx = sy; sy = t; }
  float accX = sx * AX_SIGN * ACCEL_SCALE;
  float accY = sy * AY_SIGN * ACCEL_SCALE;

  vx = (vx + accX * dt) * FRICTION;
  vy = (vy + accY * dt) * FRICTION;

  // Clamp speed so the ball can never skip over a wall in one step.
  float sp = sqrtf(vx * vx + vy * vy);
  if (sp > MAX_SPEED) { vx = vx / sp * MAX_SPEED; vy = vy / sp * MAX_SPEED; }

  // ---- X axis ----
  x += vx * dt;
  {
    int rTop = (int)floorf((y - BALL_R - originY) / TILE);
    int rBot = (int)floorf((y + BALL_R - originY) / TILE);
    if (vx > 0) {
      int col = (int)floorf((x + BALL_R - originX) / TILE);
      for (int r = rTop; r <= rBot; r++)
        if (isWall(col, r)) { x = originX + col * TILE - BALL_R - 0.01f; vx = -vx * RESTITUTION; break; }
    } else if (vx < 0) {
      int col = (int)floorf((x - BALL_R - originX) / TILE);
      for (int r = rTop; r <= rBot; r++)
        if (isWall(col, r)) { x = originX + (col + 1) * TILE + BALL_R + 0.01f; vx = -vx * RESTITUTION; break; }
    }
  }

  // ---- Y axis ----
  y += vy * dt;
  {
    int cL = (int)floorf((x - BALL_R - originX) / TILE);
    int cR = (int)floorf((x + BALL_R - originX) / TILE);
    if (vy > 0) {
      int row = (int)floorf((y + BALL_R - originY) / TILE);
      for (int c = cL; c <= cR; c++)
        if (isWall(c, row)) { y = originY + row * TILE - BALL_R - 0.01f; vy = -vy * RESTITUTION; break; }
    } else if (vy < 0) {
      int row = (int)floorf((y - BALL_R - originY) / TILE);
      for (int c = cL; c <= cR; c++)
        if (isWall(c, row)) { y = originY + (row + 1) * TILE + BALL_R + 0.01f; vy = -vy * RESTITUTION; break; }
    }
  }

  // Bounce blip (throttled so it is not a machine-gun).
  float impact = sqrtf(vx * vx + vy * vy);
  if (impact > 90.0f && millis() - lastBeepMs > 70) {
    beep(220, 20);
    lastBeepMs = millis();
  }

  // Reached the goal?
  float gdx = x - goalX, gdy = y - goalY;
  if (gdx * gdx + gdy * gdy < (TILE * 0.45f) * (TILE * 0.45f)) {
    state   = WON;
    levelMs = millis() - startMs;
    if (bestMs == 0 || levelMs < bestMs) bestMs = levelMs;
    victoryJingle();
    flashWinLeds();
  }
}

// ------------------------------------------------------------
//  Rendering
// ------------------------------------------------------------
static void drawFrame() {
  if (!haveCanvas) return;
  canvas.fillSprite(COL_BG);

  // Maze walls (simple top-highlight for a little depth)
  for (int r = 0; r < TROWS; r++)
    for (int c = 0; c < TCOLS; c++)
      if (grid[r][c]) {
        int px = originX + c * TILE, py = originY + r * TILE;
        canvas.fillRect(px, py, TILE, TILE, COL_WALL);
        canvas.drawFastHLine(px, py, TILE, COL_WALL_HI);
      }

  // Goal (pulsing square)
  float pulse = 0.5f + 0.5f * sinf(millis() * 0.006f);
  int gsz = (int)(TILE * (0.55f + 0.2f * pulse));
  canvas.fillRect((int)goalX - gsz / 2, (int)goalY - gsz / 2, gsz, gsz, COL_GOAL);

  // Ball
  canvas.fillCircle((int)x, (int)y, (int)BALL_R, COL_BALL);
  canvas.drawCircle((int)x, (int)y, (int)BALL_R, COL_TEXT);

  // HUD
  canvas.setTextColor(COL_TEXT, COL_BG);
  canvas.setTextSize(1);
  canvas.setCursor(4, 4);
  uint32_t t = (state == WON) ? levelMs : (millis() - startMs);
  canvas.printf("LV %d   %4.1fs", level, t / 1000.0f);
  if (bestMs) {
    canvas.setCursor(220, 4);
    canvas.printf("BEST %4.1fs", bestMs / 1000.0f);
  }

  // Overlays
  if (state == WON) {
    canvas.setTextColor(COL_GOAL, COL_BG);
    canvas.setTextSize(2);
    canvas.setCursor(96, 150);
    canvas.printf("SOLVED!");
    canvas.setTextSize(1);
    canvas.setCursor(70, 180);
    canvas.setTextColor(COL_TEXT, COL_BG);
    canvas.printf("Press B for the next maze");
  } else if (state == PAUSED) {
    canvas.setTextColor(COL_TEXT, COL_BG);
    canvas.setTextSize(2);
    canvas.setCursor(110, 110);
    canvas.printf("PAUSED");
  }

  canvas.pushSprite(0, 0);
}

// ------------------------------------------------------------
//  Setup
// ------------------------------------------------------------
void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  M5.Display.setRotation(1);               // landscape, 320x240
  M5.Display.setBrightness(180);

  M5.Speaker.begin();
  M5.Speaker.setVolume(80);

  if (M5.Imu.begin()) {
    // ok
  } else {
    M5.Display.fillScreen(TFT_RED);
    M5.Display.setCursor(10, 10);
    M5.Display.print("No IMU found!");
  }

#if USE_LEDS
  FastLED.addLeds<SK6812, LED_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setBrightness(60);
  fill_solid(leds, NUM_LEDS, CRGB::Black);
  FastLED.show();
#endif

  // Colours
  COL_BG      = M5.Display.color565( 12,  14,  22);
  COL_WALL    = M5.Display.color565( 54,  66, 110);
  COL_WALL_HI = M5.Display.color565( 92, 110, 170);
  COL_BALL    = M5.Display.color565(255, 196,  48);
  COL_GOAL    = M5.Display.color565( 48, 220, 120);
  COL_TEXT    = M5.Display.color565(230, 236, 255);

  originX = (SCREEN_W - TCOLS * TILE) / 2;  // = 8
  originY = (SCREEN_H - TROWS * TILE) / 2;  // = 0

  // Off-screen buffer for flicker-free drawing.
  canvas.setColorDepth(16);
  haveCanvas = (canvas.createSprite(SCREEN_W, SCREEN_H) != nullptr);

  randomSeed(esp_random());

  // Capture the resting orientation as "flat".
  {
    auto d = M5.Imu.getImuData();
    offAx = d.accel.x;
    offAy = d.accel.y;
  }

  newLevel(false);
}

// ------------------------------------------------------------
//  Main loop
// ------------------------------------------------------------
void loop() {
  M5.update();
  M5.Imu.update();

  // --- Buttons ---
  if (M5.BtnA.wasPressed()) {                // re-center tilt
    auto d = M5.Imu.getImuData();
    offAx = d.accel.x;
    offAy = d.accel.y;
    beep(660, 40);
  }
  if (M5.BtnB.wasPressed()) {                // new maze / next level
    newLevel(state == WON);
    beep(880, 40);
  }
  if (M5.BtnC.wasPressed()) {                // pause toggle
    if (state == PLAYING) state = PAUSED;
    else if (state == PAUSED) { state = PLAYING; startMs = millis() - levelMs; }
    beep(440, 40);
  }

  // --- Timing (fixed-ish dt) ---
  static uint32_t prev = 0;
  uint32_t now = millis();
  float dt = (prev == 0) ? 0.016f : (now - prev) / 1000.0f;
  prev = now;
  if (dt > 0.05f) dt = 0.05f;                // avoid big jumps after pause

  if (state == PLAYING) stepPhysics(dt);

  updateLeds();
  drawFrame();

  delay(4);                                  // ~ cap the frame rate
}
