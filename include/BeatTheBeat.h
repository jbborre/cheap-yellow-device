#pragma once
#include <Preferences.h>
#include "GameAudio.h"
#include "GameGfx.h"

// Beat The Beat: a rhythm game. Notes slide down four lanes laid out like the
// console's buttons (green and yellow on the left, the speaker in the middle,
// red and black on the right). Press a lane's button as its note reaches the
// button at the bottom. Each note you hit plays its part of the tune, so you
// play the song; long notes are held.
//
// Hits build a combo, and the combo raises the score multiplier (up to x4).
// The beat meter in the middle drops with misses; on NORMAL and HARD the song
// stops if it runs out. EASY only has the notes on the beat; HARD scrolls
// faster and judges more strictly. Touch works too: tap the lane's button.
namespace BeatTheBeat {
using GameGfx::rgb;

enum Stage { MENU, PLAY, PAUSED, RESULTS };
enum Level { EASY, NORMAL, HARD };
enum Judge : uint8_t { NONE, PERFECT, GOOD, OK, MISS, WRONG };
const char *const levelNames[3] = {"EASY", "NORMAL", "HARD"};

// Lane i is played with button P<laneButton[i]>, left to right on the console.
const uint8_t laneButton[4] = {0, 1, 2, 3};
const int laneX[4] = {38, 102, 218, 282};
constexpr int laneHalf = 27, hitY = 204, topY = 18, centerX = 160;
const uint16_t laneColor[4] = {rgb(0,219,73), rgb(255,219,0), rgb(255,36,36), rgb(109,109,146)};
const uint16_t laneDark[4] = {rgb(0,36,18), rgb(36,36,0), rgb(54,0,0), rgb(18,18,36)};
const char *const buttonNames[4] = {"GREEN", "YELLOW", "RED", "BLACK"};

// Each song plays on a lit stage: backdrop colors, two sweeping spotlights,
// the crowd's light sticks, and hearts instead of twinkles for the K-pop song.
struct Theme { uint16_t top, bottom, beamA, beamB; bool hearts; };
const Theme themes[] = {
  {rgb(0,0,85), rgb(36,0,85), rgb(73,146,255), rgb(182,182,255), false},    // Calm: blue.
  {rgb(36,0,85), rgb(109,0,85), rgb(255,0,170), rgb(255,182,0), false},     // Party: magenta and gold.
  {rgb(54,0,0), rgb(109,36,0), rgb(255,109,0), rgb(255,36,36), false},      // Fire: orange and red.
  {rgb(36,0,85), rgb(146,0,85), rgb(0,219,255), rgb(255,73,170), true},     // K-pop: cyan and pink.
};

// Songs: notes as NAME+OCTAVE[:beats] (one beat if left out), R for a rest
// and T:bpm to change speed. Tunes are public domain, plus our own.
struct Song { const char *name, *by; uint8_t stars, theme; const char *notes; };
const Song songs[] = {
  {"TWINKLE TWINKLE", "TRADITIONAL", 1, 0,
   "T:104 C5 C5 G5 G5 A5 A5 G5:2 F5 F5 E5 E5 D5 D5 C5:2 G5 G5 F5 F5 E5 E5 D5:2 "
   "G5 G5 F5 F5 E5 E5 D5:2 C5 C5 G5 G5 A5 A5 G5:2 F5 F5 E5 E5 D5 D5 C5:2"},
  {"ODE TO JOY", "BEETHOVEN", 1, 0,
   "T:116 E5 E5 F5 G5 G5 F5 E5 D5 C5 C5 D5 E5 E5:1.5 D5:.5 D5:2 "
   "E5 E5 F5 G5 G5 F5 E5 D5 C5 C5 D5 E5 D5:1.5 C5:.5 C5:2 "
   "D5 D5 E5 C5 D5 E5:.5 F5:.5 E5 C5 D5 E5:.5 F5:.5 E5 D5 C5 D5 G4:2 "
   "E5 E5 F5 G5 G5 F5 E5 D5 C5 C5 D5 E5 D5:1.5 C5:.5 C5:2"},
  {"MARCHING SAINTS", "TRADITIONAL", 2, 1,
   "T:132 R C5 E5 F5 G5:4 R C5 E5 F5 G5:4 R C5 E5 F5 G5:2 E5:2 C5:2 E5:2 D5:4 "
   "R E5 E5 D5 C5:3 C5 E5:2 G5:2 G5 F5:3 R E5 F5 G5 E5:2 C5:2 D5:2 C5:4"},
  {"BEAT THE BEAT", "ORIGINAL", 2, 1,
   "T:126 E5:.5 E5:.5 G5:.5 E5:.5 A5:.5 E5:.5 B5 A5:.5 G5:.5 E5:.5 D5:.5 E5:2 "
   "E5:.5 E5:.5 G5:.5 E5:.5 A5:.5 E5:.5 B5 A5:.5 G5:.5 E5:.5 D5:.5 E5:2 "
   "G5:.5 G5:.5 A5:.5 G5:.5 B5:.5 A5:.5 G5 E5:.5 G5:.5 A5:.5 B5:.5 D6:2 "
   "B5 A5 G5 A5 B5:.5 B5:.5 B5 R:2 A5:.5 A5:.5 A5 G5 E5 D5:.5 E5:3.5 "
   "E5:.5 E5:.5 G5:.5 E5:.5 A5:.5 E5:.5 B5 A5:.5 G5:.5 E5:.5 D5:.5 E5:2 "
   "G5:.5 G5:.5 A5:.5 G5:.5 B5:.5 A5:.5 G5 E5:.5 G5:.5 A5:.5 B5:.5 E6:4"},
  {"MOUNTAIN KING", "GRIEG", 3, 2,
   "T:100 A4:.5 B4:.5 C5:.5 D5:.5 E5:.5 C5:.5 E5 D#5:.5 B4:.5 D#5 D5:.5 A#4:.5 D5 "
   "A4:.5 B4:.5 C5:.5 D5:.5 E5:.5 C5:.5 E5:.5 A5:.5 G5:.5 E5:.5 C5:.5 E5:.5 G5:2 "
   "T:125 A4:.5 B4:.5 C5:.5 D5:.5 E5:.5 C5:.5 E5 D#5:.5 B4:.5 D#5 D5:.5 A#4:.5 D5 "
   "A4:.5 B4:.5 C5:.5 D5:.5 E5:.5 C5:.5 E5:.5 A5:.5 G5:.5 E5:.5 C5:.5 E5:.5 G5:2 "
   "T:150 A4:.5 B4:.5 C5:.5 D5:.5 E5:.5 C5:.5 E5 D#5:.5 B4:.5 D#5 D5:.5 A#4:.5 D5 "
   "A4:.5 B4:.5 C5:.5 D5:.5 E5:.5 C5:.5 E5:.5 A5:.5 G5:.5 E5:.5 C5:.5 E5:.5 G5:2 "
   "T:175 A4:.5 B4:.5 C5:.5 D5:.5 E5:.5 C5:.5 E5 D#5:.5 B4:.5 D#5 D5:.5 A#4:.5 D5 "
   "A4:.5 B4:.5 C5:.5 D5:.5 E5:.5 C5:.5 E5:.5 A5:.5 G5:.5 E5:.5 C5:.5 E5:.5 A5:3"},
  {"CAN-CAN GALOP", "OFFENBACH", 3, 2,
   "T:150 C5:2 D5:.5 F5:.5 E5:.5 D5:.5 G5 G5 G5:.5 A5:.5 E5:.5 F5:.5 D5 D5 D5:.5 F5:.5 E5:.5 D5:.5 "
   "C5:.5 C6:.5 B5:.5 A5:.5 G5:.5 F5:.5 E5:.5 D5:.5 "
   "C5:2 D5:.5 F5:.5 E5:.5 D5:.5 G5 G5 G5:.5 A5:.5 E5:.5 F5:.5 D5 D5 D5:.5 F5:.5 E5:.5 D5:.5 "
   "C5:.5 G5:.5 D5:.5 E5:.5 C5:2 "
   "T:168 C5:2 D5:.5 F5:.5 E5:.5 D5:.5 G5 G5 G5:.5 A5:.5 E5:.5 F5:.5 D5 D5 D5:.5 F5:.5 E5:.5 D5:.5 "
   "C5:.5 C6:.5 B5:.5 A5:.5 G5:.5 F5:.5 E5:.5 D5:.5 "
   "C5:2 D5:.5 F5:.5 E5:.5 D5:.5 G5 G5 G5:.5 A5:.5 E5:.5 F5:.5 D5 D5 D5:.5 F5:.5 E5:.5 D5:.5 "
   "C5:.5 G5:.5 D5:.5 E5:.5 C5:2"},
  // Our own K-pop style tune: a chanted hook, a rising pre-chorus that stops
  // dead before the chorus drops, and an octave-jumping dance break.
  {"NEON HEARTBEAT", "K-POP ORIGINAL", 3, 3,
   "T:128 A5:.5 A5:.5 R:.5 A5:.5 G5:.5 E5:.5 G5 A5:.5 A5:.5 R:.5 C6:.5 B5:.5 G5:.5 A5 "
   "E5:.5 E5:.5 E5:.5 D5:.5 E5 G5 A5:.5 G5:.5 E5:.5 D5:.5 C5:2 "
   "E5:.5 E5:.5 E5:.5 D5:.5 E5 G5 A5:.5 B5:.5 C6:.5 B5:.5 A5:2 "
   "C5:.5 C5:.5 D5:.5 D5:.5 E5:.5 E5:.5 G5:.5 G5:.5 A5:.5 A5:.5 B5:.5 B5:.5 C6 D6 E6:2 R:2 "
   "A5 C6:.5 A5:.5 R:.5 G5:.5 E5 G5:.5 A5:.5 C6:.5 D6:.5 E6 D6:.5 C6:.5 "
   "A5 C6:.5 A5:.5 R:.5 G5:.5 E5 D5:.5 E5:.5 G5:.5 E5:.5 A5:2 "
   "A4:.5 A5:.5 A4:.5 A5:.5 G4:.5 G5:.5 E5 F4:.5 F5:.5 F4:.5 F5:.5 G4:.5 G5:.5 B5 "
   "A5 C6:.5 A5:.5 R:.5 G5:.5 E5 G5:.5 A5:.5 C6:.5 D6:.5 E6 D6:.5 C6:.5 "
   "A5 C6:.5 A5:.5 R:.5 G5:.5 E5 D6:.5 C6:.5 E6:.5 G6:.5 A6:2"},
};
constexpr int songCount = sizeof(songs) / sizeof(songs[0]);

constexpr int maxNotes = 240;
struct Note { int32_t t; uint16_t hold, hz, length; uint8_t lane, state; };  // state: 0 coming, 1 held, 2 done, 3 missed.
Note notes[maxNotes];
int noteCount = 0, firstLive = 0;
int32_t songEnd = 0;
struct Beat { int32_t t; bool bar; };
Beat beats[260];
int beatCount = 0;

Stage stage = MENU;
Level level = NORMAL;
int song = 0;
uint32_t startedAt = 0, pausedAt = 0, lastFrame = 0;
int32_t leadIn = 0, beatMs0 = 500;
uint32_t score = 0, holdScore = 0;
int combo = 0, maxCombo = 0, meter = 60;
int counts[6];
bool failed = false, newBest = false;
uint32_t best[songCount][3];
Judge laneJudge[4];
uint32_t laneJudgeAt[4], laneFlashAt[4], laneHitAt[4], laneMissAt[4];
uint8_t lastHeld = 0;

// ---- Effects ----------------------------------------------------------------------------
// Sparks fly from hit buttons, confetti falls on a great result, and hearts
// float up from perfect hits in the K-pop song.
enum SparkKind : uint8_t { SPARK, CONFETTI, HEART };
struct Spark { float x, y, vx, vy; uint16_t color, life; uint32_t born; SparkKind kind; };
constexpr int maxSparks = 96;
Spark sparks[maxSparks];
int sparkNext = 0;
uint32_t sparksAt = 0, holdSparkAt = 0;
// A big word across the stage for combo milestones.
char bannerText[16];
uint16_t bannerColor = 0;
uint32_t bannerAt = 0;
uint32_t shownScore = 0;
int beatIdx = 0;
// Results: when they came up, and how many stars have popped in so far.
uint32_t resultsAt = 0;
int starsShown = 0;
bool cheered = false;

const Theme &theme() { return themes[songs[song].theme]; }

void spark(float x, float y, float vx, float vy, uint16_t color, uint16_t life, uint32_t now, SparkKind kind = SPARK) {
  sparks[sparkNext] = {x, y, vx, vy, color, life, now, kind};
  sparkNext = (sparkNext + 1) % maxSparks;
}
// Sparks thrown upward from (x, y).
void burst(int x, int y, uint16_t color, int count, uint32_t now, float power = 1) {
  for (int i = 0; i < count; ++i) {
    const float a = PI * (1.1f + 0.8f * random(1000) / 1000.0f);
    const float v = power * (0.08f + 0.17f * random(1000) / 1000.0f);
    spark(x, y, cosf(a) * v, sinf(a) * v, i % 3 ? color : TFT_WHITE, 300 + random(300), now);
  }
}
void clearSparks() { for (Spark &s : sparks) s.life = 0; }
void stepSparks(uint32_t now) {
  const float dt = (float)min<uint32_t>(50, now - sparksAt);
  sparksAt = now;
  for (Spark &s : sparks) {
    if (!s.life || now - s.born >= s.life) continue;
    s.x += s.vx * dt;
    s.y += s.vy * dt;
    if (s.kind == CONFETTI) s.x += sinf((now + s.born) / 180.0f) * 0.02f * dt;
    else if (s.kind == SPARK) s.vy += 0.0006f * dt;
    if (s.y > 245 || s.y < -10) s.life = 0;
  }
}
void banner(const char *text, uint16_t color, uint32_t now) {
  snprintf(bannerText, sizeof(bannerText), "%s", text);
  bannerColor = color;
  bannerAt = now;
}

const TouchButton backButton = {8, 4, 60, 25};
TouchButton songButtons[songCount];
const TouchButton levelButton = {8, 202, 124, 32};
const TouchButton pauseButton = {288, 0, 32, 18};
const TouchButton resumeButton = {50, 140, 104, 38}, quitButton = {166, 140, 104, 38};
const TouchButton retryButton = {40, 196, 112, 36}, songsButton = {168, 196, 112, 36};

// ---- Songs ------------------------------------------------------------------------------
int noteNumber(const char *&p) {
  static const int8_t base[7] = {9, 11, 0, 2, 4, 5, 7};  // A B C D E F G
  int n = base[*p++ - 'A'];
  if (*p == '#') { ++n; ++p; } else if (*p == 'b') { --n; ++p; }
  const int octave = *p++ - '0';
  return n + (octave + 1) * 12;  // MIDI number: C4 is 60.
}

// Turns a song's text into timed notes for the chosen level, with lanes
// picked by pitch: low notes on the left, high notes on the right.
void loadSong() {
  const char *p = songs[song].notes;
  float bpm = 120, beat = 0;
  int32_t t = 0;
  noteCount = beatCount = 0;
  int midi[maxNotes];
  bool first = true;
  while (*p) {
    while (*p == ' ') ++p;
    if (!*p) break;
    if (*p == 'T') { p += 2; bpm = strtof(p, (char **)&p); if (first) beatMs0 = (int32_t)(60000 / bpm); continue; }
    const bool rest = *p == 'R';
    int m = 0;
    if (rest) ++p; else m = noteNumber(p);
    float span = 1;
    if (*p == ':') { ++p; span = strtof(p, (char **)&p); }
    const int32_t len = (int32_t)(span * 60000 / bpm);
    // Beat lines, for the eye.
    for (float b = ceilf(beat - 0.001f); b < beat + span - 0.001f && beatCount < 260; b += 1) {
      beats[beatCount++] = {t + (int32_t)((b - beat) * 60000 / bpm), ((int)lroundf(b)) % 4 == 0};
    }
    if (!rest && noteCount < maxNotes) {
      const bool onBeat = fabsf(beat - roundf(beat)) < 0.01f;
      if (level != EASY || onBeat) {
        Note &n = notes[noteCount];
        n.t = t;
        n.length = (uint16_t)min<int32_t>(len, 60000);
        // Notes of two beats or more are held, ending a little early.
        n.hold = span >= 2 ? (uint16_t)(len - 60000 / bpm / 2) : 0;
        n.hz = (uint16_t)(440.0f * powf(2, (m - 69) / 12.0f));
        n.state = 0;
        midi[noteCount] = m;
        ++noteCount;
      }
    }
    first = false;
    t += len;
    beat += span;
  }
  songEnd = t;
  // Lanes by pitch, balanced by how often each pitch comes up: a note's lane
  // is where its pitch falls among all the song's notes, low to high.
  for (int i = 0; i < noteCount; ++i) {
    int below = 0, same = 0;
    for (int k = 0; k < noteCount; ++k) { below += midi[k] < midi[i]; same += midi[k] == midi[i]; }
    notes[i].lane = (uint8_t)min(3, (below * 2 + same) * 2 / max(1, noteCount));
  }
}

// ---- Timing -----------------------------------------------------------------------------
int32_t songTime(uint32_t now) { return (int32_t)(now - startedAt) - leadIn; }
// How fast notes slide, in pixels per millisecond, and the timing windows.
float scrollSpeed() { return level == EASY ? 0.11f : level == NORMAL ? 0.14f : 0.19f; }
int32_t window(Judge j) {
  const int32_t base[3] = {45, 90, 140};
  const int32_t w = base[j - PERFECT];
  return level == HARD ? w * 3 / 4 : w;
}
// Buttons are read every frame and debounced, so a press is seen a little late.
constexpr int32_t buttonLag = 30, touchLag = 15;

int multiplier() { return min(4, 1 + combo / 10); }

void judge(int lane, Judge j, uint32_t now) {
  laneJudge[lane] = j;
  laneJudgeAt[lane] = now;
  ++counts[j];
  if (j == MISS || j == WRONG) {
    combo = 0;
    meter -= j == MISS ? 8 : 4;
    laneMissAt[lane] = now;
    if (meter <= 0 && level != EASY) { meter = 0; failed = true; }
    meter = max(meter, 0);
    return;
  }
  const int before = multiplier();
  ++combo;
  maxCombo = max(maxCombo, combo);
  if (multiplier() > before) {
    const char *const words[] = {"", "", "x2!", "x3!", "x4  ON FIRE!"};
    banner(words[multiplier()], multiplier() == 4 ? rgb(255,146,0) : rgb(0,219,255), now);
  } else if (combo % 50 == 0) {
    char text[16];
    snprintf(text, sizeof(text), "%d COMBO!", combo);
    banner(text, COLOR_GOLD, now);
  }
  score += (j == PERFECT ? 100 : j == GOOD ? 70 : 40) * multiplier();
  meter = min(100, meter + 3);
}

void press(int lane, uint32_t now, int32_t lag) {
  const int32_t t = songTime(now) - lag;
  if (t < -window(OK)) return;  // Still counting in.
  int pick = -1;
  int32_t gap = 1 << 30;
  for (int i = firstLive; i < noteCount; ++i) {
    const Note &n = notes[i];
    if (n.t - t > window(OK)) break;
    if (n.state || n.lane != lane) continue;
    const int32_t g = abs(n.t - t);
    if (g <= window(OK) && g < gap) { gap = g; pick = i; }
  }
  laneFlashAt[lane] = now;
  if (pick < 0) { judge(lane, WRONG, now); GameAudio::note(110, 70); return; }
  Note &n = notes[pick];
  const Judge j = gap <= window(PERFECT) ? PERFECT : gap <= window(GOOD) ? GOOD : OK;
  judge(lane, j, now);
  laneHitAt[lane] = now;
  burst(laneX[lane], hitY - 8, laneColor[lane], j == PERFECT ? 14 : j == GOOD ? 9 : 5, now, j == PERFECT ? 1.3f : 1);
  if (j == PERFECT && theme().hearts) spark(laneX[lane], hitY - 26, 0, -0.07f, theme().beamB, 900, now, HEART);
  n.state = n.hold ? 1 : 2;
  GameAudio::note(n.hz, n.hold ? n.hold : (uint16_t)max(80, n.length * 9 / 10));
}

void startSong(uint32_t now) {
  loadSong();
  firstLive = 0;
  score = holdScore = 0;
  combo = maxCombo = 0;
  meter = 60;
  memset(counts, 0, sizeof(counts));
  memset(laneJudge, 0, sizeof(laneJudge));
  failed = newBest = false;
  memset(laneHitAt, 0, sizeof(laneHitAt));
  memset(laneMissAt, 0, sizeof(laneMissAt));
  clearSparks();
  bannerAt = 0;
  shownScore = 0;
  beatIdx = 0;
  leadIn = beatMs0 * 4;  // Four clicks to count in.
  startedAt = now;
  lastHeld = 0;
  stage = PLAY;
  GameAudio::stop();
}

int stars() {
  if (failed) return 0;
  const int total = max(1, noteCount);
  const float acc = (counts[PERFECT] + counts[GOOD] * 0.7f + counts[OK] * 0.4f) / total;
  return acc >= 0.95f ? 5 : acc >= 0.85f ? 4 : acc >= 0.7f ? 3 : acc >= 0.5f ? 2 : 1;
}

void loadBest() {
  Preferences prefs;
  if (!prefs.begin("beat", true)) return;
  char key[8];
  for (int s = 0; s < songCount; ++s)
    for (int l = 0; l < 3; ++l) { snprintf(key, sizeof(key), "b%d%d", s, l); best[s][l] = prefs.getUInt(key, 0); }
  prefs.end();
}

void finish(uint32_t now) {
  stage = RESULTS;
  GameAudio::stop();
  clearSparks();
  resultsAt = now;
  starsShown = 0;
  cheered = false;
  if (!failed && score > best[song][level]) {
    best[song][level] = score;
    newBest = true;
    Preferences prefs;
    if (prefs.begin("beat", false)) {
      char key[8];
      snprintf(key, sizeof(key), "b%d%d", song, level);
      prefs.putUInt(key, score);
      prefs.end();
    }
  }
  // A win plays its stars as they pop in; see update().
  if (failed) GameAudio::play(GameAudio::Lose);
}

// One frame of play: count-in clicks, presses, held notes and misses.
void play(uint32_t now, bool touching, bool tapped, uint16_t x, uint16_t y, uint8_t held) {
  const int32_t t = songTime(now);
  // Count-in clicks on the beat.
  static int lastCount = -1;
  if (t < 0) {
    const int count = (int)((t + leadIn) / beatMs0);
    if (count != lastCount && count < 4) { lastCount = count; GameAudio::play(GameAudio::Click); }
  } else lastCount = -1;
  // Which lanes are down: buttons, or a finger on the lane near the bottom.
  uint8_t down = 0, touchDown = 0;
  for (int i = 0; i < 4; ++i) if (held & (1 << laneButton[i])) down |= 1 << i;
  if (touching && y > 140)
    for (int i = 0; i < 4; ++i) if (abs((int)x - laneX[i]) <= laneHalf + 4) touchDown |= 1 << i;
  const uint8_t fresh = (down & ~lastHeld) | (tapped ? touchDown : 0);
  for (int i = 0; i < 4; ++i)
    if (fresh & (1 << i)) press(i, now, (down & ~lastHeld & (1 << i)) ? buttonLag : touchLag);
  const uint8_t holding = down | touchDown;
  lastHeld = down;
  // Held notes: points while held, and the tune stops if let go early.
  for (int i = firstLive; i < noteCount; ++i) {
    Note &n = notes[i];
    if (n.t > t) break;
    if (n.state != 1) continue;
    if (t >= n.t + n.hold) { n.state = 2; score += 50 * multiplier(); continue; }
    if (!(holding & (1 << n.lane))) { n.state = 2; GameAudio::note(0, 0); continue; }
    if (now - holdSparkAt >= 30) spark(laneX[n.lane] + random(-8, 9), hitY - 14, (random(21) - 10) / 200.0f, -0.1f - random(10) / 100.0f, GameGfx::lighter(laneColor[n.lane]), 260, now);
    holdScore += multiplier();
    if (holdScore >= 10) { score += holdScore / 10 * 5; holdScore %= 10; }
  }
  // Notes that slid past without a press.
  for (int i = firstLive; i < noteCount; ++i) {
    Note &n = notes[i];
    if (n.t - t > 0) break;
    if (n.state == 0 && t - n.t > window(OK)) { n.state = 3; judge(n.lane, MISS, now); }
  }
  if (now - holdSparkAt >= 30) holdSparkAt = now;
  while (firstLive < noteCount && notes[firstLive].state >= 2 && t - notes[firstLive].t > 400) ++firstLive;
  if (failed) { finish(now); return; }
  if (t > songEnd + 1500) finish(now);
}

// ---- Drawing ----------------------------------------------------------------------------
void button(const TouchButton &b, const char *label, uint16_t fill) {
  gameFrame.fillRoundRect(b.x + 2, b.y + 3, b.w, b.h, 9, TFT_BLACK);
  gameFrame.fillRoundRect(b.x, b.y, b.w, b.h, 9, fill);
  gameFrame.drawRoundRect(b.x, b.y, b.w, b.h, 9, TFT_WHITE);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawCentreString(label, b.x + b.w / 2, b.y + b.h / 2 - 7, 2);
}

// A round console button: lit when pressed.
void drawButtonCap(int x, int y, int r, int lane, bool lit) {
  gameFrame.fillCircle(x, y + 3, r, rgb(36,0,0));
  gameFrame.fillCircle(x, y, r, lit ? GameGfx::lighter(laneColor[lane]) : laneColor[lane]);
  gameFrame.fillCircle(x - r / 3, y - r / 3, max(2, r / 4), lit ? TFT_WHITE : GameGfx::lighter(laneColor[lane]));
  gameFrame.drawCircle(x, y, r, lane == 3 ? TFT_WHITE : TFT_BLACK);
  if (lit) GameGfx::glow(x, y, r + 10, laneColor[lane]);
}

// The speaker grille between the two pairs of buttons.
void drawSpeaker(int x, int y, int r) {
  gameFrame.fillCircle(x, y, r, rgb(146,18,0));
  gameFrame.drawCircle(x, y, r, rgb(255,73,36));
  for (int k = -r + 4; k < r - 2; k += 4) {
    const int h = (int)sqrtf((float)(r * r - k * k)) - 2;
    gameFrame.drawLine(x + k - h / 3, y + h, x + k + h / 3, y - h, rgb(73,0,0));
  }
}

void drawGem(int x, int y, int lane) {
  GameGfx::glow(x, y, 16, laneColor[lane]);
  gameFrame.fillCircle(x, y + 2, 11, TFT_BLACK);
  gameFrame.fillCircle(x, y, 11, laneColor[lane]);
  gameFrame.fillCircle(x, y, 7, GameGfx::lighter(laneColor[lane]));
  gameFrame.fillCircle(x - 3, y - 3, 2, TFT_WHITE);
  gameFrame.drawCircle(x, y, 11, lane == 3 ? TFT_WHITE : TFT_BLACK);
}

void drawHeart(int x, int y, int r, uint16_t color) {
  gameFrame.fillCircle(x - r, y, r, color);
  gameFrame.fillCircle(x + r, y, r, color);
  gameFrame.fillTriangle(x - r * 2, y + 1, x + r * 2, y + 1, x, y + r * 3, color);
}

void drawStar(int x, int y, float r, uint16_t color) {
  int px[10], py[10];
  for (int k = 0; k < 10; ++k) {
    const float a = -PI / 2 + k * PI / 5, d = k % 2 ? r * 0.45f : r;
    px[k] = x + (int)lroundf(cosf(a) * d);
    py[k] = y + (int)lroundf(sinf(a) * d);
  }
  for (int k = 0; k < 10; ++k) gameFrame.fillTriangle(x, y, px[k], py[k], px[(k + 1) % 10], py[(k + 1) % 10], color);
}

void drawSparks(uint32_t now) {
  for (int i = 0; i < maxSparks; ++i) {
    const Spark &s = sparks[i];
    const uint32_t age = now - s.born;
    if (!s.life || age >= s.life) continue;
    const int x = (int)s.x, y = (int)s.y;
    if (s.kind == CONFETTI) {
      const bool wide = (now / 120 + i) % 2;
      gameFrame.fillRect(x, y, wide ? 4 : 2, wide ? 2 : 4, s.color);
    } else if (s.kind == HEART) {
      drawHeart(x, y, age * 3 < s.life * 2 ? 3 : 2, age * 3 < s.life * 2 ? s.color : GameGfx::darker(s.color));
    } else {
      const bool young = age * 2 < s.life;
      gameFrame.fillRect(x, y, young ? 2 : 1, young ? 2 : 1, age * 4 < s.life * 3 ? s.color : GameGfx::darker(s.color));
    }
  }
}

// How far into the current beat the song is (0 on the beat, nearly 1 just
// before the next), and whether that beat starts a bar.
float beatPhase(int32_t t, bool &bar) {
  if (t < 0) {
    const int32_t c = max<int32_t>(0, t + leadIn);
    bar = c / beatMs0 == 0;
    return (float)(c % beatMs0) / beatMs0;
  }
  bar = false;
  if (!beatCount) return 1;
  if (beatIdx >= beatCount || beats[beatIdx].t > t) beatIdx = 0;
  while (beatIdx + 1 < beatCount && beats[beatIdx + 1].t <= t) ++beatIdx;
  const int32_t len = beatIdx + 1 < beatCount ? beats[beatIdx + 1].t - beats[beatIdx].t : beatMs0;
  bar = beats[beatIdx].bar;
  return min(1.0f, (float)(t - beats[beatIdx].t) / max<int32_t>(1, len));
}

// A spotlight from (x0, top) to (x1, bottom), widening as it goes down.
void drawBeam(int x0, int x1, uint16_t color) {
  const uint8_t c = GameGfx::pack(color);
  for (int y = topY; y < 240; ++y) {
    const int f = y - topY, x = x0 + (x1 - x0) * f / (240 - topY), half = 2 + f / 6;
    GameGfx::screenSpan(x - half, x + half, y, c);
  }
}

// The crowd along the front of the stage, waving light sticks to the beat.
void drawCrowd(float pulse, int32_t t) {
  const Theme &th = theme();
  for (int i = 0; i < 22; ++i) {
    const int x = i * 15 + (i * 7) % 5, head = 230 + (i * 5) % 4;
    if (i % 2 == 0) {
      const int sway = (int)(4 * sinf((float)t * PI / (beatMs0 * 2) + i)), bob = (int)(4 * pulse);
      const int sx = x + 5 + sway, sy = 214 - bob;
      const uint16_t c = (i / 2) % 2 ? th.beamA : th.beamB;
      gameFrame.drawLine(x + 2, head + 3, sx, sy + 6, TFT_BLACK);
      gameFrame.drawLine(x + 3, head + 3, sx + 1, sy + 6, TFT_BLACK);
      GameGfx::glow(sx, sy + 2, 7, c);
      gameFrame.fillRect(sx - 1, sy, 3, 6, GameGfx::lighter(c));
    }
    gameFrame.fillCircle(x, head + 12, 9, TFT_BLACK);
    gameFrame.fillCircle(x, head, 5, TFT_BLACK);
  }
}

void drawMenu() {
  bands(0, 0, 320, 240, rgb(54,0,73), rgb(0,0,36), 8);
  const uint32_t now = millis();
  drawBackButton(backButton);
  gameFrame.setFreeFont(FSSBO12);
  gameFrame.setTextColor(rgb(109,0,85));
  gameFrame.drawString("BEAT THE BEAT", 86, 8);
  gameFrame.setTextColor(COLOR_GOLD);
  gameFrame.drawString("BEAT THE BEAT", 84, 6);
  gameFrame.setFreeFont(NULL);
  // A little equalizer dancing next to the title.
  for (int i = 0; i < 8; ++i) {
    const int h = 3 + (int)(16 * fabsf(sinf(now / 170.0f + i * 0.9f) * sinf(now / 410.0f + i * 1.7f)));
    for (int y = 0; y < h; y += 3)
      gameFrame.fillRect(250 + i * 8, 27 - y, 6, 2, y < 6 ? rgb(0,219,73) : y < 12 ? rgb(255,219,0) : rgb(255,36,109));
  }
  char text[24];
  for (int i = 0; i < songCount; ++i) {
    TouchButton &b = songButtons[i];
    b = {8, (int16_t)(32 + i * 24), 304, 22};
    const bool on = i == song;
    const Theme &th = themes[songs[i].theme];
    gameFrame.fillRoundRect(b.x, b.y, b.w, b.h, 8, on ? rgb(73,36,109) : rgb(18,18,54));
    // The selected song's border shimmers in its stage colors.
    gameFrame.drawRoundRect(b.x, b.y, b.w, b.h, 8, on ? ((now / 250) % 2 ? th.beamA : th.beamB) : rgb(73,73,109));
    gameFrame.fillRect(b.x + 4, b.y + 5, 3, b.h - 10, th.beamA);
    gameFrame.setTextColor(TFT_WHITE);
    gameFrame.drawString(songs[i].name, b.x + 12, b.y + 3, 2);
    gameFrame.setTextColor(rgb(146,146,182));
    gameFrame.drawString(songs[i].by, b.x + 150, b.y + 7, 1);
    for (int s = 0; s < 3; ++s) gameFrame.fillCircle(b.x + 240 + s * 8, b.y + 11, 3, s < songs[i].stars ? COLOR_GOLD : rgb(54,54,73));
    snprintf(text, sizeof(text), "%lu", (unsigned long)best[i][level]);
    gameFrame.setTextColor(best[i][level] ? COLOR_GOLD : rgb(73,73,109));
    gameFrame.drawRightString(best[i][level] ? text : "-", b.x + b.w - 8, b.y + 7, 1);
  }
  snprintf(text, sizeof(text), "LEVEL: %s", levelNames[level]);
  button(levelButton, text, level == EASY ? rgb(0,146,73) : level == NORMAL ? rgb(219,109,0) : rgb(182,0,36));
  // The console's buttons, lighting up when pressed, to check which is which.
  for (int i = 0; i < 4; ++i)
    drawButtonCap(i < 2 ? 160 + i * 30 : 196 + i * 30, 214, 11, i, ExpanderButtons::held & (1 << laneButton[i]));
  drawSpeaker(223, 214, 10);
  gameFrame.setTextColor(rgb(146,146,182));
  gameFrame.drawCentreString("BUTTON CHECK", 223, 230, 1);
  UiNavigation::draw();
}

void drawPlay(uint32_t now) {
  const int32_t t = songTime(now);
  const Theme &th = theme();
  bool bar;
  const float phase = beatPhase(t, bar), pulse = (1 - phase) * (1 - phase);
  const bool fire = multiplier() == 4;
  // The stage: backdrop, floating twinkles (or hearts), and two spotlights
  // sweeping across every two bars.
  GameGfx::gradient(0, topY, 320, 240 - topY, th.top, th.bottom);
  const uint32_t ms = now - startedAt;
  for (int i = 0; i < 12; ++i) {
    const int x = (i * 97 + 23) % 300 + 10, y = 240 - (int)((ms * (12 + i % 4 * 5) / 1000 + i * 53) % 230);
    const uint16_t c = i % 2 ? th.beamA : th.beamB;
    if (th.hearts) drawHeart(x, y, 2, c);
    else { gameFrame.drawFastHLine(x - 2, y, 5, c); gameFrame.drawFastVLine(x, y - 2, 5, c); }
  }
  const float swing = sinf((float)(t + leadIn) * PI / (beatMs0 * 8));
  drawBeam(30, 160 + (int)(140 * swing), bar && pulse > 0.4f ? GameGfx::lighter(th.beamA) : th.beamA);
  drawBeam(290, 160 - (int)(140 * swing), bar && pulse > 0.4f ? GameGfx::lighter(th.beamB) : th.beamB);
  // Lanes are dimmed stage, so the lights show through faintly.
  for (int i = 0; i < 4; ++i) GameGfx::darkenRect(laneX[i] - laneHalf, topY, laneHalf * 2, 240 - topY);
  GameGfx::darkenRect(centerX - 28, 20, 56, 158);
  GameGfx::darkenRect(centerX - 28, 20, 56, 158);
  for (int i = 0; i < 4; ++i) {
    const int left = laneX[i] - laneHalf, right = laneX[i] + laneHalf;
    // A hit shoots light up the lane; a miss flashes it red.
    const uint32_t hitAge = now - laneHitAt[i], missAge = now - laneMissAt[i];
    if (laneHitAt[i] && hitAge < 160) {
      const int h = 170 * (160 - (int)hitAge) / 160;
      GameGfx::screenRect(left + 2, hitY - h, laneHalf * 2 - 3, h, laneColor[i]);
    }
    if (laneMissAt[i] && missAge < 160) GameGfx::screenRect(left + 1, topY, laneHalf * 2 - 1, hitY - topY, rgb(182,0,0));
    // Lane edges pulse with the beat, or burn at x4.
    if (fire) {
      const uint16_t flame[3] = {rgb(255,36,0), rgb(255,146,0), rgb(255,255,85)};
      for (int y = topY; y < 240; y += 3) {
        const uint16_t c = flame[((y + t / 6) / 6 + i) % 3];
        gameFrame.fillRect(left - 1, y, 2, 3, c);
        gameFrame.fillRect(right, y, 2, 3, c);
      }
    } else {
      const uint16_t c = pulse > 0.5f ? (bar ? GameGfx::lighter(laneColor[i]) : laneColor[i]) : GameGfx::darker(laneColor[i]);
      gameFrame.drawFastVLine(left, topY, 240 - topY, c);
      gameFrame.drawFastVLine(right, topY, 240 - topY, c);
    }
  }
  // Beat lines slide down with the notes.
  const float speed = scrollSpeed();
  for (int i = 0; i < beatCount; ++i) {
    const int y = hitY - (int)((beats[i].t - t) * speed);
    if (y < topY || y > 240) continue;
    const uint16_t c = beats[i].bar ? rgb(109,109,146) : rgb(54,54,85);
    gameFrame.drawFastHLine(laneX[0] - laneHalf + 2, y, laneX[1] - laneX[0] + laneHalf * 2 - 3, c);
    gameFrame.drawFastHLine(laneX[2] - laneHalf + 2, y, laneX[3] - laneX[2] + laneHalf * 2 - 3, c);
  }
  // Sound waves from the speaker, thumping on the beat.
  for (int k = 0; k < 3; ++k) {
    const float f = fmodf(phase + k / 3.0f, 1.0f);
    gameFrame.drawCircle(centerX, hitY, 20 + (int)(f * 10), GameGfx::mix565(th.beamA, 0, (int)(f * 16), 16));
  }
  drawSpeaker(centerX, hitY, 17 + (int)(3 * pulse));
  // Held-note tails, then the notes.
  for (int i = firstLive; i < noteCount; ++i) {
    const Note &n = notes[i];
    const int y = hitY - (int)((n.t - t) * speed);
    if (y < topY - 20) break;
    if (n.hold && n.state <= 1) {
      const int yEnd = hitY - (int)((n.t + n.hold - t) * speed);
      const int y0 = max(topY, yEnd), y1 = n.state == 1 ? hitY : min(240, y);
      const int x = laneX[n.lane];
      if (y1 > y0) {
        gameFrame.fillRect(x - 4, y0, 9, y1 - y0, n.state == 1 ? GameGfx::lighter(laneColor[n.lane]) : laneColor[n.lane]);
        // A held tail crackles with light running down to the button.
        if (n.state == 1)
          for (int yy = y0 + (int)((t / 8) % 10); yy < y1 - 2; yy += 10) gameFrame.fillRect(x - 2, yy, 5, 3, TFT_WHITE);
      }
    }
    if (n.state == 0 && y < 250) drawGem(laneX[n.lane], y, n.lane);
  }
  drawCrowd(pulse, t);
  // The buttons at the bottom, laid out like the console's.
  for (int i = 0; i < 4; ++i) {
    const bool lit = (lastHeld & (1 << i)) || now - laneFlashAt[i] < 90;
    drawButtonCap(laneX[i], hitY, 17, i, lit);
    const uint32_t hitAge = now - laneHitAt[i];
    if (laneHitAt[i] && hitAge < 260) {
      const int r = 18 + hitAge / 9;
      gameFrame.drawCircle(laneX[i], hitY, r, GameGfx::lighter(laneColor[i]));
      if (laneJudge[i] == PERFECT) gameFrame.drawCircle(laneX[i], hitY, r + 4, TFT_WHITE);
    }
  }
  drawSparks(now);
  for (int i = 0; i < 4; ++i) {
    if (!laneJudge[i] || now - laneJudgeAt[i] >= 500) continue;
    const char *const words[] = {"", "PERFECT", "GOOD", "OK", "MISS", "OOPS"};
    const uint16_t colors[] = {0, rgb(0,255,255), rgb(0,255,73), rgb(255,219,0), rgb(255,73,73), rgb(182,73,73)};
    const int y = hitY - 44 - (int)((now - laneJudgeAt[i]) / 25);
    gameFrame.setTextColor(TFT_BLACK);
    gameFrame.drawCentreString(words[laneJudge[i]], laneX[i] + 1, y + 1, 2);
    gameFrame.setTextColor(colors[laneJudge[i]]);
    gameFrame.drawCentreString(words[laneJudge[i]], laneX[i], y, 2);
  }
  // The middle panel: score (rolling up), multiplier, combo and the beat meter.
  if (shownScore > score) shownScore = score;
  shownScore += (score - shownScore + 3) / 4;
  char text[24];
  gameFrame.drawRect(centerX - 29, 19, 58, 160, GameGfx::darker(th.beamA));
  gameFrame.setTextColor(TFT_WHITE);
  snprintf(text, sizeof(text), "%lu", (unsigned long)shownScore);
  gameFrame.drawCentreString(text, centerX, 24, 2);
  if (fire) GameGfx::glow(centerX, 56, 24, (now / 80) % 2 ? rgb(255,109,0) : rgb(255,36,0));
  snprintf(text, sizeof(text), "x%d", multiplier());
  gameFrame.setTextColor(fire ? COLOR_GOLD : rgb(0,219,255));
  gameFrame.drawCentreString(text, centerX, 44, 4);
  snprintf(text, sizeof(text), "%d", combo);
  gameFrame.setTextColor(rgb(182,182,219));
  if (combo) {
    gameFrame.drawCentreString(text, centerX, 72, 2);
    gameFrame.drawCentreString("COMBO", centerX, 88, 1);
  }
  const int mx = centerX - 8, my = 105;
  for (int k = 0; k < 10; ++k) {
    const uint16_t c = k < 3 ? rgb(255,36,36) : k < 6 ? rgb(255,219,0) : rgb(0,219,73);
    gameFrame.fillRect(mx, my + (9 - k) * 7, 16, 6, meter > k * 10 ? c : rgb(36,36,54));
  }
  if (meter <= 30 && (now / 150) % 2) gameFrame.drawRect(mx - 2, my - 2, 20, 73, rgb(255,36,36));
  // Song name, a bouncing equalizer and progress along the top.
  gameFrame.fillRect(0, 0, 320, topY, rgb(36,0,54));
  gameFrame.setTextColor(COLOR_GOLD);
  gameFrame.drawString(songs[song].name, 4, 4, 1);
  gameFrame.setTextColor(rgb(182,182,219));
  gameFrame.drawString(levelNames[level], 150, 4, 1);
  for (int i = 0; i < 12; ++i) {
    const uint32_t r = (uint32_t)(i * 2654435761u) ^ (uint32_t)(beatIdx * 40503u + (t < 0 ? 7 : 0));
    const int h = 2 + (int)((3 + (r >> 9) % 9) * pulse);
    gameFrame.fillRect(196 + i * 7, 15 - h, 5, h, h > 7 ? th.beamB : th.beamA);
  }
  const int progress = (int)(320L * constrain(t, 0, songEnd) / max<int32_t>(1, songEnd));
  gameFrame.fillRect(0, topY - 2, progress, 2, th.beamB);
  gameFrame.fillRect(pauseButton.x + 10, 3, 3, 11, TFT_WHITE);
  gameFrame.fillRect(pauseButton.x + 17, 3, 3, 11, TFT_WHITE);
  // Combo milestones: the word pops in big, then settles.
  if (bannerAt && now - bannerAt < 800) {
    gameFrame.setFreeFont(now - bannerAt < 90 ? FSSB24 : FSSB18);
    drawTitle(bannerText, 66, bannerColor, rgb(36,0,54));
    gameFrame.setFreeFont(NULL);
  }
  // Count-in.
  if (t < 0) {
    const int count = 4 - (int)((t + leadIn) / beatMs0);
    snprintf(text, sizeof(text), "%d", max(1, count));
    gameFrame.fillCircle(centerX, 128, 24, TFT_BLACK);
    gameFrame.drawCircle(centerX, 128, 24 + (int)(phase * 12), th.beamA);
    gameFrame.drawCircle(centerX, 128, 24, th.beamB);
    gameFrame.setTextColor(TFT_WHITE);
    gameFrame.drawCentreString(count <= 1 ? "GO!" : text, centerX, 116, 4);
    gameFrame.setTextColor(rgb(219,219,255));
    gameFrame.drawCentreString("GREEN  YELLOW", 70, 150, 1);
    gameFrame.drawCentreString("RED  BLACK", 250, 150, 1);
  }
}

void drawPaused() {
  GameGfx::darkenRect(0, 0, 320, 240);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawCentreString("PAUSED", 160, 90, 4);
  button(resumeButton, "RESUME", rgb(0,109,170));
  button(quitButton, "QUIT", rgb(146,0,85));
}

// When each star pops in on the results screen.
uint32_t starTime(int s) { return 300 + s * 280; }

void drawResults(uint32_t now) {
  const uint32_t age = now - resultsAt;
  bands(0, 0, 320, 240, rgb(54,0,73), rgb(0,0,36), 8);
  // Light rays turning behind the stars.
  if (!failed)
    for (int k = 0; k < 12; ++k) {
      const float a = now / 3000.0f + k * PI / 6;
      gameFrame.fillTriangle(160, 56, 160 + (int)(300 * cosf(a - 0.09f)), 56 + (int)(300 * sinf(a - 0.09f)),
                             160 + (int)(300 * cosf(a + 0.09f)), 56 + (int)(300 * sinf(a + 0.09f)), rgb(73,0,109));
    }
  gameFrame.setFreeFont(FSSB18);
  const char *title = failed ? "THE CROWD WANTS MORE" : stars() >= 4 ? "YOU ROCK!" : "SONG COMPLETE";
  if (failed) gameFrame.setFreeFont(FSSB12);
  drawTitle(title, 8, failed ? rgb(255,109,109) : COLOR_GOLD, rgb(36,0,54));
  gameFrame.setFreeFont(NULL);
  // Stars pop in one at a time.
  for (int s = 0; s < 5; ++s) {
    const int x = 104 + s * 28, y = 58;
    if (s >= starsShown) { drawStar(x, y, 11, rgb(54,54,73)); continue; }
    const uint32_t since = age - starTime(s);
    if (since < 300) GameGfx::glow(x, y, 22, COLOR_GOLD);
    drawStar(x, y, since < 150 ? 11 + 7 * (150 - (int)since) / 150.0f : 11, since < 60 ? TFT_WHITE : COLOR_GOLD);
  }
  char line[48];
  // The score counts up.
  snprintf(line, sizeof(line), "%lu", (unsigned long)(age < 1200 ? (uint64_t)score * age / 1200 : score));
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawCentreString(line, 160, 76, 4);
  snprintf(line, sizeof(line), newBest ? "NEW BEST!" : "BEST %lu", (unsigned long)best[song][level]);
  gameFrame.setTextColor(newBest ? ((now / 250) % 2 ? rgb(0,255,146) : TFT_WHITE) : rgb(182,182,219));
  gameFrame.drawCentreString(line, 160, 104, 2);
  const char *names[] = {"PERFECT", "GOOD", "OK", "MISSED"};
  const uint16_t colors[] = {rgb(0,255,255), rgb(0,255,73), rgb(255,219,0), rgb(255,73,73)};
  for (int i = 0; i < 4; ++i) {
    snprintf(line, sizeof(line), "%s %d", names[i], counts[PERFECT + i]);
    gameFrame.setTextColor(colors[i]);
    gameFrame.drawCentreString(line, 52 + i * 72, 130, 2);
  }
  snprintf(line, sizeof(line), "BEST COMBO %d     %s %s", maxCombo, songs[song].name, levelNames[level]);
  gameFrame.setTextColor(rgb(182,182,219));
  gameFrame.drawCentreString(line, 160, 158, 2);
  button(retryButton, "PLAY AGAIN", rgb(0,146,73));
  button(songsButton, "SONGS", rgb(109,36,146));
  drawSparks(now);
  UiNavigation::draw();
}

void render(uint32_t now = millis()) {
  lastFrame = now;
  if (stage == PLAY || stage == RESULTS) stepSparks(now);
  if (stage == MENU) drawMenu();
  else if (stage == RESULTS) drawResults(now);
  else if (stage == PLAY) drawPlay(now);
  else { drawPlay(pausedAt); drawPaused(); UiNavigation::draw(); }  // Frozen as it was paused.
  gameFrame.pushSprite(0, 0);
}

// ---- Input ------------------------------------------------------------------------------
int navItems(const TouchButton **items) {
  int n = 0;
  if (stage == MENU) { for (int i = 0; i < songCount; ++i) items[n++] = &songButtons[i]; items[n++] = &levelButton; }
  else if (stage == PAUSED) { items[n++] = &resumeButton; items[n++] = &quitButton; }
  else if (stage == RESULTS) { items[n++] = &retryButton; items[n++] = &songsButton; }
  return n;  // While playing, all four buttons are lanes.
}
const TouchButton *navBack() {
  if (stage == MENU) return &backButton;
  if (stage == PAUSED) return &resumeButton;
  if (stage == RESULTS) return &songsButton;
  return nullptr;
}

// After the console sleeps. A paused song needs nothing: resuming already
// leaves out all the time since it was paused.
void pause(uint32_t pausedFor) {
  if (stage == PLAY) startedAt += pausedFor;
}

void update(uint32_t now, bool touching, bool tapped, uint16_t x, uint16_t y, uint8_t held) {
  switch (stage) {
    case MENU:
      if (tapped) {
        if (backButton.contains(x, y)) { drawGameList(); return; }
        if (levelButton.contains(x, y)) { level = (Level)((level + 1) % 3); GameAudio::play(GameAudio::Click); }
        for (int i = 0; i < songCount; ++i)
          if (songButtons[i].contains(x, y)) { song = i; startSong(now); render(now); return; }
      }
      if (tapped || now - lastFrame >= 60) render(now);  // Quick, so the button lights feel live.
      return;
    case PLAY:
      if (tapped && pauseButton.contains(x, y)) { stage = PAUSED; pausedAt = now; GameAudio::stop(); render(now); return; }
      play(now, touching, tapped, x, y, held);
      break;
    case PAUSED:
      if (tapped && resumeButton.contains(x, y)) {
        // Back to playing after the time spent paused.
        startedAt += now - pausedAt; stage = PLAY; lastHeld = held;
      } else if (tapped && quitButton.contains(x, y)) { stage = MENU; GameAudio::stop(); }
      if (tapped || now - lastFrame >= 200) render(now);
      return;
    case RESULTS: {
      if (tapped && retryButton.contains(x, y)) { startSong(now); render(now); return; }
      if (tapped && songsButton.contains(x, y)) { stage = MENU; GameAudio::play(GameAudio::Click); render(now); return; }
      // Stars pop in with rising notes and sparks; a great result gets confetti.
      const uint32_t age = now - resultsAt;
      if (!failed && starsShown < stars() && age >= starTime(starsShown)) {
        const uint16_t starHz[5] = {523, 659, 784, 1047, 1319};
        GameAudio::note(starHz[starsShown], 160);
        burst(104 + starsShown * 28, 58, COLOR_GOLD, 12, now, 1.2f);
        ++starsShown;
      }
      if (!failed && !cheered && age >= starTime(stars()) + 200) {
        cheered = true;
        if (stars() >= 3) GameAudio::play(GameAudio::Win);
      }
      if (tapped || now - lastFrame >= 33) {
        if (!failed && stars() >= 4 && random(3)) {
          const uint16_t confetti[6] = {rgb(255,36,109), rgb(0,219,255), rgb(255,219,0), rgb(0,255,73), rgb(255,109,0), rgb(182,73,255)};
          spark(random(320), -4, (random(21) - 10) / 400.0f, 0.04f + random(40) / 1000.0f, confetti[random(6)], 6000, now, CONFETTI);
        }
        render(now);
      }
      return;
    }
  }
  if (now - lastFrame >= 16) render(now);
}
} // namespace BeatTheBeat

void beginBeatTheBeat() {
  GameAudio::stop();
  GameAudio::play(GameAudio::Click);
  gameState = BEAT_THE_BEAT;
  BeatTheBeat::loadBest();
  // A song left mid-way waits paused.
  if (BeatTheBeat::stage == BeatTheBeat::PLAY) { BeatTheBeat::stage = BeatTheBeat::PAUSED; BeatTheBeat::pausedAt = millis(); }
  BeatTheBeat::render();
}
