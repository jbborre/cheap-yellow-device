#pragma once
// Cheese Chase: a roll-and-move board game for up to four mice, each played
// by a person (passing the console around) or the computer.
//
// Mice race around a looping kitchen path. Cheese spaces and each lap past the
// cheese wheel pay cheese; the first mouse to 8 cheese wins. BUILD spaces add
// a part to a chain-reaction machine in the middle of the board. Once all six
// parts are built, landing on a TRAP! space lets that mouse set it off: a
// marble, toy car, dominoes, boot, seesaw and bucket drop a cage onto the
// striped spaces, and every mouse caught there hands over 2 cheese.
#include <stdarg.h>
namespace CheeseChase {
using GameGfx::rgb;

enum Seat : uint8_t { HUMAN, CPU, OFF };
enum Phase { SETUP, AWAIT_ROLL, ROLLING, MOVING, SHOW, ASK_FIRE, FIRING, OVER };
enum Space : uint8_t { HOME, PLAIN, CHEESE, BUILD, TRIGGER, ZIP, OOPS, STEAL };

constexpr int players = 4, pathLength = 40, partCount = 6, cheeseToWin = 8;
constexpr int trapFirst = 33, trapLast = 35;
// One lap of the path, starting at the cheese wheel in the bottom-left corner.
const Space path[pathLength] = {
  HOME, PLAIN, CHEESE, BUILD, PLAIN, CHEESE, ZIP, BUILD, PLAIN, CHEESE,
  BUILD, OOPS, TRIGGER, CHEESE, PLAIN, STEAL, BUILD, PLAIN, CHEESE, ZIP,
  BUILD, PLAIN, CHEESE, PLAIN, TRIGGER, OOPS, BUILD, PLAIN, CHEESE, STEAL,
  BUILD, OOPS, CHEESE, PLAIN, PLAIN, PLAIN, CHEESE, TRIGGER, BUILD, PLAIN,
};
const char *const names[players] = {"RED", "BLUE", "YELLOW", "GREEN"};
const uint16_t colors[players] = {rgb(255,36,0), rgb(0,109,255), rgb(255,219,0), rgb(0,182,0)};
const char *const partNames[partCount] = {"CRANK", "RAMP", "TOY CAR", "DOMINOES", "BOOT", "SEESAW"};

const TouchButton setupBack = {8, 6, 60, 25};
const TouchButton seatButtons[players] = {{40,48,240,30},{40,82,240,30},{40,116,240,30},{40,150,240,30}};
const TouchButton startButton = {100, 196, 120, 34};
const TouchButton exitButton = {2, 2, 46, 20};
const TouchButton rollButton = {32, 152, 78, 38};
const TouchButton fireYes = {72, 132, 84, 30};
const TouchButton fireNo = {164, 132, 84, 30};
const TouchButton againButton = {52, 140, 104, 32};
const TouchButton menuButton = {164, 140, 104, 32};

Seat seats[players] = {HUMAN, CPU, OFF, OFF};
Phase phase = SETUP;
int pos[players], cheese[players];
int turn = 0, die = 1, stepsLeft = 0, stepDir = 1, winner = -1, parts = 0, springer = -1;
bool chained = false, cageDown = false, caught[players];
int fireStage = 0;
float machineT = 0;  // Seconds into the machine's chain reaction; 0 when idle.
uint32_t phaseAt = 0, hopStart = 0, lastFrame = 0;
int hopFrom = 0, hopTo = 0;
char message[48] = "";
uint16_t messageColor = TFT_WHITE;

// ---- Board geometry ------------------------------------------------------------------
// A 13 x 9 grid of 24-pixel cells under the 24-pixel status bar; the path is
// its outer ring and the machine fills the middle.
constexpr int cell = 24;
void cellXY(int idx, int &x, int &y) {
  int col, row;
  if (idx <= 8) { col = 0; row = 8 - idx; }
  else if (idx <= 20) { col = idx - 8; row = 0; }
  else if (idx <= 28) { col = 12; row = idx - 20; }
  else { col = 40 - idx; row = 8; }
  x = 4 + col * cell; y = 24 + row * cell;
}
inline bool inTrap(int idx) { return idx >= trapFirst && idx <= trapLast; }
inline bool active(int i) { return seats[i] != OFF; }

void say(uint16_t color, const char *format, ...) {
  va_list args;
  va_start(args, format);
  vsnprintf(message, sizeof(message), format, args);
  va_end(args);
  messageColor = color;
}

// ---- Small pictures ------------------------------------------------------------------
void drawMouse(int cx, int cy, uint16_t color, int facing = 1) {
  auto &g = gameFrame;
  g.drawLine(cx - facing * 5, cy + 1, cx - facing * 9, cy - 3, rgb(255,146,170));  // Tail.
  g.fillEllipse(cx, cy, 6, 4, TFT_BLACK);
  g.fillEllipse(cx, cy, 5, 3, color);
  g.fillCircle(cx + facing * 2, cy - 4, 2, TFT_BLACK);
  g.fillCircle(cx + facing * 2, cy - 4, 1, rgb(255,182,170));                        // Ear.
  g.drawPixel(cx + facing * 6, cy, rgb(255,109,170));                                // Nose.
  g.drawPixel(cx + facing * 3, cy - 1, TFT_BLACK);                                   // Eye.
}

void drawWedge(int x, int y, int s = 6) {
  gameFrame.fillTriangle(x - s, y + s * 2 / 3, x + s, y + s * 2 / 3, x + s, y - s * 2 / 3, rgb(255,219,0));
  gameFrame.drawTriangle(x - s, y + s * 2 / 3, x + s, y + s * 2 / 3, x + s, y - s * 2 / 3, rgb(182,109,0));
  gameFrame.fillCircle(x + s / 3, y + s / 4, 1, rgb(219,146,0));
}

void drawGear(int x, int y) {
  const uint16_t c = rgb(109,109,146);
  gameFrame.fillRect(x - 1, y - 7, 3, 15, c);
  gameFrame.fillRect(x - 7, y - 1, 15, 3, c);
  gameFrame.fillCircle(x, y, 5, c);
  gameFrame.fillCircle(x, y, 2, rgb(255,219,170));
}

// Arrow pointing from one path cell toward another.
void drawArrow(int fromIdx, int toIdx, uint16_t color) {
  int ax, ay, bx, by;
  cellXY(fromIdx, ax, ay); cellXY(toIdx, bx, by);
  const int dx = (bx > ax) - (bx < ax), dy = (by > ay) - (by < ay);
  const int cx = ax + cell / 2, cy = ay + cell / 2;
  for (int k = -1; k <= 1; k += 2) {
    const int tx = cx + dx * (3 + k * 4), ty = cy + dy * (3 + k * 4);
    gameFrame.fillTriangle(tx + dx * 4, ty + dy * 4, tx - dx * 3 - dy * 5, ty - dy * 3 - dx * 5,
                           tx - dx * 3 + dy * 5, ty - dy * 3 + dx * 5, color);
  }
}

void drawPaw(int x, int y) {
  const uint16_t c = rgb(146,36,170);
  gameFrame.fillEllipse(x, y + 3, 5, 4, c);
  gameFrame.fillCircle(x - 5, y - 3, 2, c);
  gameFrame.fillCircle(x, y - 5, 2, c);
  gameFrame.fillCircle(x + 5, y - 3, 2, c);
}

void drawDie(int x, int y, int s, int value) {
  gameFrame.fillRoundRect(x, y, s, s, s / 5, TFT_WHITE);
  gameFrame.drawRoundRect(x, y, s, s, s / 5, TFT_BLACK);
  const int a = s / 4, b = s / 2, c = s - s / 4, r = max(2, s / 10);
  auto pip = [&](int px, int py) { gameFrame.fillCircle(x + px, y + py, r, TFT_BLACK); };
  if (value % 2) pip(b, b);
  if (value >= 2) { pip(a, a); pip(c, c); }
  if (value >= 4) { pip(c, a); pip(a, c); }
  if (value == 6) { pip(a, b); pip(c, b); }
}

// ---- The board -------------------------------------------------------------------------
void drawCell(int idx) {
  int x, y;
  cellXY(idx, x, y);
  const int cx = x + cell / 2, cy = y + cell / 2;
  gameFrame.fillRect(x, y, cell, cell, rgb(109,73,0));
  gameFrame.fillRoundRect(x + 1, y + 1, cell - 2, cell - 2, 4, rgb(255,219,170));
  if (inTrap(idx)) {
    // Hazard stripes show where the cage will land.
    for (int py = 2; py < cell - 2; ++py)
      for (int px = 2; px < cell - 2; ++px)
        if (((px + py) / 4) % 2 == 0) gameFrame.drawPixel(x + px, y + py, rgb(255,182,0));
  }
  switch (path[idx]) {
    case HOME:
      gameFrame.fillCircle(cx, cy, 10, rgb(255,219,0));
      gameFrame.drawCircle(cx, cy, 10, rgb(182,109,0));
      gameFrame.fillCircle(cx - 4, cy - 3, 2, rgb(219,146,0));
      gameFrame.fillCircle(cx + 3, cy + 4, 2, rgb(219,146,0));
      gameFrame.fillCircle(cx + 4, cy - 4, 1, rgb(219,146,0));
      break;
    case CHEESE: drawWedge(cx, cy); break;
    case BUILD: drawGear(cx, cy); break;
    case TRIGGER:
      gameFrame.fillCircle(cx, cy, 8, rgb(182,0,0));
      gameFrame.fillCircle(cx, cy - 1, 7, rgb(255,36,0));
      gameFrame.setTextColor(TFT_WHITE);
      gameFrame.drawCentreString("!", cx + 1, cy - 8, 2);
      break;
    case ZIP: drawArrow(idx, idx + 1, rgb(0,146,0)); break;
    case OOPS: drawArrow(idx, idx - 1, rgb(219,0,0)); break;
    case STEAL: drawPaw(cx, cy); break;
    case PLAIN: break;
  }
}

// ---- The machine -------------------------------------------------------------------------
// Parts sit along the route of the chain reaction; timings are in seconds.
const uint16_t wood = rgb(146,73,0), metal = rgb(146,146,170);
constexpr float tRamp = 0.8f, tCar = 2.0f, tDominoes = 3.0f, tBoot = 4.2f, tSeesaw = 5.0f,
                tBucket = 5.4f, tCage = 6.0f, tSlam = 6.35f, tDone = 7.8f;
inline float phaseOf(float t, float start, float length) {
  return t <= start ? 0 : t >= start + length ? 1 : (t - start) / length;
}
inline int rampY(float x) { return 90 + (int)((x - 60) * 24 / 88); }
inline int trackY(float x) { return 120 + (int)((x - 148) * 18 / 80); }

void ghost(int x, int y, int w, int h, int number) {
  const uint16_t c = rgb(182,146,109);
  for (int i = 0; i < w; i += 4) { gameFrame.drawPixel(x + i, y, c); gameFrame.drawPixel(x + i, y + h - 1, c); }
  for (int i = 0; i < h; i += 4) { gameFrame.drawPixel(x, y + i, c); gameFrame.drawPixel(x + w - 1, y + i, c); }
  char label[2] = {(char)('1' + number), 0};
  gameFrame.setTextColor(c);
  gameFrame.drawCentreString(label, x + w / 2, y + h / 2 - 4, 1);
}

void drawBoot(int cx, int bottom) {
  const uint16_t c = rgb(109,36,0);
  gameFrame.fillRect(cx - 1, bottom - 13, 6, 10, c);
  gameFrame.fillRoundRect(cx - 7, bottom - 5, 13, 5, 2, c);
  gameFrame.drawFastHLine(cx - 1, bottom - 13, 6, rgb(219,146,85));
}

void drawCage(int top) {
  const uint16_t c = rgb(182,182,170), dark = rgb(73,73,85);
  for (int x = 126; x <= 194; x += 7) gameFrame.fillRect(x, top + 2, 2, 23, x % 2 ? c : dark);
  gameFrame.fillRect(124, top, 72, 3, c);
  gameFrame.fillRect(124, top + 23, 72, 3, dark);
  gameFrame.drawCircle(160, top - 3, 3, c);
}

void drawMachine() {
  const float t = machineT;
  // Frame that always stands: post, beam, two pulleys, rope, bucket and cage.
  gameFrame.fillRect(116, 142, 4, 74, wood);
  gameFrame.fillRect(116, 141, 104, 4, wood);
  gameFrame.fillCircle(160, 148, 3, metal);
  gameFrame.fillCircle(214, 148, 3, metal);
  const float drop = phaseOf(t, tCage, tSlam - tCage);
  const int cageTop = cageDown ? 214 : 156 + (int)(58 * drop * drop);
  const bool released = t >= tCage;
  if (!released) gameFrame.drawFastHLine(160, 145, 55, rgb(73,36,0));
  gameFrame.drawLine(160, 150, 160, cageTop - 6, rgb(73,36,0));
  // Bucket: tips over when the seesaw hits it and lets go of the rope.
  const float tip = phaseOf(t, tBucket, 0.6f) * 1.3f;
  const int hx = 214, hy = 176;
  if (!released) gameFrame.drawLine(214, 150, hx, hy, rgb(73,36,0));
  const float cs = cosf(tip), sn = sinf(tip);
  auto rot = [&](int dx, int dy, int &ox, int &oy) { ox = hx + (int)(dx * cs - dy * sn); oy = hy + (int)(dx * sn + dy * cs); };
  int x0, y0, x1, y1, x2, y2, x3, y3;
  rot(-7, 2, x0, y0); rot(7, 2, x1, y1); rot(5, 14, x2, y2); rot(-5, 14, x3, y3);
  gameFrame.fillTriangle(x0, y0, x1, y1, x2, y2, rgb(0,109,170));
  gameFrame.fillTriangle(x0, y0, x2, y2, x3, y3, rgb(0,109,170));
  if (tip < 0.3f) gameFrame.drawLine(x0, y0 + 2, x1, y1 + 2, rgb(0,219,255));
  if (t > tBucket + 0.2f && t < tDone)
    for (int i = 0; i < 4; ++i) {
      const float u = phaseOf(t, tBucket + 0.2f + i * 0.12f, 0.5f);
      if (u > 0 && u < 1) gameFrame.fillCircle(222 + i * 2, 180 + (int)(u * 34), 1, rgb(0,182,255));
    }

  // 1. Crank: turning it pushes the marble onto the ramp.
  const float push = phaseOf(t, 0.3f, 0.5f);
  if (parts > 0) {
    gameFrame.fillRect(37, 96, 6, 18, wood);
    gameFrame.fillRect(30, 112, 34, 3, wood);
    gameFrame.fillRect(48, 90, 14, 3, wood);
    const float a = t * 9;
    gameFrame.drawCircle(40, 90, 7, rgb(219,36,0));
    gameFrame.drawCircle(40, 90, 6, rgb(219,36,0));
    gameFrame.drawLine(40, 90, 40 + (int)(7 * cosf(a)), 90 + (int)(7 * sinf(a)), rgb(219,36,0));
    gameFrame.fillCircle(40 + (int)(7 * cosf(a)), 90 + (int)(7 * sinf(a)), 2, rgb(255,219,0));
    gameFrame.fillRect(46, 84, 2 + (int)(push * 6), 3, metal);
  } else ghost(30, 78, 34, 38, 0);
  // 2. Ramp, with the marble rolling down it.
  if (parts > 1) {
    gameFrame.drawWideLine(60, 91, 148, 115, 3, wood);
    gameFrame.fillRect(80, rampY(80) + 1, 3, 132 - rampY(80), wood);
    gameFrame.fillRect(128, rampY(128) + 1, 3, 132 - rampY(128), wood);
  } else ghost(58, 86, 92, 32, 1);
  if (parts > 0) {
    const float roll = phaseOf(t, tRamp, tCar - tRamp);
    const float mx = t < tRamp ? 56 + push * 6 : 62 + (146 - 62) * roll * roll;
    const int my = t < tRamp ? 85 : rampY(mx) - 5;
    gameFrame.fillCircle((int)mx, my, 4, rgb(0,146,255));
    gameFrame.drawPixel((int)mx - 1, my - 2, TFT_WHITE);
  }
  // 3. Toy car, bumped down its track by the marble.
  if (parts > 2) {
    gameFrame.drawWideLine(148, 121, 228, 139, 2, wood);
    const float go = phaseOf(t, tCar, tDominoes - tCar);
    const int cx = 156 + (int)(66 * go * go), cy = trackY(cx);
    gameFrame.fillRoundRect(cx - 9, cy - 10, 18, 7, 2, rgb(219,0,0));
    gameFrame.fillRoundRect(cx - 4, cy - 14, 9, 5, 2, rgb(219,0,0));
    gameFrame.fillRect(cx - 2, cy - 13, 5, 3, rgb(146,219,255));
    gameFrame.fillCircle(cx - 5, cy - 3, 2, TFT_BLACK);
    gameFrame.fillCircle(cx + 5, cy - 3, 2, TFT_BLACK);
  } else ghost(146, 104, 84, 36, 2);
  // 4. Dominoes on a shelf, toppling one after another.
  if (parts > 3) {
    gameFrame.fillRect(226, 140, 64, 4, wood);
    for (int k = 0; k < 5; ++k) {
      const float fall = phaseOf(t, tDominoes + k * 0.22f, 0.25f) * (k == 4 ? 1.45f : 1.0f);
      const int bx = 230 + k * 9;
      const float a = fall * 1.05f;
      gameFrame.drawWideLine(bx, 139, bx + (int)(14 * sinf(a)), 139 - (int)(14 * cosf(a)), 3, TFT_BLACK);
      gameFrame.drawPixel(bx + (int)(7 * sinf(a)), 139 - (int)(7 * cosf(a)), TFT_WHITE);
    }
  } else ghost(224, 122, 64, 24, 3);
  // 5. Boot at the end of the shelf, knocked off onto the seesaw.
  const float bootFall = phaseOf(t, tBoot, tSeesaw - tBoot);
  if (parts > 4) drawBoot(284 - (int)(10 * bootFall), 140 + (int)(57 * bootFall * bootFall));
  else ghost(275, 124, 17, 18, 4);
  // 6. Seesaw: the boot lands on one end and the other end flips the bucket.
  if (parts > 5) {
    const float tilt = phaseOf(t, tSeesaw, tBucket - tSeesaw) * 0.3f;
    gameFrame.fillTriangle(240, 213, 252, 213, 246, 202, wood);
    gameFrame.drawWideLine(246 - (int)(30 * cosf(tilt)), 200 - (int)(30 * sinf(tilt)),
                           246 + (int)(30 * cosf(tilt)), 200 + (int)(30 * sinf(tilt)), 3, rgb(219,146,0));
  } else ghost(214, 186, 66, 28, 5);
  drawCage(cageTop);
}

// ---- Screens -------------------------------------------------------------------------
void drawStatusBar() {
  gameFrame.fillRect(0, 0, 320, 24, rgb(73,36,0));
  gameFrame.fillRoundRect(exitButton.x, exitButton.y, exitButton.w, exitButton.h, 6, rgb(146,0,85));
  gameFrame.drawRoundRect(exitButton.x, exitButton.y, exitButton.w, exitButton.h, 6, TFT_WHITE);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawCentreString("EXIT", exitButton.x + exitButton.w / 2, exitButton.y + 3, 2);
  for (int i = 0; i < players; ++i) {
    if (!active(i)) continue;
    const int x = 52 + i * 67;
    const bool now = i == turn && phase != OVER;
    gameFrame.fillRoundRect(x, 2, 64, 20, 6, now ? GameGfx::darker(colors[i]) : rgb(36,0,0));
    gameFrame.drawRoundRect(x, 2, 64, 20, 6, now ? TFT_WHITE : colors[i]);
    drawMouse(x + 11, 13, colors[i]);
    drawWedge(x + 28, 12, 5);
    char count[4];
    snprintf(count, sizeof(count), "%d", cheese[i]);
    gameFrame.setTextColor(TFT_WHITE);
    gameFrame.drawString(count, x + 36, 5, 2);
    if (seats[i] == CPU) {
      gameFrame.setTextColor(rgb(182,182,170));
      gameFrame.drawString("CPU", x + 45, 8, 1);
    }
  }
}

void drawPanelButton(const TouchButton &b, const char *label, uint16_t fill) {
  gameFrame.fillRoundRect(b.x, b.y, b.w, b.h, 8, fill);
  gameFrame.drawRoundRect(b.x, b.y, b.w, b.h, 8, TFT_WHITE);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawCentreString(label, b.x + b.w / 2, b.y + b.h / 2 - 7, 2);
}

void drawSetup(uint32_t now) {
  bands(0, 0, 320, 240, rgb(109,36,0), rgb(36,0,0), 8);
  drawBackButton(setupBack);
  gameFrame.setFreeFont(FSSBO12);
  drawTitle("CHEESE CHASE", 12, rgb(255,219,0), rgb(146,73,0));
  gameFrame.setFreeFont(NULL);
  const char *const seatLabels[3] = {"PLAYER", "COMPUTER", "OFF"};
  int count = 0;
  for (int i = 0; i < players; ++i) {
    const TouchButton &b = seatButtons[i];
    const bool on = active(i);
    count += on;
    gameFrame.fillRoundRect(b.x, b.y, b.w, b.h, 8, on ? rgb(73,36,0) : rgb(36,36,36));
    gameFrame.drawRoundRect(b.x, b.y, b.w, b.h, 8, on ? colors[i] : rgb(109,109,109));
    drawMouse(b.x + 18, b.y + b.h / 2 + 1, on ? colors[i] : rgb(109,109,109));
    gameFrame.setTextColor(on ? TFT_WHITE : rgb(146,146,146));
    gameFrame.drawString(names[i], b.x + 34, b.y + 7, 2);
    gameFrame.setTextColor(seats[i] == HUMAN ? COLOR_MINT : seats[i] == CPU ? rgb(255,182,0) : rgb(146,146,146));
    gameFrame.drawRightString(seatLabels[seats[i]], b.x + b.w - 12, b.y + 7, 2);
  }
  gameFrame.setTextColor(rgb(219,182,146));
  gameFrame.drawCentreString("TAP A MOUSE TO CHANGE WHO PLAYS IT", 160, 184, 1);
  drawPanelButton(startButton, count >= 2 ? "START" : "NEED 2 MICE", count >= 2 ? rgb(0,146,0) : rgb(73,73,85));
  UiNavigation::draw();
}

void drawBoard(uint32_t now) {
  gameFrame.fillRect(0, 24, 320, 216, rgb(109,73,0));
  // Striped wallpaper in the middle where the machine stands.
  gameFrame.fillRect(28, 48, 264, 168, rgb(255,255,170));
  for (int x = 34; x < 292; x += 12) gameFrame.fillRect(x, 48, 4, 168, rgb(219,219,170));
  for (int i = 0; i < pathLength; ++i) drawCell(i);
  drawMachine();

  // Mice: those sharing a cell take its four corners; the hopping one arcs.
  for (int c = 0; c < pathLength; ++c) {
    int x, y, slot = 0;
    cellXY(c, x, y);
    for (int k = 0; k < players; ++k) {
      const int i = (turn + 1 + k) % players;  // Whoever's turn it is draws on top.
      if (!active(i) || pos[i] != c || (phase == MOVING && i == turn)) continue;
      const int bob = i == turn && (phase == AWAIT_ROLL || phase == ROLLING) ? ((now / 200) % 2) : 0;
      drawMouse(x + 7 + (slot % 2) * 11, y + 8 + (slot / 2) * 9 - bob, colors[i]);
      ++slot;
    }
  }
  if (phase == MOVING) {
    int ax, ay, bx, by;
    cellXY(hopFrom, ax, ay); cellXY(hopTo, bx, by);
    const float u = constrain((int32_t)(now - hopStart) / 200.0f, 0.0f, 1.0f);
    const int mx = ax + (int)((bx - ax) * u) + cell / 2, my = ay + (int)((by - ay) * u) + cell / 2 - (int)(sinf(u * PI) * 8);
    drawMouse(mx, my, colors[turn], bx < ax ? -1 : 1);
  }
  if (cageDown || machineT >= tSlam) drawCage(214);  // The cage covers mice it caught.

  // Roll box and machine progress.
  const bool myRoll = phase == AWAIT_ROLL && seats[turn] == HUMAN;
  gameFrame.fillRoundRect(rollButton.x, rollButton.y, rollButton.w, rollButton.h, 8, myRoll ? colors[turn] : rgb(109,73,0));
  gameFrame.drawRoundRect(rollButton.x, rollButton.y, rollButton.w, rollButton.h, 8, TFT_WHITE);
  const int face = phase == ROLLING ? 1 + (now / 70) % 6 : die;
  drawDie(rollButton.x + 5, rollButton.y + 5, 28, face);
  gameFrame.setTextColor(myRoll && turn == 2 ? TFT_BLACK : TFT_WHITE);
  gameFrame.drawString("ROLL", rollButton.x + 39, rollButton.y + 12, 2);
  gameFrame.fillRoundRect(32, 194, 78, 18, 6, rgb(36,0,0));
  char progress[20];
  if (parts >= partCount) snprintf(progress, sizeof(progress), "TRAP READY!");
  else snprintf(progress, sizeof(progress), "MACHINE %d/%d", parts, partCount);
  gameFrame.setTextColor(parts >= partCount && (now / 300) % 2 ? rgb(255,73,0) : rgb(255,219,0));
  gameFrame.drawCentreString(progress, 71, 199, 1);

  if (message[0]) {
    gameFrame.fillRoundRect(34, 51, 252, 20, 9, rgb(36,0,0));
    gameFrame.drawRoundRect(34, 51, 252, 20, 9, messageColor);
    gameFrame.setTextColor(messageColor);
    gameFrame.drawCentreString(message, 160, 53, 2);
  }
  drawStatusBar();

  if (phase == ASK_FIRE) {
    int inTrapCount = 0;
    for (int i = 0; i < players; ++i) inTrapCount += active(i) && inTrap(pos[i]);
    gameFrame.fillRoundRect(60, 76, 200, 96, 12, rgb(36,0,0));
    gameFrame.drawRoundRect(60, 76, 200, 96, 12, rgb(255,73,0));
    gameFrame.setTextColor(rgb(255,219,0));
    gameFrame.drawCentreString("SPRING THE TRAP?", 160, 84, 2);
    char line[32];
    snprintf(line, sizeof(line), inTrapCount == 1 ? "1 MOUSE IN THE TRAP" : "%d MICE IN THE TRAP", inTrapCount);
    gameFrame.setTextColor(TFT_WHITE);
    gameFrame.drawCentreString(line, 160, 106, 2);
    drawPanelButton(fireYes, "SPRING IT!", rgb(182,0,0));
    drawPanelButton(fireNo, "NOT NOW", rgb(73,73,85));
  }
  if (phase == OVER) {
    gameFrame.fillRoundRect(40, 72, 240, 112, 12, rgb(36,0,0));
    gameFrame.drawRoundRect(40, 72, 240, 112, 12, colors[winner]);
    drawMouse(86, 96, colors[winner]);
    drawWedge(234, 96, 9);
    char line[32];
    snprintf(line, sizeof(line), "%s WINS!", names[winner]);
    gameFrame.setTextColor(colors[winner]);
    gameFrame.drawCentreString(line, 160, 86, 4);
    gameFrame.setTextColor(TFT_WHITE);
    gameFrame.drawCentreString(seats[winner] == CPU ? "The computer got the cheese." : "8 cheese! What a mouse!", 160, 114, 2);
    drawPanelButton(againButton, "PLAY AGAIN", rgb(0,146,0));
    drawPanelButton(menuButton, "GAME LIST", COLOR_PURPLE);
  }
  UiNavigation::draw();
}

void render(uint32_t now = millis()) {
  lastFrame = now;
  if (phase == SETUP) drawSetup(now);
  else drawBoard(now);
  gameFrame.pushSprite(0, 0);
}

// ---- Rules -----------------------------------------------------------------------------------
void setPhase(Phase p, uint32_t now) { phase = p; phaseAt = now; }

void startTurn(uint32_t now) {
  setPhase(AWAIT_ROLL, now);
  if (seats[turn] == HUMAN) say(colors[turn], "%s: TAP THE DIE TO ROLL", names[turn]);
  else say(colors[turn], "%s (COMPUTER) IS ROLLING", names[turn]);
}

void nextTurn(uint32_t now) {
  // A sprung cage lifts and the machine is ready to be rebuilt.
  if (cageDown) { cageDown = false; machineT = 0; }
  do turn = (turn + 1) % players; while (!active(turn));
  startTurn(now);
}

bool checkWin(uint32_t now) {
  for (int i = 0; i < players; ++i)
    if (active(i) && cheese[i] >= cheeseToWin) {
      winner = i;
      message[0] = 0;
      setPhase(OVER, now);
      bool humanPlaying = false, humanWon = seats[i] == HUMAN;
      for (int k = 0; k < players; ++k) humanPlaying |= seats[k] == HUMAN;
      GameAudio::play(humanWon || !humanPlaying ? GameAudio::Win : GameAudio::Lose);
      return true;
    }
  return false;
}

void show(uint32_t now) { if (!checkWin(now)) setPhase(SHOW, now); }

void beginMove(int steps, int dir, uint32_t now) {
  stepsLeft = steps; stepDir = dir;
  hopFrom = pos[turn];
  hopTo = (hopFrom + dir + pathLength) % pathLength;
  hopStart = now;
  setPhase(MOVING, now);
}

void fire(uint32_t now) {
  springer = turn;
  machineT = 0;
  fireStage = 0;
  for (bool &c : caught) c = false;
  say(rgb(255,73,0), "%s SPRINGS THE TRAP!", names[turn]);
  GameAudio::play(GameAudio::Warning);
  setPhase(FIRING, now);
}

// Computer: spring the trap only when it catches someone else and not itself.
bool cpuWantsToFire() {
  if (inTrap(pos[turn])) return false;
  for (int i = 0; i < players; ++i) if (i != turn && active(i) && inTrap(pos[i])) return true;
  return false;
}

void land(uint32_t now) {
  const int me = turn, p = pos[me];
  switch (path[p]) {
    case HOME: say(rgb(255,219,0), "%s REACHED THE CHEESE WHEEL!", names[me]); break;
    case CHEESE:
      ++cheese[me];
      say(rgb(255,219,0), "%s FOUND CHEESE! +1", names[me]);
      GameAudio::play(GameAudio::Feed);
      break;
    case BUILD:
      if (parts < partCount) {
        say(COLOR_MINT, "%s BUILT THE %s!", names[me], partNames[parts]);
        ++parts;
        GameAudio::play(GameAudio::Happy);
      } else {
        ++cheese[me];
        say(rgb(255,219,0), "MACHINE DONE: +1 CHEESE");
        GameAudio::play(GameAudio::Feed);
      }
      break;
    case ZIP:
    case OOPS:
      if (!chained) {
        chained = true;
        const bool zip = path[p] == ZIP;
        say(zip ? COLOR_MINT : COLOR_PINK, zip ? "ZOOM! AHEAD 3 SPACES" : "OOPS! BACK 3 SPACES");
        GameAudio::play(zip ? GameAudio::Start : GameAudio::Hurt);
        beginMove(3, zip ? 1 : -1, now + 500);
        phaseAt = now;
        return;
      }
      message[0] = 0;
      break;
    case STEAL: {
      int richest = -1;
      for (int i = 0; i < players; ++i)
        if (i != me && active(i) && cheese[i] > 0 && (richest < 0 || cheese[i] > cheese[richest])) richest = i;
      if (richest >= 0) {
        --cheese[richest]; ++cheese[me];
        say(rgb(219,109,255), "%s SNATCHED CHEESE FROM %s", names[me], names[richest]);
        GameAudio::play(GameAudio::Pop);
      } else say(rgb(219,109,255), "NO CHEESE TO SNATCH");
      break;
    }
    case TRIGGER:
      if (parts < partCount) { say(TFT_WHITE, "TRAP NOT BUILT YET (%d/%d)", parts, partCount); break; }
      if (seats[me] == HUMAN) { setPhase(ASK_FIRE, now); message[0] = 0; GameAudio::play(GameAudio::Warning); return; }
      if (cpuWantsToFire()) { fire(now); return; }
      say(TFT_WHITE, "%s LEAVES THE TRAP ALONE", names[me]);
      break;
    case PLAIN: if (!chained) say(colors[me], "%s MOVED %d", names[me], die); break;
  }
  show(now);
}

void finishFiring(uint32_t now) {
  char line[48];
  int n = snprintf(line, sizeof(line), "CAUGHT:");
  bool any = false;
  for (int i = 0; i < players; ++i) {
    if (!caught[i]) continue;
    any = true;
    const int lost = min(2, cheese[i]);
    cheese[i] -= lost;
    if (!caught[springer]) cheese[springer] += lost;
    n += snprintf(line + n, sizeof(line) - n, " %s", names[i]);
  }
  if (any) say(rgb(255,73,0), "%s", line);
  else say(TFT_WHITE, "MISSED! THE TRAP WAS EMPTY");
  parts = 0;  // The pieces scatter and must be built again.
  show(now);
}

void startGame(uint32_t now) {
  for (int i = 0; i < players; ++i) { pos[i] = 0; cheese[i] = 0; }
  parts = 0; machineT = 0; cageDown = false; winner = -1;
  turn = 0;
  while (!active(turn)) turn = (turn + 1) % players;
  GameAudio::play(GameAudio::Start);
  startTurn(now);
}

void roll(uint32_t now) {
  die = 1 + random(6);
  chained = false;
  message[0] = 0;
  GameAudio::play(GameAudio::Click);
  setPhase(ROLLING, now);
}

int navItems(const TouchButton **items) {
  switch (phase) {
    case SETUP:
      for (int i = 0; i < players; ++i) items[i] = &seatButtons[i];
      items[players] = &startButton;
      return players + 1;
    case AWAIT_ROLL:
      if (seats[turn] != HUMAN) return 0;
      items[0] = &rollButton;
      return 1;
    case ASK_FIRE: items[0] = &fireYes; items[1] = &fireNo; return 2;
    case OVER: items[0] = &againButton; items[1] = &menuButton; return 2;
    default: return 0;
  }
}
const TouchButton *backButton() { return phase == SETUP ? &setupBack : &exitButton; }

void update(uint32_t now, bool tapped, uint16_t x, uint16_t y) {
  if (phase == SETUP) {
    if (tapped) {
      if (setupBack.contains(x, y)) { drawGameList(); return; }
      for (int i = 0; i < players; ++i)
        if (seatButtons[i].contains(x, y)) { seats[i] = (Seat)((seats[i] + 1) % 3); GameAudio::play(GameAudio::Click); }
      int count = 0;
      for (int i = 0; i < players; ++i) count += active(i);
      if (startButton.contains(x, y) && count >= 2) startGame(now);
    }
    if (tapped || now - lastFrame >= 100) render(now);
    return;
  }
  if (tapped && exitButton.contains(x, y)) { drawGameList(); return; }

  const uint32_t elapsed = now - phaseAt;
  switch (phase) {
    case AWAIT_ROLL:
      if (seats[turn] == HUMAN ? tapped && rollButton.contains(x, y) : elapsed >= 900) roll(now);
      break;
    case ROLLING:
      if (elapsed >= 650) beginMove(die, 1, now);
      break;
    case MOVING:
      if ((int32_t)(now - hopStart) >= 200) {
        pos[turn] = hopTo;
        GameAudio::play(GameAudio::Pop);
        if (hopTo == 0 && stepDir > 0) {
          cheese[turn] += 2;
          GameAudio::play(GameAudio::Feed);
        }
        if (--stepsLeft > 0) {
          hopFrom = hopTo;
          hopTo = (hopFrom + stepDir + pathLength) % pathLength;
          hopStart = now;
        } else land(now);
      }
      break;
    case SHOW:
      if (elapsed >= (seats[turn] == HUMAN ? 1500u : 1300u)) nextTurn(now);
      break;
    case ASK_FIRE:
      if (seats[turn] != HUMAN) { if (cpuWantsToFire()) fire(now); else { say(TFT_WHITE, "LEFT THE TRAP ALONE"); show(now); } }
      else if (tapped && fireYes.contains(x, y)) fire(now);
      else if (tapped && fireNo.contains(x, y)) { say(TFT_WHITE, "%s LEAVES THE TRAP ALONE", names[turn]); show(now); }
      break;
    case FIRING: {
      machineT = elapsed / 1000.0f;
      // A sound for each part of the chain reaction as it happens.
      const float cues[] = {0.3f, tCar, tDominoes, tBoot, tSeesaw, tBucket, tSlam};
      const GameAudio::Effect sounds[] = {GameAudio::Click, GameAudio::Hit, GameAudio::Click, GameAudio::Pop,
                                          GameAudio::Hit, GameAudio::Spit, GameAudio::Crash};
      while (fireStage < 7 && machineT >= cues[fireStage]) {
        if (fireStage == 6) {
          cageDown = true;
          for (int i = 0; i < players; ++i) caught[i] = active(i) && inTrap(pos[i]);
        }
        GameAudio::play(sounds[fireStage++]);
      }
      if (machineT >= tDone) finishFiring(now);
      break;
    }
    case OVER:
      if (tapped && againButton.contains(x, y)) { startGame(now); break; }
      if (tapped && menuButton.contains(x, y)) { drawGameList(); return; }
      break;
    default: break;
  }
  if (tapped || now - lastFrame >= 40) render(now);
}
} // namespace CheeseChase

void beginCheeseChase() {
  GameAudio::stop();
  GameAudio::play(GameAudio::Click);
  gameState = CHEESE_CHASE;
  // A finished game goes back to choosing players; one in progress resumes.
  if (CheeseChase::phase == CheeseChase::OVER) CheeseChase::phase = CheeseChase::SETUP;
  CheeseChase::render();
}
