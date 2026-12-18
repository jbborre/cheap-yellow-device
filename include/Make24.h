#pragma once
#include <Preferences.h>
#include "GameAudio.h"
#include "GameGfx.h"

// Make 24: the classic arithmetic puzzle. Four numbers; use each one exactly
// once with + - x / to make 24. Tap a number, an operator, then another
// number: the two combine into a new card. Keep going until one card is left.
// Division keeps exact fractions, so 8 / (3 - 8/3) works.
//
// Every puzzle is checked by a solver before it's dealt. EASY puzzles have
// many answers without dividing; MEDIUM ones need only whole numbers; HARD
// ones use numbers up to 13 and have few answers, or need a fraction.
// PRACTICE counts a streak (HINT shows a first step, SKIP shows an answer);
// RUSH counts how many you solve in two minutes.
//
// Buttons: P0/P1 move between cards and operators, P2 picks, P3 undoes.
namespace Make24 {
using GameGfx::rgb;

enum Stage { MENU, PLAY, SOLVED, REVEAL, RUSH_OVER };
enum Mode { PRACTICE, RUSH };
enum Op : int8_t { NO_OP = -1, ADD, SUB, MUL, DIV };
const char *const levelNames[3] = {"EASY", "MEDIUM", "HARD"};
const uint16_t levelColors[3] = {rgb(0,182,73), rgb(255,146,0), rgb(219,36,73)};
constexpr uint32_t rushTime = 120000;

// ---- Exact fractions ----------------------------------------------------------------------
struct Q { int32_t n, d; };
int32_t gcd(int32_t a, int32_t b) { a = abs(a); b = abs(b); while (b) { const int32_t t = a % b; a = b; b = t; } return a ? a : 1; }
Q q(int32_t n, int32_t d = 1) {
  if (d < 0) { n = -n; d = -d; }
  const int32_t g = gcd(n, d);
  return {n / g, d / g};
}
bool apply(Q a, Q b, Op op, Q &out) {
  switch (op) {
    case ADD: out = q(a.n * b.d + b.n * a.d, a.d * b.d); return true;
    case SUB: out = q(a.n * b.d - b.n * a.d, a.d * b.d); return true;
    case MUL: out = q(a.n * b.n, a.d * b.d); return true;
    case DIV: if (!b.n) return false; out = q(a.n * b.d, a.d * b.n); return true;
    default: return false;
  }
}
bool is24(Q v) { return v.n == 24 && v.d == 1; }
void format(Q v, char *out, size_t size) {
  if (v.d == 1) snprintf(out, size, "%ld", (long)v.n);
  else snprintf(out, size, "%ld/%ld", (long)v.n, (long)v.d);
}

// ---- Solver ---------------------------------------------------------------------------------
// Tries every pair, every operation and every order. It counts the answers,
// how many avoid fractions and dividing, keeps one answer written out, and
// the first step of an answer (for hints).
struct Report {
  int total, wholeOnly, noDivide;
  char answer[64];
  bool haveAnswer, answerWhole;
  int8_t hintA, hintB, hintOp;
};
const char opChar[4] = {'+', '-', 'x', '/'};

void search(Q *v, char (*ex)[64], int n, bool fraction, bool divided, int depth, int8_t firstA, int8_t firstB, int8_t firstOp, Report &r) {
  if (n == 1) {
    if (!is24(v[0])) return;
    ++r.total;
    if (!fraction) ++r.wholeOnly;
    if (!divided) ++r.noDivide;
    // Keep an answer, preferring one with whole numbers all the way.
    if (!r.haveAnswer || (!fraction && !r.answerWhole)) {
      r.haveAnswer = true; r.answerWhole = !fraction;
      r.hintA = firstA; r.hintB = firstB; r.hintOp = firstOp;
      if (!ex) return;
      const char *e = ex[0];
      const size_t len = strlen(e);
      if (len >= 2 && e[0] == '(' && e[len - 1] == ')') { strncpy(r.answer, e + 1, len - 2); r.answer[len - 2] = 0; }
      else strcpy(r.answer, e);
    }
    return;
  }
  for (int i = 0; i < n; ++i)
    for (int j = 0; j < n; ++j) {
      if (i == j) continue;
      for (int op = 0; op < 4; ++op) {
        if ((op == ADD || op == MUL) && j < i) continue;  // Same answer either way round.
        Q result;
        if (!apply(v[i], v[j], (Op)op, result)) continue;
        Q next[4];
        char nextEx[4][64];
        int m = 0;
        for (int k = 0; k < n; ++k) if (k != i && k != j) { next[m] = v[k]; if (ex) strcpy(nextEx[m], ex[k]); ++m; }
        next[m] = result;
        if (ex) snprintf(nextEx[m], 64, "(%s %c %s)", ex[i], opChar[op], ex[j]);
        search(next, ex ? nextEx : nullptr, m + 1, fraction || result.d != 1, divided || op == DIV, depth + 1,
               depth ? firstA : i, depth ? firstB : j, depth ? firstOp : op, r);
      }
    }
}

// text: also write an answer out (slower; skip it when just checking).
Report solve(const Q *values, int n, bool text = true) {
  Report r = {};
  r.hintA = r.hintB = r.hintOp = -1;
  Q v[4];
  char ex[4][64];
  for (int i = 0; i < n; ++i) { v[i] = values[i]; format(values[i], ex[i], 64); }
  search(v, text ? ex : nullptr, n, false, false, 0, -1, -1, -1, r);
  return r;
}

// ---- Game state ---------------------------------------------------------------------------
Stage stage = MENU;
Mode mode = PRACTICE;
int level = 0;
Q cards[4];
bool present[4];
Q startCards[4];
struct Snapshot { Q cards[4]; bool present[4]; } history[3];
int historyCount = 0;
int pickA = -1, hintB = -1;
Op pickOp = NO_OP;
int solved = 0, streak = 0, hintsUsed = 0;
uint16_t bestStreak[3], bestRush[3];
uint32_t stageAt = 0, rushStart = 0, lastFrame = 0, messageUntil = 0;
const char *message = "";
char answer[64] = "";
bool newRecord = false;

const TouchButton backButton = {8, 4, 60, 25};
const TouchButton levelButtons[3] = {{20, 74, 88, 34}, {116, 74, 88, 34}, {212, 74, 88, 34}};
const TouchButton practiceButton = {20, 142, 136, 40};
const TouchButton rushButton = {164, 142, 136, 40};
const TouchButton cardButtons[4] = {{8, 36, 70, 82}, {86, 36, 70, 82}, {164, 36, 70, 82}, {242, 36, 70, 82}};
const TouchButton opButtons[4] = {{20, 126, 62, 42}, {94, 126, 62, 42}, {168, 126, 62, 42}, {242, 126, 62, 42}};
const TouchButton undoButton = {8, 198, 70, 36}, resetButton = {86, 198, 70, 36};
const TouchButton hintButton = {164, 198, 70, 36}, skipButton = {242, 198, 70, 36};
const TouchButton againButton = {40, 172, 112, 38}, menuButton = {168, 172, 112, 38};

void loadBest() {
  Preferences prefs;
  if (!prefs.begin("make24", true)) return;
  char key[8];
  for (int i = 0; i < 3; ++i) {
    snprintf(key, sizeof(key), "s%d", i); bestStreak[i] = prefs.getUShort(key, 0);
    snprintf(key, sizeof(key), "r%d", i); bestRush[i] = prefs.getUShort(key, 0);
  }
  prefs.end();
}
void saveBest() {
  Preferences prefs;
  if (!prefs.begin("make24", false)) return;
  char key[8];
  for (int i = 0; i < 3; ++i) {
    snprintf(key, sizeof(key), "s%d", i); prefs.putUShort(key, bestStreak[i]);
    snprintf(key, sizeof(key), "r%d", i); prefs.putUShort(key, bestRush[i]);
  }
  prefs.end();
}

// Deals four numbers that make 24, matching the level.
void deal() {
  for (int tries = 0; tries < 2000; ++tries) {
    Q v[4];
    for (int i = 0; i < 4; ++i) v[i] = q(random(1, level == 2 ? 14 : 10));
    const Report r = solve(v, 4, false);
    if (!r.total) continue;
    const bool fits = level == 0 ? r.noDivide >= 1 && r.wholeOnly >= 1 && r.total >= 8
                    : level == 1 ? r.wholeOnly >= 1
                    : r.total <= 6 || r.wholeOnly == 0;
    if (!fits && tries < 1999) continue;
    for (int i = 0; i < 4; ++i) { cards[i] = startCards[i] = v[i]; present[i] = true; }
    strcpy(answer, solve(v, 4).answer);
    break;
  }
  historyCount = 0;
  pickA = hintB = -1;
  pickOp = NO_OP;
  stage = PLAY;
  stageAt = millis();
}

int cardsLeft() {
  int n = 0;
  for (bool p : present) n += p;
  return n;
}

void flash(const char *text, uint32_t now, uint32_t ms = 1500) { message = text; messageUntil = now + ms; }

// ---- Drawing --------------------------------------------------------------------------------
void button(const TouchButton &b, const char *label, uint16_t fill, uint16_t edge = TFT_WHITE, uint8_t font = 2) {
  gameFrame.fillRoundRect(b.x + 2, b.y + 3, b.w, b.h, 9, TFT_BLACK);
  gameFrame.fillRoundRect(b.x, b.y, b.w, b.h, 9, fill);
  gameFrame.drawRoundRect(b.x, b.y, b.w, b.h, 9, edge);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawCentreString(label, b.x + b.w / 2, b.y + b.h / 2 - (font == 4 ? 11 : 7), font);
}

void freeCentered(const char *text, int cx, int y, uint16_t color) {
  gameFrame.setTextColor(color);
  gameFrame.drawString(text, cx - gameFrame.textWidth(text) / 2, y);
}

// + - x / drawn as shapes, so they look the same size and sit centered.
void drawOp(int op, int cx, int cy, uint16_t c) {
  switch (op) {
    case ADD: gameFrame.fillRect(cx - 9, cy - 2, 19, 5, c); gameFrame.fillRect(cx - 2, cy - 9, 5, 19, c); break;
    case SUB: gameFrame.fillRect(cx - 9, cy - 2, 19, 5, c); break;
    case MUL:
      gameFrame.drawWideLine(cx - 7, cy - 7, cx + 7, cy + 7, 4, c);
      gameFrame.drawWideLine(cx - 7, cy + 7, cx + 7, cy - 7, 4, c);
      break;
    case DIV:
      gameFrame.fillRect(cx - 9, cy - 2, 19, 5, c);
      gameFrame.fillCircle(cx, cy - 8, 3, c);
      gameFrame.fillCircle(cx, cy + 8, 3, c);
      break;
  }
}

void drawCard(int i, uint32_t now) {
  const TouchButton &b = cardButtons[i];
  if (!present[i]) {
    gameFrame.drawRoundRect(b.x, b.y, b.w, b.h, 10, rgb(36,54,109));
    return;
  }
  const bool picked = pickA == i, hinted = hintB == i && (now / 300) % 2;
  const bool win = stage == SOLVED;
  gameFrame.fillRoundRect(b.x + 3, b.y + 4, b.w, b.h, 10, TFT_BLACK);
  gameFrame.fillRoundRect(b.x, b.y, b.w, b.h, 10, win ? rgb(255,255,182) : TFT_WHITE);
  const uint16_t edge = picked ? COLOR_GOLD : hinted ? rgb(0,219,255) : levelColors[level];
  gameFrame.drawRoundRect(b.x, b.y, b.w, b.h, 10, edge);
  gameFrame.drawRoundRect(b.x + 1, b.y + 1, b.w - 2, b.h - 2, 9, edge);
  if (picked) gameFrame.drawRoundRect(b.x + 2, b.y + 2, b.w - 4, b.h - 4, 8, edge);
  // Little suit-like corner dots in the level's color.
  gameFrame.fillCircle(b.x + 9, b.y + 9, 3, levelColors[level]);
  gameFrame.fillCircle(b.x + b.w - 10, b.y + b.h - 10, 3, levelColors[level]);
  char text[16];
  format(cards[i], text, sizeof(text));
  const GFXfont *fonts[3] = {FSSB24, FSSB18, FSSB12};
  for (const GFXfont *f : fonts) {
    gameFrame.setFreeFont(f);
    if (gameFrame.textWidth(text) <= b.w - 8 || f == fonts[2]) break;
  }
  freeCentered(text, b.x + b.w / 2, b.y + b.h / 2 - gameFrame.fontHeight() / 2 + 2, cards[i].d == 1 ? rgb(18,18,54) : rgb(146,36,109));
  gameFrame.setFreeFont(NULL);
}

void drawHeader() {
  drawBackButton(backButton);
  gameFrame.setFreeFont(FSSBO12);
  freeCentered("MAKE 24", 160, 6, COLOR_GOLD);
  gameFrame.setFreeFont(NULL);
}

void drawMenu() {
  bands(0, 0, 320, 240, rgb(0,36,73), rgb(0,0,36), 8);
  drawHeader();
  gameFrame.setTextColor(rgb(182,219,255));
  gameFrame.drawCentreString("USE ALL FOUR NUMBERS, EACH ONCE,", 160, 36, 2);
  gameFrame.drawCentreString("WITH + - x / TO MAKE 24", 160, 52, 2);
  for (int i = 0; i < 3; ++i)
    button(levelButtons[i], levelNames[i], i == level ? levelColors[i] : rgb(36,36,73), i == level ? TFT_WHITE : rgb(73,73,109));
  char line[48];
  snprintf(line, sizeof(line), "BEST STREAK %d     BEST RUSH %d", bestStreak[level], bestRush[level]);
  gameFrame.setTextColor(COLOR_GOLD);
  gameFrame.drawCentreString(line, 160, 118, 2);
  button(practiceButton, "PRACTICE", rgb(0,109,170));
  button(rushButton, "2-MIN RUSH", rgb(146,36,170));
  gameFrame.setTextColor(rgb(146,182,219));
  gameFrame.drawCentreString("TAP A NUMBER, AN OPERATOR, THEN ANOTHER NUMBER", 160, 200, 1);
  gameFrame.drawCentreString("P0/P1 MOVE  P2 PICK  P3 UNDO", 160, 214, 1);
  UiNavigation::draw();
}

void drawPlay(uint32_t now) {
  bands(0, 0, 320, 240, rgb(0,36,73), rgb(0,0,36), 8);
  drawBackButton(backButton);
  char text[48];
  gameFrame.setTextColor(levelColors[level]);
  gameFrame.drawString(levelNames[level], 76, 4, 2);
  gameFrame.setTextColor(TFT_WHITE);
  if (mode == RUSH) {
    const uint32_t left = stage == RUSH_OVER ? 0 : rushTime - min(rushTime, now - rushStart);
    snprintf(text, sizeof(text), "SOLVED %d", solved);
    gameFrame.drawString(text, 140, 4, 2);
    snprintf(text, sizeof(text), "%lu:%02lu", (unsigned long)(left / 60000), (unsigned long)(left / 1000 % 60));
    gameFrame.setTextColor(left < 15000 && (now / 250) % 2 ? rgb(255,73,73) : COLOR_GOLD);
    gameFrame.drawRightString(text, 312, 0, 4);
  } else {
    snprintf(text, sizeof(text), "STREAK %d  BEST %d", streak, bestStreak[level]);
    gameFrame.drawRightString(text, 312, 4, 2);
  }
  for (int i = 0; i < 4; ++i) drawCard(i, now);
  for (int i = 0; i < 4; ++i) {
    const TouchButton &b = opButtons[i];
    const bool on = pickOp == i;
    gameFrame.fillRoundRect(b.x + 2, b.y + 3, b.w, b.h, 9, TFT_BLACK);
    gameFrame.fillRoundRect(b.x, b.y, b.w, b.h, 9, on ? COLOR_GOLD : rgb(36,73,146));
    gameFrame.drawRoundRect(b.x, b.y, b.w, b.h, 9, TFT_WHITE);
    drawOp(i, b.x + b.w / 2, b.y + b.h / 2, on ? rgb(36,18,0) : TFT_WHITE);
  }
  // A line of advice or news under the operators.
  const char *line = now < messageUntil ? message
                   : pickA < 0 ? "TAP A NUMBER" : pickOp == NO_OP ? "NOW AN OPERATOR" : "NOW ANOTHER NUMBER";
  if (stage == REVEAL) { snprintf(text, sizeof(text), "ONE WAY: %s", answer); line = text; }
  gameFrame.setTextColor(stage == REVEAL ? rgb(0,219,255) : now < messageUntil ? COLOR_GOLD : rgb(146,182,219));
  gameFrame.drawCentreString(line, 160, 177, 2);
  button(undoButton, "UNDO", rgb(73,73,109));
  button(resetButton, "RESET", rgb(73,73,109));
  button(hintButton, "HINT", rgb(0,109,146));
  button(skipButton, stage == REVEAL ? "NEXT" : "SKIP", stage == REVEAL ? rgb(0,146,73) : rgb(109,36,109));
  if (stage == SOLVED) {
    GameGfx::glow(160, 100, 60, COLOR_GOLD);
    gameFrame.setFreeFont(FSSB24);
    freeCentered("24!", 162, 82, TFT_BLACK);
    freeCentered("24!", 160, 80, rgb(255,73,0));
    gameFrame.setFreeFont(NULL);
  }
  if (stage == RUSH_OVER) {
    GameGfx::darkenRect(0, 32, 320, 208);
    gameFrame.fillRoundRect(30, 50, 260, 170, 14, rgb(0,18,54));
    gameFrame.drawRoundRect(30, 50, 260, 170, 14, COLOR_GOLD);
    gameFrame.setFreeFont(FSSB18);
    freeCentered("TIME'S UP!", 160, 62, COLOR_GOLD);
    gameFrame.setFreeFont(NULL);
    snprintf(text, sizeof(text), "YOU SOLVED %d", solved);
    gameFrame.setTextColor(TFT_WHITE);
    gameFrame.drawCentreString(text, 160, 106, 4);
    snprintf(text, sizeof(text), newRecord ? "NEW BEST FOR %s!" : "BEST ON %s: %d", levelNames[level], bestRush[level]);
    gameFrame.setTextColor(newRecord ? rgb(0,255,146) : rgb(182,182,219));
    gameFrame.drawCentreString(text, 160, 140, 2);
    button(againButton, "AGAIN", rgb(0,146,73));
    button(menuButton, "MENU", rgb(109,36,146));
  }
  UiNavigation::draw();
}

void render(uint32_t now = millis()) {
  lastFrame = now;
  if (stage == MENU) drawMenu();
  else drawPlay(now);
  gameFrame.pushSprite(0, 0);
}

// ---- Play -------------------------------------------------------------------------------------
void startGame(Mode m, uint32_t now) {
  mode = m;
  solved = streak = hintsUsed = 0;
  newRecord = false;
  rushStart = now;
  message = ""; messageUntil = 0;
  deal();
  GameAudio::play(GameAudio::Start);
}

void pushHistory() {
  if (historyCount == 3) { history[0] = history[1]; history[1] = history[2]; historyCount = 2; }
  Snapshot &s = history[historyCount++];
  memcpy(s.cards, cards, sizeof(cards));
  memcpy(s.present, present, sizeof(present));
}

void undo(uint32_t now) {
  if (!historyCount) return;
  const Snapshot &s = history[--historyCount];
  memcpy(cards, s.cards, sizeof(cards));
  memcpy(present, s.present, sizeof(present));
  pickA = hintB = -1; pickOp = NO_OP;
  GameAudio::play(GameAudio::Click);
}

void reset() {
  for (int i = 0; i < 4; ++i) { cards[i] = startCards[i]; present[i] = true; }
  historyCount = 0;
  pickA = hintB = -1; pickOp = NO_OP;
  GameAudio::play(GameAudio::Click);
}

void win(uint32_t now) {
  ++solved;
  ++streak;
  if (mode == PRACTICE && streak > bestStreak[level]) { bestStreak[level] = streak; saveBest(); }
  stage = SOLVED;
  stageAt = now;
  GameAudio::play(GameAudio::Win);
}

// The second number of a pair: combine it with the first.
void combine(int j, uint32_t now) {
  Q result;
  if (!apply(cards[pickA], cards[j], pickOp, result)) {
    flash("CAN'T DIVIDE BY ZERO", now);
    GameAudio::play(GameAudio::Hurt);
    pickOp = NO_OP;
    return;
  }
  pushHistory();
  cards[j] = result;
  present[pickA] = false;
  pickA = hintB = -1;
  pickOp = NO_OP;
  if (cardsLeft() == 1) {
    if (is24(result)) { win(now); return; }
    flash("NOT 24 - TRY UNDO OR RESET", now, 2500);
    GameAudio::play(GameAudio::Lose);
    return;
  }
  GameAudio::play(GameAudio::Pop);
}

void tapCard(int i, uint32_t now) {
  if (!present[i]) return;
  if (pickA == i) { pickA = -1; pickOp = NO_OP; GameAudio::play(GameAudio::Click); return; }
  if (pickA >= 0 && pickOp != NO_OP) { combine(i, now); return; }
  pickA = i;
  hintB = -1;
  GameAudio::play(GameAudio::Click);
}

void tapOp(int op) {
  if (pickA < 0) return;
  pickOp = pickOp == op ? NO_OP : (Op)op;
  GameAudio::play(GameAudio::Click);
}

// A hint picks the first number and operator of an answer from here, and
// blinks the number to use them on. From a dead end, it starts over.
void hint(uint32_t now) {
  Q v[4];
  int index[4], n = 0;
  for (int i = 0; i < 4; ++i) if (present[i]) { v[n] = cards[i]; index[n++] = i; }
  Report r = solve(v, n);
  if (!r.total) { reset(); for (int i = 0; i < 4; ++i) { v[i] = cards[i]; index[i] = i; } n = 4; r = solve(v, 4); flash("BACK TO THE START - THEN:", now); }
  if (!r.total || r.hintA < 0) return;
  pickA = index[r.hintA];
  pickOp = (Op)r.hintOp;
  hintB = index[r.hintB];
  ++hintsUsed;
  GameAudio::play(GameAudio::Happy);
}

void skip(uint32_t now) {
  if (mode == RUSH) { deal(); GameAudio::play(GameAudio::Click); return; }
  streak = 0;
  stage = REVEAL;
  GameAudio::play(GameAudio::Click);
}

void endRush(uint32_t now) {
  stage = RUSH_OVER;
  newRecord = solved > bestRush[level];
  if (newRecord) { bestRush[level] = solved; saveBest(); }
  GameAudio::play(GameAudio::Win);
}

// ---- Input --------------------------------------------------------------------------------
int navItems(const TouchButton **items) {
  int n = 0;
  if (stage == MENU) {
    for (int i = 0; i < 3; ++i) items[n++] = &levelButtons[i];
    items[n++] = &practiceButton; items[n++] = &rushButton;
  } else if (stage == RUSH_OVER) { items[n++] = &againButton; items[n++] = &menuButton; }
  else if (stage == PLAY || stage == REVEAL) {
    if (stage == PLAY) {
      for (int i = 0; i < 4; ++i) if (present[i]) items[n++] = &cardButtons[i];
      for (int i = 0; i < 4; ++i) items[n++] = &opButtons[i];
      items[n++] = &undoButton; items[n++] = &resetButton; items[n++] = &hintButton;
    }
    items[n++] = &skipButton;
  }
  return n;
}
const TouchButton *navBack() {
  if (stage == MENU) return &backButton;
  if (stage == RUSH_OVER) return &menuButton;
  if (stage == PLAY) return &undoButton;
  return nullptr;
}
int navContext() { return (int)stage * 3 + (stage == PLAY ? 4 - cardsLeft() : 0) % 3; }

void pause(uint32_t pausedFor) { rushStart += pausedFor; stageAt += pausedFor; messageUntil += pausedFor; }

void update(uint32_t now, bool tapped, uint16_t x, uint16_t y) {
  if (tapped && backButton.contains(x, y) && stage != RUSH_OVER) {
    if (stage == MENU) { drawGameList(); return; }
    stage = MENU;
    GameAudio::play(GameAudio::Click);
    render(now);
    return;
  }
  if (mode == RUSH && (stage == PLAY || stage == SOLVED) && now - rushStart >= rushTime) endRush(now);
  switch (stage) {
    case MENU:
      if (!tapped) break;
      for (int i = 0; i < 3; ++i) if (levelButtons[i].contains(x, y)) { level = i; GameAudio::play(GameAudio::Click); }
      if (practiceButton.contains(x, y)) startGame(PRACTICE, now);
      else if (rushButton.contains(x, y)) startGame(RUSH, now);
      break;
    case PLAY:
      if (!tapped) break;
      for (int i = 0; i < 4; ++i) if (cardButtons[i].contains(x, y)) tapCard(i, now);
      for (int i = 0; i < 4; ++i) if (opButtons[i].contains(x, y)) tapOp(i);
      if (undoButton.contains(x, y)) undo(now);
      else if (resetButton.contains(x, y)) reset();
      else if (hintButton.contains(x, y)) hint(now);
      else if (skipButton.contains(x, y)) skip(now);
      break;
    case SOLVED:
      if (now - stageAt > 1300) deal();  // A moment to enjoy it, then the next one.
      break;
    case REVEAL:
      if (tapped && skipButton.contains(x, y)) { deal(); GameAudio::play(GameAudio::Click); }
      break;
    case RUSH_OVER:
      if (!tapped) break;
      if (againButton.contains(x, y)) startGame(RUSH, now);
      else if (menuButton.contains(x, y)) { stage = MENU; GameAudio::play(GameAudio::Click); }
      break;
  }
  if (tapped || now - lastFrame >= (stage == MENU ? 500u : 100u)) render(now);
}
} // namespace Make24

void beginMake24() {
  GameAudio::stop();
  GameAudio::play(GameAudio::Click);
  gameState = MAKE_24;
  Make24::loadBest();
  if (Make24::stage == Make24::RUSH_OVER) Make24::stage = Make24::MENU;
  Make24::render();
}
