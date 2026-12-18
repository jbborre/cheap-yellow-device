#pragma once
#include "GameAudio.h"
#include "DamageLed.h"
#include "GameGfx.h"
#include "TickTockWords.h"

// Tick Tock Talk: a pass-around word game for two teams. Sit in a circle,
// alternating teams. Whoever holds the console describes the word on the
// screen, without saying it, until a teammate guesses; then they tap GOT IT
// and pass the console to the next player, on the other team. A hidden timer
// ticks faster and faster: whichever team is holding the console when the
// buzzer goes loses the round, and the other team scores. First to the
// target score wins.
//
// Buttons while playing: P2 GOT IT, P0 SKIP, P3 pause.
namespace TickTock {
using GameGfx::rgb;
using namespace TickTockWords;

enum Stage { THEMES, SETUP, READY, PLAYING, PAUSED, BUZZED, WINNER };
const uint16_t teamColors[2] = {rgb(0,109,219), rgb(255,109,0)};
const uint16_t teamDark[2] = {rgb(0,36,109), rgb(109,36,0)};
const char *const teamNames[2] = {"TEAM 1", "TEAM 2"};
const uint8_t targets[3] = {5, 7, 10};

Stage stage = THEMES;
int theme = 0, targetIndex = 1;
int scores[2] = {0, 0};
int holder = 0, starter = 0, roundNumber = 0;
uint16_t deck[maxWords];
int deckSize = 0, deckPos = 0;
const char *word = "";
uint32_t roundStart = 0, roundLength = 0, nextTick = 0, tickFlashAt = 0, lockUntil = 0, lastFrame = 0;
uint32_t pausedAt = 0;

const TouchButton backButton = {8, 6, 60, 25};
TouchButton themeButtons[themeCount];
const TouchButton targetButtons[3] = {{70, 74, 56, 32}, {132, 74, 56, 32}, {194, 74, 56, 32}};
const TouchButton startButton = {80, 194, 160, 38};
const TouchButton skipButton = {8, 190, 100, 44};
const TouchButton gotButton = {116, 190, 196, 44};
const TouchButton pauseButton = {280, 4, 36, 26};
const TouchButton resumeButton = {50, 150, 104, 38};
const TouchButton quitButton = {166, 150, 104, 38};
const TouchButton againButton = {30, 190, 124, 38};
const TouchButton themesButton = {166, 190, 124, 38};

// ---- Words -----------------------------------------------------------------------------
void shuffleDeck() {
  deckSize = min((int)themes[theme].count, maxWords);
  for (int i = 0; i < deckSize; ++i) deck[i] = i;
  for (int i = deckSize - 1; i > 0; --i) { const int j = random(i + 1); const uint16_t k = deck[i]; deck[i] = deck[j]; deck[j] = k; }
  deckPos = 0;
}

void nextWord() {
  if (deckPos >= deckSize) shuffleDeck();  // Used them all: shuffle and go again.
  word = themes[theme].words[deck[deckPos++]];
}

// ---- Drawing --------------------------------------------------------------------------
void button(const TouchButton &b, const char *label, uint16_t fill, uint8_t font = 2, uint16_t edge = TFT_WHITE) {
  gameFrame.fillRoundRect(b.x + 2, b.y + 3, b.w, b.h, 10, TFT_BLACK);
  gameFrame.fillRoundRect(b.x, b.y, b.w, b.h, 10, fill);
  gameFrame.drawRoundRect(b.x, b.y, b.w, b.h, 10, edge);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawCentreString(label, b.x + b.w / 2, b.y + b.h / 2 - (font == 4 ? 11 : 7), font);
}

void freeCentered(const char *text, int y, uint16_t color) {
  gameFrame.setTextColor(color);
  gameFrame.drawString(text, (320 - gameFrame.textWidth(text)) / 2, y);
}

// The word as big as it fits: largest font first, wrapped onto lines.
void drawWord(const char *text, int top, int bottom, uint16_t color) {
  const GFXfont *fonts[3] = {FSSB24, FSSB18, FSSB12};
  const int maxLines[3] = {2, 3, 4};
  char lines[4][48];
  for (int f = 0; f < 3; ++f) {
    gameFrame.setFreeFont(fonts[f]);
    int count = 0;
    bool fits = true;
    char current[48] = "";
    char buf[64];
    strncpy(buf, text, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = 0;
    for (char *token = strtok(buf, " "); token && fits; token = strtok(nullptr, " ")) {
      char trial[48];
      snprintf(trial, sizeof(trial), current[0] ? "%s %s" : "%s%s", current, token);
      if (gameFrame.textWidth(trial) <= 296) { strcpy(current, trial); continue; }
      if (!current[0] || gameFrame.textWidth(token) > 296 || count >= maxLines[f] - 1) { fits = false; break; }
      strcpy(lines[count++], current);
      strcpy(current, token);
    }
    if (!fits) continue;
    if (current[0]) strcpy(lines[count++], current);
    const int lineH = gameFrame.fontHeight();
    if (count * lineH > bottom - top + 8) continue;  // Too tall for the card.
    int y = (top + bottom) / 2 - count * lineH / 2;
    for (int i = 0; i < count; ++i, y += lineH) freeCentered(lines[i], y, color);
    gameFrame.setFreeFont(NULL);
    return;
  }
  gameFrame.setFreeFont(NULL);
  gameFrame.setTextColor(color);
  gameFrame.drawCentreString(text, 160, (top + bottom) / 2 - 7, 2);
}

void drawScoreLine(int y) {
  char text[32];
  snprintf(text, sizeof(text), "%d", scores[0]);
  gameFrame.setTextColor(teamColors[0]);
  gameFrame.drawRightString(teamNames[0], 140, y + 6, 2);
  gameFrame.drawCentreString(text, 152, y, 4);
  snprintf(text, sizeof(text), "%d", scores[1]);
  gameFrame.setTextColor(teamColors[1]);
  gameFrame.drawCentreString(text, 192, y, 4);
  gameFrame.drawString(teamNames[1], 204, y + 6, 2);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawCentreString("-", 172, y, 4);
}

// A little picture for each theme button.
void themeIcon(int i, int x, int y, uint16_t c) {
  switch (i) {
    case 0:  // A glowing blade.
      gameFrame.fillRect(x - 9, y + 4, 6, 3, rgb(146,146,146));
      gameFrame.drawWideLine(x - 3, y + 5, x + 10, y - 6, 3, c);
      gameFrame.drawLine(x - 3, y + 5, x + 10, y - 6, TFT_WHITE);
      break;
    case 1:  // A castle.
      gameFrame.fillRect(x - 8, y - 2, 16, 10, c);
      gameFrame.fillTriangle(x - 10, y - 2, x - 6, y - 10, x - 2, y - 2, c);
      gameFrame.fillTriangle(x + 2, y - 2, x + 6, y - 10, x + 10, y - 2, c);
      gameFrame.fillTriangle(x - 4, y - 2, x, y - 12, x + 4, y - 2, c);
      gameFrame.fillRect(x - 2, y + 3, 4, 5, rgb(0,0,54));
      break;
    case 2:  // A star.
      gameFrame.fillTriangle(x, y - 10, x - 4, y + 2, x + 4, y + 2, c);
      gameFrame.fillTriangle(x - 10, y - 3, x + 10, y - 3, x, y + 4, c);
      gameFrame.fillTriangle(x, y + 1, x - 8, y + 9, x - 3, y - 2, c);
      gameFrame.fillTriangle(x, y + 1, x + 8, y + 9, x + 3, y - 2, c);
      break;
    case 3:  // A film clapperboard.
      gameFrame.fillRect(x - 9, y - 2, 18, 11, c);
      gameFrame.fillRect(x - 9, y - 8, 18, 5, TFT_WHITE);
      for (int k = 0; k < 3; ++k) gameFrame.fillTriangle(x - 7 + k * 6, y - 8, x - 4 + k * 6, y - 8, x - 7 + k * 6, y - 3, rgb(36,36,36));
      break;
    default:  // A speech bubble.
      gameFrame.fillRoundRect(x - 10, y - 8, 20, 13, 4, c);
      gameFrame.fillTriangle(x - 5, y + 4, x + 1, y + 4, x - 6, y + 10, c);
      for (int k = -1; k <= 1; ++k) gameFrame.fillCircle(x + k * 5, y - 2, 1, rgb(0,0,54));
      break;
  }
}

void drawThemes() {
  bands(0, 0, 320, 240, rgb(36,0,73), rgb(0,0,36), 8);
  drawBackButton(backButton);
  gameFrame.setFreeFont(FSSBO12);
  freeCentered("TICK TOCK TALK", 6, COLOR_GOLD);
  gameFrame.setFreeFont(NULL);
  gameFrame.setTextColor(rgb(182,182,219));
  gameFrame.drawCentreString("PICK A THEME", 160, 32, 2);
  for (int i = 0; i < themeCount; ++i) {
    TouchButton &b = themeButtons[i];
    b = {40, (int16_t)(52 + i * 37), 240, 32};
    gameFrame.fillRoundRect(b.x + 2, b.y + 3, b.w, b.h, 10, TFT_BLACK);
    gameFrame.fillRoundRect(b.x, b.y, b.w, b.h, 10, rgb(0,0,54));
    gameFrame.drawRoundRect(b.x, b.y, b.w, b.h, 10, themes[i].color);
    themeIcon(i, b.x + 22, b.y + 16, themes[i].color);
    gameFrame.setTextColor(themes[i].color);
    gameFrame.drawCentreString(themes[i].name, b.x + b.w / 2 + 10, b.y + 5, 4);
  }
  UiNavigation::draw();
}

void drawSetup() {
  bands(0, 0, 320, 240, rgb(36,0,73), rgb(0,0,36), 8);
  drawBackButton(backButton);
  gameFrame.setTextColor(themes[theme].color);
  gameFrame.drawCentreString(themes[theme].name, 186, 8, 4);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawCentreString("PLAY TO", 160, 52, 2);
  for (int i = 0; i < 3; ++i) {
    char label[4];
    snprintf(label, sizeof(label), "%d", targets[i]);
    const bool on = i == targetIndex;
    button(targetButtons[i], label, on ? themes[theme].color : rgb(36,36,73), 4, on ? TFT_WHITE : rgb(109,109,146));
  }
  gameFrame.setTextColor(rgb(219,219,255));
  const char *rules[] = {"SIT IN A CIRCLE, TEAMS TAKING TURNS.", "DESCRIBE THE WORD - DON'T SAY IT!",
                         "WHEN YOUR TEAM GUESSES, TAP GOT IT", "AND PASS TO THE NEXT PLAYER.",
                         "HOLDING IT AT THE BUZZER? THE OTHER", "TEAM SCORES A POINT."};
  for (int i = 0; i < 6; ++i) gameFrame.drawCentreString(rules[i], 160, 116 + i * 12, 1);
  button(startButton, "START", rgb(0,146,73), 4);
  UiNavigation::draw();
}

void drawReady() {
  bands(0, 0, 320, 240, teamDark[holder], rgb(0,0,0), 8);
  gameFrame.setFreeFont(FSSB18);
  char line[32];
  snprintf(line, sizeof(line), "%s STARTS", teamNames[holder]);
  freeCentered(line, 26, teamColors[holder]);
  gameFrame.setFreeFont(NULL);
  snprintf(line, sizeof(line), "ROUND %d", roundNumber);
  gameFrame.setTextColor(rgb(182,182,219));
  gameFrame.drawCentreString(line, 160, 74, 2);
  drawScoreLine(100);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawCentreString("HAND THE CONSOLE TO SOMEONE ON", 160, 144, 2);
  snprintf(line, sizeof(line), "%s. KEEP THE SCREEN HIDDEN!", teamNames[holder]);
  gameFrame.drawCentreString(line, 160, 162, 2);
  button(startButton, "GO!", rgb(0,146,73), 4);
  UiNavigation::draw();
}

void drawPlaying(uint32_t now) {
  bands(0, 0, 320, 240, teamDark[holder], rgb(0,0,18), 6);
  // The border blinks with each tick, so the hurry is felt as well as heard.
  if (now - tickFlashAt < 80) {
    gameFrame.drawRect(0, 0, 320, 240, teamColors[holder]);
    gameFrame.drawRect(1, 1, 318, 238, teamColors[holder]);
  }
  char line[40];
  snprintf(line, sizeof(line), "%s IS DESCRIBING", teamNames[holder]);
  gameFrame.setTextColor(teamColors[holder]);
  gameFrame.drawString(line, 8, 10, 2);
  gameFrame.fillRoundRect(pauseButton.x, pauseButton.y, pauseButton.w, pauseButton.h, 6, rgb(0,0,54));
  gameFrame.fillRect(pauseButton.x + 12, pauseButton.y + 7, 4, 12, TFT_WHITE);
  gameFrame.fillRect(pauseButton.x + 20, pauseButton.y + 7, 4, 12, TFT_WHITE);
  // The word on a white card.
  gameFrame.fillRoundRect(6, 38, 308, 120, 14, TFT_WHITE);
  gameFrame.drawRoundRect(6, 38, 308, 120, 14, teamColors[holder]);
  drawWord(word, 44, 152, TFT_BLACK);
  gameFrame.setTextColor(rgb(182,182,219));
  gameFrame.drawCentreString(themes[theme].name, 160, 166, 1);
  gameFrame.drawCentreString("DON'T SAY THE WORD!", 160, 177, 1);
  button(skipButton, "SKIP", rgb(73,73,109), 4);
  button(gotButton, "GOT IT!", rgb(0,146,73), 4);
  UiNavigation::draw();
}

void drawPaused() {
  bands(0, 0, 320, 240, rgb(18,18,54), rgb(0,0,18), 6);
  gameFrame.setFreeFont(FSSB18);
  freeCentered("PAUSED", 40, TFT_WHITE);
  gameFrame.setFreeFont(NULL);
  gameFrame.setTextColor(rgb(182,182,219));
  gameFrame.drawCentreString("THE WORD IS HIDDEN AND", 160, 92, 2);
  gameFrame.drawCentreString("THE TIMER IS STOPPED", 160, 110, 2);
  button(resumeButton, "RESUME", rgb(0,109,170), 2);
  button(quitButton, "QUIT", rgb(146,0,85), 2);
  UiNavigation::draw();
}

void drawBuzzed() {
  const int scorer = 1 - holder;
  bands(0, 0, 320, 240, rgb(109,0,0), rgb(18,0,0), 8);
  gameFrame.setFreeFont(FSSB24);
  freeCentered("TIME'S UP!", 12, rgb(255,219,0));
  gameFrame.setFreeFont(NULL);
  char line[48];
  snprintf(line, sizeof(line), "%s WAS HOLDING IT", teamNames[holder]);
  gameFrame.setTextColor(teamColors[holder]);
  gameFrame.drawCentreString(line, 160, 60, 2);
  snprintf(line, sizeof(line), "+1 POINT FOR %s", teamNames[scorer]);
  gameFrame.setTextColor(teamColors[scorer]);
  gameFrame.drawCentreString(line, 160, 80, 4);
  gameFrame.setTextColor(rgb(219,182,182));
  gameFrame.drawCentreString("THE WORD WAS", 160, 112, 1);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawCentreString(word, 160, 124, 2);
  drawScoreLine(150);
  button(startButton, "NEXT ROUND", rgb(0,146,73), 2);
  UiNavigation::draw();
}

void drawWinner(uint32_t now) {
  const int win = scores[0] > scores[1] ? 0 : 1;
  bands(0, 0, 320, 240, teamDark[win], rgb(0,0,0), 8);
  // Confetti.
  for (int i = 0; i < 40; ++i) {
    const int x = (i * 73 + 11) % 320, y = (int)((i * 37 + now / 12) % 240);
    gameFrame.fillRect(x, y, 3, 3, i % 3 ? teamColors[win] : COLOR_GOLD);
  }
  gameFrame.setFreeFont(FSSB24);
  char line[32];
  snprintf(line, sizeof(line), "%s WINS!", teamNames[win]);
  freeCentered(line, 40, teamColors[win]);
  gameFrame.setFreeFont(NULL);
  drawScoreLine(110);
  gameFrame.setTextColor(rgb(219,219,255));
  gameFrame.drawCentreString(themes[theme].name, 160, 150, 2);
  button(againButton, "PLAY AGAIN", rgb(0,146,73), 2);
  button(themesButton, "THEMES", rgb(109,36,146), 2);
  UiNavigation::draw();
}

void render(uint32_t now = millis()) {
  lastFrame = now;
  switch (stage) {
    case THEMES: drawThemes(); break;
    case SETUP: drawSetup(); break;
    case READY: drawReady(); break;
    case PLAYING: drawPlaying(now); break;
    case PAUSED: drawPaused(); break;
    case BUZZED: drawBuzzed(); break;
    case WINNER: drawWinner(now); break;
  }
  gameFrame.pushSprite(0, 0);
}

// ---- Rounds ------------------------------------------------------------------------------
void startRound(uint32_t now) {
  stage = PLAYING;
  // The timer is hidden: anywhere from 45 to 75 seconds.
  roundLength = random(45000, 75001);
  roundStart = now;
  nextTick = now + 500;
  lockUntil = now + 400;
  nextWord();
  GameAudio::play(GameAudio::Start);
}

// Ticks speed up as the hidden timer runs down.
uint32_t tickGap(uint32_t elapsed) {
  const float f = (float)elapsed / roundLength;
  return f < 0.5f ? 700 : f < 0.75f ? 450 : f < 0.9f ? 260 : 140;
}

void buzz(uint32_t now) {
  stage = BUZZED;
  ++scores[1 - holder];
  GameAudio::play(GameAudio::Siren);
  DamageLed::flash(now);
  lockUntil = now + 1200;  // A moment so the buzzer's tap can't skip this screen.
}

void afterBuzz() {
  if (scores[1 - holder] >= targets[targetIndex]) { stage = WINNER; GameAudio::play(GameAudio::Win); return; }
  // The next round starts with the other team from last time.
  starter = 1 - starter;
  holder = starter;
  ++roundNumber;
  stage = READY;
}

void newMatch() {
  scores[0] = scores[1] = 0;
  starter = holder = random(2);
  roundNumber = 1;
  stage = READY;
}

// ---- Input -------------------------------------------------------------------------------
int navItems(const TouchButton **items) {
  int n = 0;
  switch (stage) {
    case THEMES: for (int i = 0; i < themeCount; ++i) items[n++] = &themeButtons[i]; break;
    case SETUP: for (int i = 0; i < 3; ++i) items[n++] = &targetButtons[i]; items[n++] = &startButton; break;
    case READY: case BUZZED: items[n++] = &startButton; break;
    case PAUSED: items[n++] = &resumeButton; items[n++] = &quitButton; break;
    case WINNER: items[n++] = &againButton; items[n++] = &themesButton; break;
    default: break;
  }
  return n;
}
const TouchButton *navBack() {
  switch (stage) {
    case THEMES: case SETUP: return &backButton;
    case PAUSED: return &resumeButton;
    case WINNER: return &themesButton;
    default: return nullptr;  // While playing, P3 pauses.
  }
}

void pause(uint32_t pausedFor) {
  if (stage == PLAYING) { roundStart += pausedFor; nextTick += pausedFor; }
  else if (stage == PAUSED) pausedAt += pausedFor;
}

void update(uint32_t now, bool tapped, uint16_t x, uint16_t y, uint8_t pressed) {
  switch (stage) {
    case THEMES:
      if (!tapped) break;
      if (backButton.contains(x, y)) { drawGameList(); return; }
      for (int i = 0; i < themeCount; ++i)
        if (themeButtons[i].contains(x, y)) { theme = i; shuffleDeck(); stage = SETUP; GameAudio::play(GameAudio::Click); }
      break;
    case SETUP:
      if (!tapped) break;
      if (backButton.contains(x, y)) { stage = THEMES; GameAudio::play(GameAudio::Click); }
      for (int i = 0; i < 3; ++i) if (targetButtons[i].contains(x, y)) { targetIndex = i; GameAudio::play(GameAudio::Click); }
      if (startButton.contains(x, y)) { newMatch(); GameAudio::play(GameAudio::Click); }
      break;
    case READY:
      if (tapped && startButton.contains(x, y)) startRound(now);
      break;
    case PLAYING: {
      const uint32_t elapsed = now - roundStart;
      if (elapsed >= roundLength) { buzz(now); break; }
      if ((int32_t)(now - nextTick) >= 0) {
        GameAudio::play(GameAudio::Click);
        tickFlashAt = now;
        nextTick = now + tickGap(elapsed);
      }
      if ((tapped && pauseButton.contains(x, y)) || (pressed & 8)) {
        stage = PAUSED; pausedAt = now; GameAudio::play(GameAudio::Click); break;
      }
      if ((int32_t)(now - lockUntil) < 0) break;
      if ((tapped && gotButton.contains(x, y)) || (pressed & 4)) {
        // Guessed: the other team takes over with a fresh word.
        holder = 1 - holder;
        nextWord();
        lockUntil = now + 500;
        GameAudio::play(GameAudio::Feed);
      } else if ((tapped && skipButton.contains(x, y)) || (pressed & 1)) {
        nextWord();
        lockUntil = now + 300;
        GameAudio::play(GameAudio::Pop);
      }
      break;
    }
    case PAUSED:
      if (!tapped) break;
      if (resumeButton.contains(x, y)) {
        // The time spent paused doesn't count.
        roundStart += now - pausedAt; nextTick += now - pausedAt;
        stage = PLAYING; lockUntil = now + 300;
        GameAudio::play(GameAudio::Click);
      } else if (quitButton.contains(x, y)) { stage = THEMES; GameAudio::play(GameAudio::Click); }
      break;
    case BUZZED:
      if (tapped && (int32_t)(now - lockUntil) >= 0 && startButton.contains(x, y)) { afterBuzz(); GameAudio::play(GameAudio::Click); }
      break;
    case WINNER:
      if (!tapped) break;
      if (againButton.contains(x, y)) { newMatch(); GameAudio::play(GameAudio::Click); }
      else if (themesButton.contains(x, y)) { stage = THEMES; GameAudio::play(GameAudio::Click); }
      break;
  }
  if (tapped || now - lastFrame >= (stage == PLAYING || stage == WINNER ? 40u : 250u)) render(now);
}
} // namespace TickTock

void beginTickTock() {
  GameAudio::stop();
  GameAudio::play(GameAudio::Click);
  gameState = TICK_TOCK;
  // Coming back mid-round: it waits, paused, with the word hidden.
  if (TickTock::stage == TickTock::PLAYING) { TickTock::stage = TickTock::PAUSED; TickTock::pausedAt = millis(); }
  TickTock::render();
}
