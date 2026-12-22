#pragma once
#include <Preferences.h>
#include "GameAudio.h"
#include "GameGfx.h"
#include "NetLink.h"
#include "art/HungryArt.h"
#include "art/HungryMap.h"
#include <math.h>

// Hungry Games: a top-down survival arena for ten tributes, one from each
// district, and the last one standing wins. Everyone starts on a platform around
// the cornucopia; step off before the countdown ends and the platform blows up.
// The cornucopia holds swords, bows and a trident. Food and water start at 50
// and run down, and at zero you lose health. Food and water packs turn up
// around the arena: stand on one for three seconds to eat or drink it.
//
// Night falls for 30 seconds a minute in, and again every 100 seconds. In the
// dark you only see what's close or lit by a torch (and a torch lets others
// see you), and the Game Maker's tools change.
//
// Up to four consoles can play. The host either runs the games as the Game
// Maker or plays a tribute too; everyone who joins plays a tribute, and
// computer tributes fill the other districts. The Game Maker watches the whole
// arena (or zooms in on any tribute) and releases poison gas, mutts, wildfire
// and floods, or sponsors a tribute with a sword or an apple; at night it has
// killer squirrels, torches and bandages instead. Without a Game Maker (playing
// alone, or a host who plays) the arena runs its own.
//
// The host's console runs the arena and sends everyone a snapshot about every
// 80 ms. Each tribute's own console moves it (so walking feels instant) and
// tells the host where it is and when it attacks.
//
// Tribute controls: touch and hold to walk toward your finger, tap a tribute
// or the ATK button to attack. Buttons: P0/P1 turn, P2 walks, P3 attacks.
// P0+P1 together, or the pause icon, pauses (or offers to leave a linked game).
namespace HungryGames {
using GameGfx::rgb;

enum Stage { MENU, LOBBY, AVATAR, WAITING, COUNTDOWN, PLAY, PAUSED, OVER };
enum Role { SOLO, HOST, GUEST };
enum Tile : uint8_t { GRASS, FLOWERS, SAND, WATER, ROCK, TREE, BUSH };
enum Weapon : uint8_t { FISTS, SWORD, TRIDENT, BOW };
enum ItemType : uint8_t { I_SWORD, I_TRIDENT, I_BOW, I_FOOD, I_WATER, I_APPLE, I_TORCH, I_BANDAGE };
enum HazardType : uint8_t { GAS, MUTTS, FIRE, FLOOD, SQUIRRELS };
enum Critter : uint8_t { MUTT, SQUIRREL };
// How a tribute fell: a tribute's index (0..9) or one of these.
enum Cause : uint8_t { BY_MINE = 20, BY_GAS, BY_MUTTS, BY_FIRE, BY_FLOOD, BY_HUNGER, BY_SQUIRRELS };
enum Mode : uint8_t { M_WAIT, M_WANDER, M_LOOT, M_FORAGE, M_HUNT, M_FLEE, M_ESCAPE };

constexpr int tileSize = HungryMap::tile, mapW = HungryMap::width, mapH = HungryMap::height;
constexpr int worldW = mapW * tileSize, worldH = mapH * tileSize;
constexpr int tributeCount = 10, maxHumans = 4;
constexpr int maxItems = 16, maxHazards = 4, maxCritters = 10, maxArrows = 6, maxPuffs = 60;
constexpr float centreX = worldW / 2, centreY = worldH / 2;
constexpr float countdownTime = 10, finaleTime = 180, stepTime = 0.02f;
constexpr float hungerRate = 0.4f;   // Food and water drop one point every 2.5 s.
constexpr float firstNight = 60, nightEvery = 100, nightLength = 30;

struct WeaponInfo { const char *name; uint8_t damage; float reach, cooldown; };
const WeaponInfo weapons[4] = {{"FISTS", 4, 15, 0.6f}, {"SWORD", 12, 22, 0.65f},
                               {"TRIDENT", 10, 30, 0.75f}, {"BOW", 9, 150, 0.95f}};
struct HazardInfo { const char *name, *verb; float radius, grow, life, damage; };
const HazardInfo hazardInfo[5] = {{"GAS", "POISON GAS", 44, 2.5f, 13, 8}, {"MUTTS", "MUTTS", 0, 0, 0, 0},
                                  {"FIRE", "WILDFIRE", 48, 3.5f, 14, 12}, {"FLOOD", "A FLOOD", 64, 3, 12, 3},
                                  {"SQUIRRELS", "KILLER SQUIRRELS", 0, 0, 0, 0}};
// Mutts are big and slow to die; killer squirrels are fast but nip for less.
struct CritterInfo { uint8_t count, hp, bite; float speed, biteEvery, life; uint8_t cause; };
const CritterInfo critters[2] = {{3, 26, 6, 48, 1.0f, 16, BY_MUTTS}, {4, 6, 2, 74, 0.7f, 13, BY_SQUIRRELS}};

const GameGfx::Image *const tributeArt[2][3][3] = {
  {{&HungryArt::boyDown0, &HungryArt::boyDown1, &HungryArt::boyDown2},
   {&HungryArt::boyUp0, &HungryArt::boyUp1, &HungryArt::boyUp2},
   {&HungryArt::boySide0, &HungryArt::boySide1, &HungryArt::boySide2}},
  {{&HungryArt::girlDown0, &HungryArt::girlDown1, &HungryArt::girlDown2},
   {&HungryArt::girlUp0, &HungryArt::girlUp1, &HungryArt::girlUp2},
   {&HungryArt::girlSide0, &HungryArt::girlSide1, &HungryArt::girlSide2}}};
const GameGfx::Image *const sandArt[16] = {
  &HungryArt::sand0, &HungryArt::sand1, &HungryArt::sand2, &HungryArt::sand3, &HungryArt::sand4, &HungryArt::sand5,
  &HungryArt::sand6, &HungryArt::sand7, &HungryArt::sand8, &HungryArt::sand9, &HungryArt::sand10, &HungryArt::sand11,
  &HungryArt::sand12, &HungryArt::sand13, &HungryArt::sand14, &HungryArt::sand15};
const GameGfx::Image *const waterArt[16] = {
  &HungryArt::water0, &HungryArt::water1, &HungryArt::water2, &HungryArt::water3, &HungryArt::water4, &HungryArt::water5,
  &HungryArt::water6, &HungryArt::water7, &HungryArt::water8, &HungryArt::water9, &HungryArt::water10, &HungryArt::water11,
  &HungryArt::water12, &HungryArt::water13, &HungryArt::water14, &HungryArt::water15};
const GameGfx::Image *const treeArt[3] = {&HungryArt::tree0, &HungryArt::tree1, &HungryArt::tree2};
const GameGfx::Image *const itemArt[8] = {&HungryArt::itemSword, &HungryArt::itemTrident, &HungryArt::itemBow,
                                          &HungryArt::itemFood, &HungryArt::itemWater, &HungryArt::itemApple,
                                          &HungryArt::itemTorch, &HungryArt::itemBandage};
const char *const itemNames[8] = {"A SWORD", "A TRIDENT", "A BOW", "FOOD", "WATER", "AN APPLE", "A TORCH", "BANDAGES"};

// Looks. The art's skin is painted in two exact colors (packed 0xFA and 0xD1)
// that are swapped for each tribute's skin tone; the shirt and hair use the
// shared body and light markers.
constexpr int shirtCount = 12, skinCount = 4, hairCount = 4;
const uint16_t shirtColors[shirtCount] = {
  rgb(219,36,36), rgb(255,128,0), rgb(255,219,0), rgb(146,219,0), rgb(0,160,60), rgb(0,182,182),
  rgb(73,164,255), rgb(36,73,219), rgb(146,73,219), rgb(255,109,182), rgb(240,240,240), rgb(70,70,80)};
const uint16_t skinColors[skinCount][2] = {{rgb(255,219,182), rgb(219,150,110)}, {rgb(222,170,120), rgb(184,120,74)},
                                           {rgb(168,104,62), rgb(124,72,40)}, {rgb(110,66,38), rgb(78,44,24)}};
const uint16_t hairColors[hairCount][2] = {{rgb(40,32,32), rgb(84,72,72)}, {rgb(96,56,20), rgb(150,96,40)},
                                           {rgb(200,160,60), rgb(250,214,110)}, {rgb(170,60,20), rgb(222,100,40)}};
constexpr uint8_t skinMarker = 0xFA, skinShadeMarker = 0xD1;

struct Tribute {
  float x, y, hp, food, water, heading;
  float attackIn, hurtFor, swingFor, walkTime, eatTime, thinkIn, life;
  float goalX, goalY, homeX, homeY, lastX, lastY, stuckFor;
  float showX, showY;                     // Where a guest draws it (smoothed between snapshots).
  float calmFor, chaseFor, angryFor;      // Computer moods: resting, how long a chase has gone on, hit back.
  uint16_t path[8];                       // The next tiles toward the goal.
  int8_t pathLen, pathAt, eatItem, target, targetMutt, attacker;
  uint8_t weapon, arrows, kills, place, cause, mode, nerve;  // nerve: how keen it is to fight.
  uint8_t shirt, skin, hair, kind;        // kind: MUTT or SQUIRREL, for critters.
  bool alive, moving, girl, bloodbath, torch;
};
struct Item { float x, y, dropFor; uint8_t type; bool active, gift; int8_t owner; };
struct Hazard { float x, y, age, radius; uint8_t type; bool active; };
struct Arrow { float x, y, vx, vy, life; int8_t owner; bool active; };
struct Puff { float x, y, vx, vy; uint16_t color, life; uint32_t born; uint8_t size; };

Tribute tributes[tributeCount];
Tribute mutts[maxCritters];              // Mutts and squirrels walk and path like tributes.
Item items[maxItems];
Hazard hazards[maxHazards];
Arrow arrows[maxArrows];
Puff puffs[maxPuffs];
int puffNext = 0, aliveCount = tributeCount;

Stage stage = MENU, pausedFrom = PLAY;
Role role = SOLO;
bool hostMaker = true;                   // Menu setting: the hosting console is the Game Maker.
bool maker = false;                      // This console is the Game Maker.
int8_t me = 0;                           // The tribute this console plays, or -1.
int8_t slotOf[tributeCount];             // The console playing each tribute (-1: the computer).
int8_t focus = 0;                        // Who the camera follows when not your own tribute.
int8_t winner = -1;
float pendingAttack[tributeCount];       // Host: attacks sent from other consoles, waiting to land.
float elapsed = 0, countdownLeft = countdownTime, spawnIn = 4, makerIn = 25, giftIn = 30;
uint32_t lastFrame = 0, lastStep = 0, pausedAt = 0, lastSnap = 0, lastMove = 0, endAt = 0, soundAt = 0, hurtSoundAt = 0;
bool finale = false, night = false;
int lastBeep = -1;
uint32_t rng = 1;
bool autopilot = false;                  // Host tests let the CPU play this console's tribute.

// Before the games: who is linked and who has picked a look (bit per console).
bool present[maxHumans], ready[maxHumans];
uint8_t slotLooks[maxHumans][2];
uint8_t readyMask = 0, presentMask = 0;

// This console's look, chosen on the avatar screen.
bool avatarGirl = false;
uint8_t avatarShirt = 0, avatarSkin = 0, avatarHair = 1;

// The result, for the end screen.
uint8_t resultPlace = 0, resultCause = 0, resultKills = 0;
uint16_t resultSeconds = 0;
bool resultWon = false, newBest = false;
uint16_t wins = 0, games = 0;
uint8_t bestPlace = 0;

// Messages across the middle of the screen.
char bannerText[32];
uint32_t bannerAt = 0;
uint16_t bannerColor = 0;

// The Game Maker's tools. By day: GAS, MUTTS, FIRE, FLOOD, and sponsor a SWORD
// or an APPLE. By night: KILLER SQUIRRELS, and sponsor a TORCH or BANDAGES.
enum Tool : uint8_t { T_GAS, T_MUTTS, T_FIRE, T_FLOOD, T_SWORD, T_APPLE, T_SQUIRRELS, T_TORCH, T_BANDAGE, toolKinds };
const char *const toolNames[toolKinds] = {"GAS", "MUTTS", "FIRE", "FLOOD", "SWORD", "APPLE", "SQUIRRELS", "TORCH", "BANDAGE"};
const uint32_t toolCooldown[toolKinds] = {10000, 10000, 10000, 10000, 30000, 30000, 10000, 30000, 20000};
const int8_t toolHazard[toolKinds] = {GAS, MUTTS, FIRE, FLOOD, -1, -1, SQUIRRELS, -1, -1};
const int8_t toolGift[toolKinds] = {-1, -1, -1, -1, 0, 1, -1, 2, 3};
const uint8_t dayTools[6] = {T_GAS, T_MUTTS, T_FIRE, T_FLOOD, T_SWORD, T_APPLE};
const uint8_t nightTools[3] = {T_SQUIRRELS, T_TORCH, T_BANDAGE};
// Sponsor gifts: what lands for each gift number.
const uint8_t giftItems[4] = {I_SWORD, I_APPLE, I_TORCH, I_BANDAGE};
uint32_t toolReady[toolKinds];
int armedTool = -1;                      // A hazard waiting for a tap on the map.
bool zoom = false, confirmLeave = false;
char makerNote[40];
uint32_t makerNoteAt = 0;

// Tile art for each map cell (0 grass, 1 flowers, 2..17 sand, 18..33 water),
// worked out once from the map and its neighbors.
uint8_t tileArt[mapH][mapW];
bool tileArtReady = false;
uint16_t pathParent[mapW * mapH], pathQueue[mapW * mapH];

const TouchButton backButton = {8, 6, 60, 25};
const TouchButton soloButton = {22, 98, 132, 44}, nearbyButton = {166, 98, 132, 44};
const TouchButton hostRoleButton = {52, 150, 216, 28};
const TouchButton boyButton = {176, 30, 64, 26}, girlButton = {246, 30, 64, 26};
TouchButton shirtButtons[shirtCount], skinButtons[skinCount], hairButtons[hairCount];
const TouchButton readyButton = {176, 200, 134, 34};
const TouchButton pauseButton = {288, 0, 32, 18};
const TouchButton attackButton = {268, 190, 50, 48};
const TouchButton resumeButton = {50, 140, 104, 38}, quitButton = {166, 140, 104, 38};
const TouchButton againButton = {30, 198, 124, 34}, menuButton = {166, 198, 124, 34};
const TouchButton leaveButton = {110, 198, 100, 34};
const TouchButton makerBack = {2, 2, 46, 20};
TouchButton toolButtons[7];              // Up to six tools, then ZOOM.
const TouchButton stayButton = {50, 132, 104, 38}, quitMakerButton = {166, 132, 104, 38};

// ---- Helpers ----------------------------------------------------------------------------
uint32_t nextRandom() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
float randf() { return (nextRandom() & 0xFFFFFF) / 16777216.0f; }
int randInt(int n) { return (int)(nextRandom() % (uint32_t)n); }

uint8_t tileAt(int tx, int ty) { return (tx < 0 || ty < 0 || tx >= mapW || ty >= mapH) ? TREE : HungryMap::tiles[ty][tx]; }
uint8_t tileUnder(float x, float y) { return tileAt((int)floorf(x / tileSize), (int)floorf(y / tileSize)); }
bool solid(uint8_t t) { return t == WATER || t == ROCK || t == TREE; }
// A tribute's feet take up a small box.
bool blocked(float x, float y) {
  return solid(tileUnder(x - 4, y - 3)) || solid(tileUnder(x + 4, y - 3)) ||
         solid(tileUnder(x - 4, y + 2)) || solid(tileUnder(x + 4, y + 2));
}
bool clearLine(float x0, float y0, float x1, float y1, bool waterBlocks = true) {
  const float d = hypotf(x1 - x0, y1 - y0);
  const int n = (int)(d / 4) + 1;
  for (int i = 1; i < n; ++i) {
    const uint8_t t = tileUnder(x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n);
    if (t == ROCK || t == TREE || (waterBlocks && t == WATER)) return false;
  }
  return true;
}
bool isArea(uint8_t type) { return type == GAS || type == FIRE || type == FLOOD; }
bool inside(float x, float y, const Hazard &h, float margin = 0) {
  return h.active && isArea(h.type) && hypotf(x - h.x, y - h.y) < h.radius + margin;
}
bool flooded(float x, float y) {
  for (const Hazard &h : hazards) if (h.type == FLOOD && inside(x, y, h)) return true;
  return false;
}
bool hidden(const Tribute &t) { return tileUnder(t.x, t.y) == BUSH; }
float dist(const Tribute &a, const Tribute &b) { return hypotf(a.x - b.x, a.y - b.y); }
// Bushes hide tributes, and so does the dark unless they carry a torch.
bool canSee(const Tribute &o, float d) {
  if (hidden(o) && d > 28) return false;
  return !night || o.torch || d < 45;
}
float wrapAngle(float a) {
  while (a > PI) a -= 2 * PI;
  while (a < -PI) a += 2 * PI;
  return a;
}
bool isNight(float t) { return t >= firstNight && fmodf(t - firstNight, nightEvery) < nightLength; }
int nightLeft() { return (int)ceilf(nightLength - fmodf(elapsed - firstNight, nightEvery)); }
// A random open spot near (x, y), or false if none turned up.
bool openSpot(float x, float y, float minR, float maxR, float &ox, float &oy, bool avoidHazards = true) {
  for (int tries = 0; tries < 24; ++tries) {
    const float a = randf() * 2 * PI, r = minR + randf() * (maxR - minR);
    const float px = x + cosf(a) * r, py = y + sinf(a) * r;
    if (px < 20 || py < 20 || px > worldW - 20 || py > worldH - 20 || blocked(px, py)) continue;
    bool hot = false;
    if (avoidHazards) for (const Hazard &h : hazards) hot |= inside(px, py, h, 20);
    if (hot) continue;
    ox = px; oy = py;
    return true;
  }
  return false;
}

void puff(float x, float y, float vx, float vy, uint16_t color, uint16_t life, uint32_t now, uint8_t size) {
  puffs[puffNext] = {x, y, vx, vy, color, life, now, size};
  puffNext = (puffNext + 1) % maxPuffs;
}
void burst(float x, float y, uint16_t color, int count, float speed, uint32_t now, uint8_t size = 2) {
  for (int i = 0; i < count; ++i) {
    const float a = randf() * 2 * PI, s = speed * (0.3f + randf() * 0.7f);
    puff(x, y, cosf(a) * s, sinf(a) * s, color, 300 + randInt(400), now, size);
  }
}
void banner(const char *text, uint16_t color, uint32_t now) {
  snprintf(bannerText, sizeof(bannerText), "%s", text);
  bannerColor = color;
  bannerAt = now;
}
void sound(GameAudio::Effect e, uint32_t now) {
  if (now - soundAt < 120) return;
  soundAt = now;
  GameAudio::play(e);
}
void note(const char *text, uint32_t now) {
  snprintf(makerNote, sizeof(makerNote), "%s", text);
  makerNoteAt = now;
}

void prepareTiles() {
  if (tileArtReady) return;
  tileArtReady = true;
  for (int y = 0; y < mapH; ++y)
    for (int x = 0; x < mapW; ++x) {
      const uint8_t t = tileAt(x, y);
      // Bits 1 N, 2 E, 4 S, 8 W: the neighbor is the same kind (off the map counts).
      auto mask = [&](bool water) {
        int m = 0;
        const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
        for (int i = 0; i < 4; ++i) {
          const int nx = x + dx[i], ny = y + dy[i];
          if (nx < 0 || ny < 0 || nx >= mapW || ny >= mapH) { m |= 1 << i; continue; }
          const uint8_t n = HungryMap::tiles[ny][nx];
          if (water ? n == WATER : (n == SAND || n == WATER)) m |= 1 << i;
        }
        return m;
      };
      tileArt[y][x] = t == SAND ? 2 + mask(false) : t == WATER ? 18 + mask(true) : t == FLOWERS ? 1 : 0;
    }
}
const GameGfx::Image &baseArt(uint8_t a) {
  return a == 0 ? HungryArt::grass0 : a == 1 ? HungryArt::grass1 : a < 18 ? *sandArt[a - 2] : *waterArt[a - 18];
}

// ---- Players ----------------------------------------------------------------------------
// A tribute with a slot is played by a person: slot 0 is the hosting console,
// 1..3 the ones that joined. The others are computer tributes.
bool human(int k) { return k >= 0 && k < tributeCount && slotOf[k] >= 0; }
int humansAlive() {
  int n = 0;
  for (int k = 0; k < tributeCount; ++k) n += human(k) && tributes[k].alive;
  return n;
}
int humanCount() {
  int n = 0;
  for (int k = 0; k < tributeCount; ++k) n += human(k);
  return n;
}
// The tribute a console plays: the host is tribute 0 unless it is the Game
// Maker, and the others follow in the order they joined.
int tributeOf(int slot) { return hostMaker ? slot - 1 : slot; }
int mySlot() { return role == GUEST ? NetLink::playerIndex : 0; }
const char *nameOf(int k) {
  static char text[2][16];
  static int turn = 0;
  char *out = text[turn ^= 1];
  if (k >= 0 && k == me) snprintf(out, 16, "YOU");
  else if (k < 0) snprintf(out, 16, "NOBODY");
  else if (human(k)) snprintf(out, 16, "PLAYER %d", slotOf[k] + 1);
  else snprintf(out, 16, "DISTRICT %d", k + 1);
  return out;
}
// Keeps the watched tribute one that is still alive, people first.
void fixFocus() {
  if (focus >= 0 && focus < tributeCount && tributes[focus].alive) return;
  for (int k = 0; k < tributeCount; ++k) if (human(k) && tributes[k].alive) { focus = k; return; }
  for (int k = 0; k < tributeCount; ++k) if (tributes[k].alive) { focus = k; return; }
  if (focus < 0 || focus >= tributeCount) focus = max(0, (int)me);
}
// The tribute on screen: your own while it lives (or while the games end
// around it), otherwise the one being watched.
int viewer() {
  if (me >= 0 && (tributes[me].alive || !humansAlive())) return me;
  fixFocus();
  return focus;
}
bool nearViewer(float x, float y) {
  const Tribute &v = tributes[viewer()];
  return fabsf(x - v.x) < 170 && fabsf(y - v.y) < 130;
}
int randomHuman() {
  int list[tributeCount], n = 0;
  for (int k = 0; k < tributeCount; ++k) if (human(k) && tributes[k].alive) list[n++] = k;
  return n ? list[randInt(n)] : -1;
}

// ---- Path finding: breadth-first over the tiles -----------------------------------------
int tileIndex(float x, float y) {
  const int tx = constrain((int)(x / tileSize), 0, mapW - 1), ty = constrain((int)(y / tileSize), 0, mapH - 1);
  return ty * mapW + tx;
}
bool openTile(int tx, int ty) { return tx >= 0 && ty >= 0 && tx < mapW && ty < mapH && !solid(HungryMap::tiles[ty][tx]); }

bool findPath(Tribute &t, float gx, float gy) {
  t.pathLen = t.pathAt = 0;
  const int s = tileIndex(t.x, t.y), g = tileIndex(gx, gy);
  if (s == g) return true;
  if (!openTile(g % mapW, g / mapW)) return false;
  memset(pathParent, 0xFF, sizeof(pathParent));
  pathParent[s] = s;
  int head = 0, tail = 0;
  pathQueue[tail++] = s;
  const int dx[8] = {1, -1, 0, 0, 1, 1, -1, -1}, dy[8] = {0, 0, 1, -1, 1, -1, 1, -1};
  while (head < tail && pathParent[g] == 0xFFFF) {
    const int c = pathQueue[head++], cx = c % mapW, cy = c / mapW;
    for (int i = 0; i < 8; ++i) {
      const int nx = cx + dx[i], ny = cy + dy[i];
      if (!openTile(nx, ny)) continue;
      if (i >= 4 && (!openTile(cx + dx[i], cy) || !openTile(cx, cy + dy[i]))) continue;  // No corner cutting.
      const int n = ny * mapW + nx;
      if (pathParent[n] != 0xFFFF) continue;
      pathParent[n] = c;
      pathQueue[tail++] = n;
    }
  }
  if (pathParent[g] == 0xFFFF) return false;
  int n = 0;
  for (int c = g; c != s; c = pathParent[c]) pathQueue[n++] = c;
  t.pathLen = min(n, 8);
  for (int i = 0; i < t.pathLen; ++i) t.path[i] = pathQueue[n - 1 - i];
  return true;
}
void setGoal(Tribute &t, float x, float y) {
  t.goalX = x; t.goalY = y;
  findPath(t, x, y);
}

// ---- Moving -----------------------------------------------------------------------------
void walk(Tribute &t, float dx, float dy, float dt, float speed) {
  if (tileUnder(t.x, t.y) == BUSH) speed *= 0.6f;
  if (flooded(t.x, t.y)) speed *= 0.45f;
  t.heading = atan2f(dy, dx);
  t.moving = true;
  t.walkTime += dt;
  const float mx = dx * speed * dt, my = dy * speed * dt;
  const float ox = t.x, oy = t.y;
  if (!blocked(t.x + mx, t.y)) t.x += mx;
  if (!blocked(t.x, t.y + my)) t.y += my;
  // Slide around a corner when stopped dead.
  if (t.x == ox && t.y == oy) {
    if (fabsf(mx) > fabsf(my)) { if (!blocked(t.x, t.y + speed * dt)) t.y += speed * dt; else if (!blocked(t.x, t.y - speed * dt)) t.y -= speed * dt; }
    else { if (!blocked(t.x + speed * dt, t.y)) t.x += speed * dt; else if (!blocked(t.x - speed * dt, t.y)) t.x -= speed * dt; }
  }
  t.x = constrain(t.x, 8.0f, worldW - 8.0f);
  t.y = constrain(t.y, 8.0f, worldH - 4.0f);
}
// Heads for the goal: straight there when it's close and in sight, otherwise along the path.
void steer(Tribute &t, float dt, float speed, float stopAt = 3) {
  float tx = t.goalX, ty = t.goalY;
  const float d = hypotf(tx - t.x, ty - t.y);
  if (d < stopAt) { t.moving = false; return; }
  if (!(d < 56 && clearLine(t.x, t.y, tx, ty))) {
    while (t.pathAt < t.pathLen) {
      const int c = t.path[t.pathAt];
      const float px = (c % mapW) * tileSize + 8, py = (c / mapW) * tileSize + 9;
      if (hypotf(px - t.x, py - t.y) < 5) { ++t.pathAt; continue; }
      tx = px; ty = py;
      break;
    }
  }
  const float e = hypotf(tx - t.x, ty - t.y);
  if (e < 0.5f) { t.moving = false; return; }
  walk(t, (tx - t.x) / e, (ty - t.y) / e, dt, speed);
}

// ---- Items ------------------------------------------------------------------------------
// owner: the only tribute that can pick up a sponsor's gift (-1 for anyone).
int addItem(uint8_t type, float x, float y, int8_t owner = -1) {
  const bool gift = owner >= 0;
  const Item made = {x, y, gift ? 2.0f : 0.0f, type, true, gift, owner};
  for (int i = 0; i < maxItems; ++i)
    if (!items[i].active) { items[i] = made; return i; }
  // Full: the food or water pack farthest from what's on screen makes room.
  const Tribute &v = tributes[viewer()];
  int best = -1;
  float far = 0;
  for (int i = 0; i < maxItems; ++i) {
    if (items[i].type < I_FOOD || items[i].type > I_APPLE || items[i].gift) continue;
    const float d = hypotf(items[i].x - v.x, items[i].y - v.y);
    if (d > far) { far = d; best = i; }
  }
  if (best >= 0) items[best] = made;
  return best;
}
int countSupplies() {
  int n = 0;
  for (const Item &it : items) if (it.active && (it.type == I_FOOD || it.type == I_WATER)) ++n;
  return n;
}
void dropWeapon(Tribute &t) {
  if (t.weapon == FISTS || (t.weapon == BOW && !t.arrows)) return;
  float x = t.x, y = t.y;
  openSpot(t.x, t.y, 4, 14, x, y, false);
  addItem(t.weapon - 1, x, y);
}

// ---- Falling ----------------------------------------------------------------------------
void finishGame(uint32_t now);
void fallBanner(int k, uint8_t cause, uint32_t now) {
  char text[32];
  if (cause == BY_MINE) snprintf(text, sizeof(text), k == me ? "YOU STEPPED OFF TOO SOON!" : "%s STEPPED OFF TOO SOON", nameOf(k));
  else snprintf(text, sizeof(text), k == me ? "YOU HAVE FALLEN" : "%s HAS FALLEN", nameOf(k));
  banner(text, k == me ? rgb(255,73,73) : human(k) ? rgb(146,219,255) : rgb(255,219,146), now);
  GameAudio::play(GameAudio::Crash);  // The cannon.
}
// The games end when one tribute is left, or when nobody playing is.
void checkEnd(uint32_t now) {
  if (endAt || stage == OVER) return;
  if (aliveCount <= 1) {
    winner = -1;
    for (int k = 0; k < tributeCount; ++k) if (tributes[k].alive) winner = k;
    endAt = now + 2500;
    if (winner >= 0) {
      char text[32];
      if (winner == me) snprintf(text, sizeof(text), "YOU ARE THE VICTOR!");
      else snprintf(text, sizeof(text), "%s WINS!", nameOf(winner));
      banner(text, COLOR_GOLD, now);
      if (winner == me || (maker && human(winner))) GameAudio::play(GameAudio::Win);
    }
  } else if (!humansAlive()) endAt = now + 2500;
}
void fall(int k, uint8_t cause, uint32_t now) {
  Tribute &v = tributes[k];
  if (!v.alive) return;
  v.alive = false;
  v.hp = 0;
  v.place = aliveCount--;
  v.cause = cause;
  v.moving = false;
  if (cause < tributeCount) tributes[cause].kills++;
  dropWeapon(v);
  burst(v.x, v.y - 8, rgb(255,255,255), 14, 60, now, 3);
  burst(v.x, v.y - 8, rgb(219,36,36), 10, 50, now);
  fallBanner(k, cause, now);
  if (role == HOST) {
    const uint8_t m[3] = {'K', (uint8_t)k, cause};
    NetLink::send(m, sizeof(m));
  }
  checkEnd(now);
}
void hurt(int k, float damage, uint8_t cause, float fromX, float fromY, uint32_t now) {
  Tribute &v = tributes[k];
  if (!v.alive || damage <= 0) return;
  v.hp -= damage;
  v.hurtFor = 0.25f;
  if (cause < tributeCount) { v.attacker = cause; v.angryFor = 4; }
  const float d = hypotf(v.x - fromX, v.y - fromY);
  if (d > 0.5f) {  // Knocked back a little.
    const float px = (v.x - fromX) / d * 5, py = (v.y - fromY) / d * 5;
    if (!blocked(v.x + px, v.y)) v.x += px;
    if (!blocked(v.x, v.y + py)) v.y += py;
  }
  burst(v.x, v.y - 10, rgb(219,0,0), 5, 40, now);
  if (k == me) sound(GameAudio::Hurt, now);
  else if (nearViewer(v.x, v.y)) sound(GameAudio::Hit, now);
  if (v.hp <= 0) fall(k, cause, now);
}
// Steady harm from hunger and hazards.
void drain(int k, float amount, uint8_t cause, uint32_t now) {
  Tribute &v = tributes[k];
  if (!v.alive) return;
  v.hp -= amount;
  if (k == me && now - hurtSoundAt > 700) { hurtSoundAt = now; v.hurtFor = 0.2f; GameAudio::play(GameAudio::Hurt); }
  if (v.hp <= 0) fall(k, cause, now);
}
void hurtMutt(int m, float damage, float fromX, float fromY, uint32_t now) {
  Tribute &u = mutts[m];
  if (!u.alive) return;
  u.hp -= damage;
  u.hurtFor = 0.25f;
  const float d = hypotf(u.x - fromX, u.y - fromY);
  if (d > 0.5f) {
    const float px = (u.x - fromX) / d * 6, py = (u.y - fromY) / d * 6;
    if (!blocked(u.x + px, u.y)) u.x += px;
    if (!blocked(u.x, u.y + py)) u.y += py;
  }
  burst(u.x, u.y - 6, rgb(146,0,0), 5, 40, now);
  if (u.hp <= 0) {
    u.alive = false;
    burst(u.x, u.y - 6, rgb(73,73,73), 12, 50, now, 3);
    if (nearViewer(u.x, u.y)) sound(GameAudio::Pop, now);
  }
}

// ---- Fighting ---------------------------------------------------------------------------
// The closest tribute k can see.
int nearestEnemy(int k, float range) {
  const Tribute &t = tributes[k];
  int best = -1;
  for (int j = 0; j < tributeCount; ++j) {
    const Tribute &o = tributes[j];
    if (j == k || !o.alive) continue;
    const float d = dist(t, o);
    if (!canSee(o, d)) continue;
    if (d < range) { range = d; best = j; }
  }
  return best;
}
int nearestMutt(const Tribute &t, float range) {
  int best = -1;
  for (int m = 0; m < maxCritters; ++m) {
    if (!mutts[m].alive) continue;
    const float d = dist(t, mutts[m]);
    if (d < range) { range = d; best = m; }
  }
  return best;
}
void shoot(int k, float angle, uint32_t now) {
  Tribute &t = tributes[k];
  for (Arrow &a : arrows) {
    if (a.active) continue;
    a = {t.x + cosf(angle) * 6, t.y - 9 + sinf(angle) * 6, cosf(angle) * 190, sinf(angle) * 190, 0.9f, (int8_t)k, true};
    break;
  }
  t.arrows--;
  if (k == me || nearViewer(t.x, t.y)) sound(GameAudio::Bow, now);
}
// Swings or shoots at whatever is closest in reach; preferTarget is a tribute
// the attacker is after (or -1). On a guest console the host works out the hit.
void attack(int k, uint32_t now, int preferTarget = -1) {
  Tribute &t = tributes[k];
  if (!t.alive || t.attackIn > 0 || (stage != PLAY)) return;
  const bool bow = t.weapon == BOW && t.arrows > 0;
  const uint8_t w = (t.weapon == BOW && !bow) ? FISTS : t.weapon;
  t.attackIn = weapons[w].cooldown;
  t.swingFor = 0.25f;
  if (role == GUEST) {
    const uint8_t m[1] = {'T'};
    NetLink::send(m, 1);
    sound(bow ? GameAudio::Bow : w == FISTS ? GameAudio::Click : GameAudio::Sword, now);
    return;
  }
  if (bow) {
    // Aim at the closest enemy or critter in a clear line, else straight ahead.
    float bestD = weapons[BOW].reach, angle = t.heading;
    for (int j = 0; j < tributeCount; ++j) {
      const Tribute &o = tributes[j];
      if (j == k || !o.alive || !canSee(o, dist(t, o))) continue;
      const float d = dist(t, o) - (j == preferTarget ? 40 : 0);
      if (d < bestD && clearLine(t.x, t.y - 8, o.x, o.y - 8, false)) { bestD = d; angle = atan2f(o.y - t.y, o.x - t.x); }
    }
    for (const Tribute &u : mutts) {
      if (!u.alive) continue;
      const float d = dist(t, u);
      if (d < bestD && clearLine(t.x, t.y - 8, u.x, u.y - 6, false)) { bestD = d; angle = atan2f(u.y - t.y, u.x - t.x); }
    }
    t.heading = angle;
    shoot(k, angle, now);
    return;
  }
  const float reach = weapons[w].reach + 5;
  int bestJ = -1, bestM = -1;
  float bestD = reach;
  for (int j = 0; j < tributeCount; ++j) {
    const Tribute &o = tributes[j];
    if (j == k || !o.alive) continue;
    const float d = dist(t, o) - (j == preferTarget ? 4 : 0);
    if (d < bestD) { bestD = d; bestJ = j; }
  }
  for (int m = 0; m < maxCritters; ++m) {
    if (!mutts[m].alive) continue;
    const float d = dist(t, mutts[m]);
    if (d < bestD) { bestD = d; bestJ = -1; bestM = m; }
  }
  const bool loud = k == me || nearViewer(t.x, t.y);
  if (bestJ >= 0) {
    Tribute &o = tributes[bestJ];
    t.heading = atan2f(o.y - t.y, o.x - t.x);
    hurt(bestJ, weapons[w].damage * (0.85f + randf() * 0.3f), k, t.x, t.y, now);
    if (loud) sound(w == FISTS ? GameAudio::Hit : GameAudio::Sword, now);
  } else if (bestM >= 0) {
    Tribute &u = mutts[bestM];
    t.heading = atan2f(u.y - t.y, u.x - t.x);
    hurtMutt(bestM, weapons[w].damage, t.x, t.y, now);
    if (loud) sound(w == FISTS ? GameAudio::Hit : GameAudio::Sword, now);
  } else if (k == me) sound(GameAudio::Click, now);
}

// ---- Hazards ----------------------------------------------------------------------------
void hazardNews(uint8_t type, uint32_t now) {
  char text[32];
  snprintf(text, sizeof(text), "THE GAME MAKER SENT %s!", hazardInfo[type].verb);
  banner(text, type == GAS ? rgb(146,255,73) : type == FIRE ? rgb(255,146,0) : type == FLOOD ? rgb(109,182,255) : rgb(255,109,73), now);
  GameAudio::play(isArea(type) ? GameAudio::Warning : GameAudio::Siren);
}
void spawnCritters(float x, float y, uint8_t kind, uint32_t now) {
  const CritterInfo &info = critters[kind];
  int made = 0;
  for (Tribute &u : mutts) {
    if (u.alive || made >= info.count) continue;
    float mx = x, my = y;
    if (!openSpot(x, y, 0, 22, mx, my, false)) continue;
    memset(&u, 0, sizeof(u));
    u.x = u.showX = mx; u.y = u.showY = my;
    u.hp = info.hp; u.alive = true; u.life = info.life; u.target = -1; u.kind = kind;
    u.thinkIn = randf() * 0.3f;
    burst(mx, my - 6, kind == SQUIRREL ? rgb(146,91,36) : rgb(60,40,40), 6, 40, now, 3);
    ++made;
  }
}
// Releases a hazard at (x, y); false if the arena already has too many.
bool spawnHazard(uint8_t type, float x, float y, uint32_t now) {
  x = constrain(x, 16.0f, worldW - 16.0f);
  y = constrain(y, 16.0f, worldH - 16.0f);
  bool made = false;
  if (!isArea(type)) {
    float mx = x, my = y;
    if (blocked(x, y) && !openSpot(x, y, 8, 60, mx, my, false)) return false;
    spawnCritters(mx, my, type == SQUIRRELS ? SQUIRREL : MUTT, now);
    made = true;
  } else {
    for (Hazard &h : hazards) {
      if (h.active) continue;
      h = {x, y, 0, 0, type, true};
      made = true;
      break;
    }
  }
  if (!made) return false;
  hazardNews(type, now);
  if (role == HOST) {
    const uint8_t m[2] = {'H', type};
    NetLink::send(m, sizeof(m));
  }
  return true;
}
void stepHazards(float dt, uint32_t now) {
  for (Hazard &h : hazards) {
    if (!h.active) continue;
    const HazardInfo &info = hazardInfo[h.type];
    h.age += dt;
    const float fade = info.life - h.age;
    h.radius = info.radius * min(1.0f, h.age / info.grow) * constrain(fade / 1.5f, 0.0f, 1.0f);
    if (fade <= 0) { h.active = false; continue; }
    const uint8_t cause = h.type == GAS ? BY_GAS : h.type == FIRE ? BY_FIRE : BY_FLOOD;
    for (int k = 0; k < tributeCount; ++k)
      if (tributes[k].alive && inside(tributes[k].x, tributes[k].y, h)) drain(k, info.damage * dt, cause, now);
    for (Tribute &u : mutts)
      if (u.alive && h.type == FIRE && inside(u.x, u.y, h)) { u.hp -= info.damage * dt; u.alive = u.hp > 0; }
    // Fire burns supplies and the flood washes them away.
    if (h.type != GAS)
      for (Item &it : items)
        if (it.active && !it.gift && inside(it.x, it.y, h) && h.radius > 10) {
          it.active = false;
          burst(it.x, it.y, h.type == FIRE ? rgb(73,73,73) : rgb(182,219,255), 6, 30, now);
        }
    if (h.type == GAS && randInt(4) == 0) {
      const float a = randf() * 2 * PI, r = randf() * h.radius;
      puff(h.x + cosf(a) * r, h.y + sinf(a) * r, 0, -6, rgb(146,219,73), 900, now, 3);
    }
    if (h.type == FIRE && randInt(3) == 0) {
      const float a = randf() * 2 * PI, r = randf() * h.radius;
      puff(h.x + cosf(a) * r, h.y + sinf(a) * r - 6, 0, -22, randInt(2) ? rgb(255,219,0) : rgb(255,109,0), 500, now, 2);
    }
  }
}

void stepMutts(float dt, uint32_t now) {
  for (Tribute &u : mutts) {
    if (!u.alive) continue;
    const CritterInfo &info = critters[u.kind];
    u.life -= dt;
    u.attackIn -= dt;
    u.hurtFor -= dt;
    if (u.life <= 0) { u.alive = false; burst(u.x, u.y - 6, rgb(60,40,40), 8, 40, now, 3); continue; }
    u.thinkIn -= dt;
    if (u.thinkIn <= 0 || u.target < 0 || !tributes[u.target].alive) {
      u.thinkIn = 0.5f;
      int best = -1;
      float bestD = 400;
      for (int k = 0; k < tributeCount; ++k) {
        if (!tributes[k].alive) continue;
        const float d = dist(u, tributes[k]);
        if (d < bestD) { bestD = d; best = k; }
      }
      u.target = best;
      if (best >= 0) setGoal(u, tributes[best].x, tributes[best].y);
    }
    if (u.target < 0) { u.moving = false; continue; }
    Tribute &t = tributes[u.target];
    u.goalX = t.x; u.goalY = t.y;
    const float d = dist(u, t);
    if (d > (u.kind == SQUIRREL ? 8 : 11)) steer(u, dt, info.speed);
    else {
      u.moving = false;
      u.heading = atan2f(t.y - u.y, t.x - u.x);
      if (u.attackIn <= 0) {
        u.attackIn = info.biteEvery;
        hurt(u.target, info.bite, info.cause, u.x, u.y, now);
      }
    }
  }
}

void stepArrows(float dt, uint32_t now) {
  for (Arrow &a : arrows) {
    if (!a.active) continue;
    a.life -= dt;
    a.x += a.vx * dt;
    a.y += a.vy * dt;
    const uint8_t tile = tileUnder(a.x, a.y + 9);
    if (a.life <= 0 || tile == TREE || tile == ROCK || a.x < 0 || a.y < 0 || a.x > worldW || a.y > worldH) {
      a.active = false;
      continue;
    }
    for (int k = 0; k < tributeCount && a.active; ++k) {
      Tribute &o = tributes[k];
      if (k == a.owner || !o.alive) continue;
      if (fabsf(a.x - o.x) < 6 && fabsf(a.y - (o.y - 9)) < 10) {
        a.active = false;
        hurt(k, weapons[BOW].damage, a.owner, a.x - a.vx, a.y - a.vy, now);
      }
    }
    for (int m = 0; m < maxCritters && a.active; ++m)
      if (mutts[m].alive && fabsf(a.x - mutts[m].x) < 9 && fabsf(a.y - (mutts[m].y - 7)) < 8) {
        a.active = false;
        hurtMutt(m, weapons[BOW].damage, a.x - a.vx, a.y - a.vy, now);
      }
  }
}

// ---- Computer tributes ------------------------------------------------------------------
int nearestItem(const Tribute &t, int k, bool wantFood, bool wantWater, bool wantWeapon, float range) {
  int best = -1;
  for (int i = 0; i < maxItems; ++i) {
    const Item &it = items[i];
    if (!it.active || it.dropFor > 0 || (it.gift && it.owner != k)) continue;
    const bool ok = (wantWeapon && it.type <= I_BOW) || (wantFood && (it.type == I_FOOD || it.type == I_APPLE)) ||
                    (wantWater && (it.type == I_WATER || it.type == I_APPLE));
    if (!ok) continue;
    bool hot = false;
    for (const Hazard &h : hazards) hot |= inside(it.x, it.y, h, 12);
    if (hot) continue;
    const float d = hypotf(it.x - t.x, it.y - t.y);
    if (d < range) { range = d; best = i; }
  }
  return best;
}
// A sponsor's gift that landed for tribute k.
int giftFor(const Tribute &t, int k) {
  for (int i = 0; i < maxItems; ++i)
    if (items[i].active && items[i].gift && items[i].owner == k && items[i].dropFor <= 0 &&
        hypotf(items[i].x - t.x, items[i].y - t.y) < 80) return i;
  return -1;
}
bool armed(const Tribute &t) { return t.weapon == SWORD || t.weapon == TRIDENT || (t.weapon == BOW && t.arrows); }

void runFrom(Tribute &t, float fromX, float fromY, float distance) {
  const float base = atan2f(t.y - fromY, t.x - fromX);
  for (int i = 0; i < 9; ++i) {
    const float a = base + (i % 2 ? 1 : -1) * ((i + 1) / 2) * 0.45f;
    const float gx = constrain(t.x + cosf(a) * distance, 24.0f, worldW - 24.0f);
    const float gy = constrain(t.y + sinf(a) * distance, 24.0f, worldH - 24.0f);
    if (!blocked(gx, gy) && findPath(t, gx, gy)) { t.goalX = gx; t.goalY = gy; return; }
  }
  t.goalX = t.x; t.goalY = t.y;
}

void think(int k) {
  Tribute &t = tributes[k];
  t.thinkIn = 0.35f + randf() * 0.2f;
  t.target = t.targetMutt = -1;
  // Get out of gas, fire and floods first.
  for (const Hazard &h : hazards)
    if (inside(t.x, t.y, h, 18)) {
      t.mode = M_ESCAPE;
      runFrom(t, h.x, h.y, h.radius + 40 - hypotf(t.x - h.x, t.y - h.y));
      return;
    }
  // Mutts and squirrels: fight them when armed and healthy, otherwise run.
  const int m = nearestMutt(t, 70);
  if (m >= 0) {
    if (armed(t) && t.hp > 40) { t.mode = M_HUNT; t.targetMutt = m; setGoal(t, mutts[m].x, mutts[m].y); }
    else { t.mode = M_FLEE; runFrom(t, mutts[m].x, mutts[m].y, 90); }
    return;
  }
  // A sponsor's gift close by.
  const int g = giftFor(t, k);
  if (g >= 0) { t.mode = M_LOOT; setGoal(t, items[g].x, items[g].y); return; }
  // The bloodbath: some run for the cornucopia, the rest run for the woods.
  if (elapsed < 20 && !armed(t)) {
    if (t.bloodbath) {
      const int i = nearestItem(t, k, false, false, true, 999);
      if (i >= 0) { t.mode = M_LOOT; setGoal(t, items[i].x, items[i].y); return; }
      t.bloodbath = false;  // Nothing left to grab: run for the woods too.
    }
    if (!t.bloodbath && t.mode != M_WANDER) {
      float gx, gy;
      const float a = atan2f(t.y - centreY, t.x - centreX);
      if (openSpot(centreX + cosf(a) * 170, centreY + sinf(a) * 130, 0, 60, gx, gy)) {
        t.mode = M_WANDER;
        setGoal(t, gx, gy);
        return;
      }
    }
  }
  // Hit back at whoever just attacked, unless badly hurt.
  if (t.angryFor > 0 && t.attacker >= 0 && tributes[t.attacker].alive && (t.hp > 30 || finale)) {
    const Tribute &o = tributes[t.attacker];
    if (dist(t, o) < 60) { t.mode = M_HUNT; t.target = t.attacker; setGoal(t, o.x, o.y); return; }
  }
  // A bold tribute with a weapon goes hunting, until it tires of the chase;
  // fewer are bold once the bloodbath is over. The rest keep away from weapons.
  const bool bloodbath = elapsed < 30;
  const float range = finale ? 999 : t.weapon == BOW && t.arrows ? 110 : armed(t) ? (bloodbath ? 80 : 70) : 0;
  const int e = nearestEnemy(k, max(range, 70.0f));
  if (e >= 0) {
    const Tribute &o = tributes[e];
    const float d = dist(t, o);
    const int needed = bloodbath ? 40 : 65;
    const bool bold = finale ? t.hp > 25 || armed(t) : armed(t) && t.hp > 45 && t.calmFor <= 0 &&
                      (t.nerve >= needed || o.hp < 30 || (!armed(o) && t.nerve >= needed - 20));
    if (d < range && bold) {
      if (t.mode != M_HUNT || t.target != e) t.chaseFor = 0;
      t.mode = M_HUNT; t.target = e;
      setGoal(t, o.x, o.y);
      return;
    }
    if (d < 70 && armed(o) && (!armed(t) || t.hp < 40)) { t.mode = M_FLEE; runFrom(t, o.x, o.y, 100); return; }
  }
  // Hungry or thirsty.
  if (t.food < 45 || t.water < 45) {
    const int i = nearestItem(t, k, t.food < 45, t.water < 45, false, 320);
    if (i >= 0) { t.mode = M_FORAGE; setGoal(t, items[i].x, items[i].y); return; }
  }
  // Pick up a weapon.
  if (!armed(t)) {
    const int i = nearestItem(t, k, false, false, true, 200);
    if (i >= 0) { t.mode = M_LOOT; setGoal(t, items[i].x, items[i].y); return; }
  }
  // Top up on any supplies close by.
  if (t.food < 80 || t.water < 80) {
    const int i = nearestItem(t, k, t.food < 80, t.water < 80, false, 90);
    if (i >= 0) { t.mode = M_FORAGE; setGoal(t, items[i].x, items[i].y); return; }
  }
  // Wander, now and then picking somewhere new.
  if (t.mode != M_WANDER || hypotf(t.goalX - t.x, t.goalY - t.y) < 8 || randInt(12) == 0) {
    float gx, gy;
    if (openSpot(t.x, t.y, 50, 150, gx, gy)) { t.mode = M_WANDER; setGoal(t, gx, gy); }
  } else findPath(t, t.goalX, t.goalY);
}

void act(int k, float dt, uint32_t now) {
  Tribute &t = tributes[k];
  const float speed = 42;
  t.moving = false;
  if (t.mode == M_HUNT && t.targetMutt >= 0) {
    Tribute &u = mutts[t.targetMutt];
    if (!u.alive) { t.thinkIn = 0; return; }
    t.goalX = u.x; t.goalY = u.y;
    const float d = dist(t, u);
    if (d > weapons[t.weapon].reach - 2 || (t.weapon == BOW && !clearLine(t.x, t.y, u.x, u.y, false))) steer(t, dt, speed);
    else { t.heading = atan2f(u.y - t.y, u.x - t.x); attack(k, now); }
    return;
  }
  if (t.mode == M_HUNT && t.target >= 0) {
    Tribute &o = tributes[t.target];
    if (!o.alive) { t.thinkIn = 0; t.calmFor = 20 + randf() * 15; return; }
    // A long chase or a beating ends the fight for a while.
    t.chaseFor += dt;
    if (!finale && (t.chaseFor > 8 || (t.hp < 30 && t.angryFor <= 0))) {
      t.calmFor = 20 + randf() * 15;
      t.chaseFor = 0;
      t.mode = M_FLEE;
      runFrom(t, o.x, o.y, 110);
      return;
    }
    t.goalX = o.x; t.goalY = o.y;
    const float d = dist(t, o);
    if (t.weapon == BOW && t.arrows) {
      const bool sight = clearLine(t.x, t.y - 8, o.x, o.y - 8, false);
      if (d < 45) { const float a = atan2f(t.y - o.y, t.x - o.x); walk(t, cosf(a), sinf(a), dt, speed * 0.8f); }
      else if (d > 115 || !sight) steer(t, dt, speed);
      if (sight && d < 125) attack(k, now, t.target);
      return;
    }
    const uint8_t w = armed(t) ? t.weapon : FISTS;
    if (d > weapons[w].reach - 3) steer(t, dt, speed);
    else { t.heading = atan2f(o.y - t.y, o.x - t.x); attack(k, now, t.target); }
    return;
  }
  steer(t, dt, t.mode == M_FLEE || t.mode == M_ESCAPE ? speed * 1.12f : speed, t.mode == M_FORAGE || t.mode == M_LOOT ? 2 : 4);
  // Notice getting stuck behind something and think again.
  if (t.moving) {
    if (hypotf(t.x - t.lastX, t.y - t.lastY) < 0.2f) t.stuckFor += dt;
    else t.stuckFor = 0;
    if (t.stuckFor > 0.6f) { t.stuckFor = 0; t.mode = M_WAIT; t.thinkIn = 0; }
  }
  t.lastX = t.x; t.lastY = t.y;
}

// ---- Supplies ---------------------------------------------------------------------------
void consume(int k, Item &it, uint32_t now) {
  Tribute &t = tributes[k];
  if (it.type == I_FOOD) t.food = min(100.0f, t.food + 35);
  else if (it.type == I_WATER) t.water = min(100.0f, t.water + 35);
  else { t.food = min(100.0f, t.food + 40); t.water = min(100.0f, t.water + 25); t.hp = min(100.0f, t.hp + 15); }
  it.active = false;
  t.eatItem = -1;
  t.eatTime = 0;
  if (k == me) {
    GameAudio::play(GameAudio::Feed);
    banner(it.type == I_WATER ? "AH, FRESH WATER!" : it.type == I_FOOD ? "FOOD! YUM!" : "A JUICY APPLE!", rgb(146,255,146), now);
  }
  burst(it.x, it.y, it.type == I_WATER ? rgb(109,182,255) : rgb(255,219,109), 8, 30, now);
}
void pickupNews(uint8_t type, uint32_t now) {
  GameAudio::play(GameAudio::Pop);
  char text[32];
  if (type == I_BOW) snprintf(text, sizeof(text), "BOW AND ARROWS!");
  else if (type == I_BANDAGE) snprintf(text, sizeof(text), "BANDAGED UP! +40 HEALTH");
  else snprintf(text, sizeof(text), "YOU GOT %s!", itemNames[type]);
  banner(text, COLOR_GOLD, now);
}
void supplies(int k, float dt, uint32_t now) {
  Tribute &t = tributes[k];
  int on = -1;
  for (int i = 0; i < maxItems; ++i) {
    Item &it = items[i];
    if (!it.active || it.dropFor > 0 || (it.gift && it.owner != k)) continue;
    if (fabsf(it.x - t.x) > 9 || fabsf(it.y - t.y) > 9) continue;
    if (it.type == I_TORCH) t.torch = true;
    else if (it.type == I_BANDAGE) t.hp = min(100.0f, t.hp + 40);
    else if (it.type <= I_BOW) {
      // Weapons are picked up at once, by anyone without one (sponsor gifts always).
      const uint8_t w = it.type + 1;
      if (w == BOW && t.weapon == BOW) { t.arrows = min(15, t.arrows + 5); }
      else if (!armed(t) || it.gift) {
        if (it.gift) dropWeapon(t);
        t.weapon = w;
        t.arrows = w == BOW ? 6 : 0;
      } else continue;
    } else { on = i; continue; }  // Food and water take three seconds.
    it.active = false;
    if (k == me) pickupNews(it.type, now);
  }
  if (on >= 0 && on == t.eatItem) {
    t.eatTime += dt;
    if (t.eatTime >= 3) consume(k, items[on], now);
  } else { t.eatItem = on; t.eatTime = 0; }
}
void spawnSupplies(float dt) {
  spawnIn -= dt;
  if (spawnIn > 0) return;
  spawnIn = 4 + randf() * 3;
  if (countSupplies() >= 9) return;
  float x, y;
  // Usually near someone still alive, so supplies are worth looking for.
  const int k = randInt(tributeCount);
  const float ax = tributes[k].alive ? tributes[k].x : 40 + randf() * (worldW - 80);
  const float ay = tributes[k].alive ? tributes[k].y : 40 + randf() * (worldH - 80);
  if (!openSpot(ax, ay, 60, 180, x, y)) return;
  addItem(randInt(2) ? I_FOOD : I_WATER, x, y);
}
void giftNews(int k, uint8_t type, uint32_t now) {
  if (k != me) return;
  char text[32];
  snprintf(text, sizeof(text), "A SPONSOR SENT YOU %s!", itemNames[giftItems[type & 3]]);
  banner(text, COLOR_GOLD, now);
  GameAudio::play(GameAudio::Happy);
}
// A sponsor's gift (0 sword, 1 apple, 2 torch, 3 bandages) parachutes down next to tribute k.
bool gift(int k, uint8_t type, uint32_t now) {
  if (k < 0 || k >= tributeCount || !tributes[k].alive) return false;
  const Tribute &p = tributes[k];
  float x = p.x, y = p.y;
  openSpot(p.x, p.y, 14, 28, x, y, false);
  if (addItem(giftItems[type & 3], x, y, k) < 0) return false;
  giftNews(k, type, now);
  if (role == HOST) {
    const uint8_t m[3] = {'S', (uint8_t)k, type};
    NetLink::send(m, sizeof(m));
  }
  return true;
}

// Without a Game Maker the arena throws in hazards and gifts by itself.
void autoMaker(float dt, uint32_t now) {
  makerIn -= dt;
  giftIn -= dt;
  if (makerIn <= 0) {
    makerIn = (finale ? 12 : 20) + randf() * 12;
    const uint8_t type = night ? SQUIRRELS : randInt(4);
    int k = randInt(100) < 45 ? randomHuman() : -1;
    for (int tries = 0; k < 0 && tries < 12; ++tries) { const int j = randInt(tributeCount); if (tributes[j].alive) k = j; }
    if (k >= 0) {
      const Tribute &v = tributes[k];
      const bool far = !isArea(type);
      float x, y;
      if (openSpot(v.x, v.y, far ? 90 : 50, far ? 130 : 80, x, y, false)) spawnHazard(type, x, y, now);
    }
  }
  if (giftIn <= 0) {
    giftIn = 6;
    const int k = randomHuman();
    if (k < 0) return;
    const Tribute &p = tributes[k];
    if (night && !p.torch && randInt(3) == 0) { gift(k, 2, now); giftIn = 40; }
    else if (night && p.hp < 45) { gift(k, 3, now); giftIn = 45; }
    else if (p.food < 25 || p.water < 25 || p.hp < 30) { gift(k, 1, now); giftIn = 50; }
    else if (!armed(p) && elapsed > 60 && randInt(4) == 0) { gift(k, 0, now); giftIn = 70; }
  }
}

// ---- The arena --------------------------------------------------------------------------
struct Control { float turn; bool forward, touch; float tx, ty; };

void setupRoster(const uint8_t *looks) {
  for (int k = 0; k < tributeCount; ++k) {
    Tribute &t = tributes[k];
    memset(&t, 0, sizeof(t));
    // Tribute 0 starts at the top, behind the horn; its mouth faces south.
    const float a = -PI / 2 + k * 2 * PI / tributeCount;
    t.homeX = t.x = t.showX = centreX + cosf(a) * 76;
    t.homeY = t.y = t.showY = centreY + sinf(a) * 62;
    t.heading = atan2f(centreY - t.y, centreX - t.x);
    t.hp = 100; t.food = t.water = 50;
    t.alive = true;
    t.eatItem = t.target = t.targetMutt = t.attacker = -1;
    t.girl = looks[k * 2] & 1;
    t.skin = (looks[k * 2] >> 1) & 3;
    t.hair = (looks[k * 2] >> 3) & 3;
    t.shirt = looks[k * 2 + 1] % shirtCount;
  }
  aliveCount = tributeCount;
}
uint8_t myLook() { return (avatarGirl ? 1 : 0) | avatarSkin << 1 | avatarHair << 3; }
// Random looks for the computer tributes, in shirts nobody has picked.
void fillCpuLooks(uint8_t *looks, const bool *taken) {
  uint8_t shirts[shirtCount], n = 0;
  for (int i = 0; i < shirtCount; ++i) if (!taken[i]) shirts[n++] = i;
  if (!n) for (int i = 0; i < shirtCount; ++i) shirts[n++] = i;
  for (int i = n - 1; i > 0; --i) { const int j = randInt(i + 1); const uint8_t s = shirts[i]; shirts[i] = shirts[j]; shirts[j] = s; }
  int next = 0;
  for (int k = 0; k < tributeCount; ++k) {
    if (human(k)) continue;
    looks[k * 2] = (k % 2 ? 1 : 0) | randInt(skinCount) << 1 | randInt(hairCount) << 3;
    looks[k * 2 + 1] = shirts[next++ % n];
  }
}

void resetArena(const uint8_t *looks, uint32_t now) {
  prepareTiles();
  setupRoster(looks);
  memset(items, 0, sizeof(items));
  memset(hazards, 0, sizeof(hazards));
  memset(mutts, 0, sizeof(mutts));
  memset(arrows, 0, sizeof(arrows));
  memset(puffs, 0, sizeof(puffs));
  memset(pendingAttack, 0, sizeof(pendingAttack));
  // The cornucopia's supplies, spilling out of its mouth.
  const struct { uint8_t type; int16_t x, y; } loot[] = {
    {I_SWORD, 236, 214}, {I_BOW, 254, 220}, {I_TRIDENT, 272, 216}, {I_SWORD, 290, 210}, {I_BOW, 220, 204},
    {I_SWORD, 246, 232}, {I_BOW, 284, 228}, {I_FOOD, 230, 226}, {I_WATER, 264, 234}, {I_FOOD, 300, 222},
    {I_WATER, 212, 218}};
  for (const auto &l : loot) addItem(l.type, l.x, l.y);
  for (int k = 0; k < tributeCount; ++k) {
    tributes[k].bloodbath = randInt(100) < 55;
    tributes[k].nerve = randInt(100);
  }
  elapsed = 0;
  countdownLeft = countdownTime;
  spawnIn = 4; makerIn = 25; giftIn = 30;
  finale = night = false;
  endAt = 0;
  winner = -1;
  lastBeep = -1;
  bannerAt = 0;
  armedTool = -1;
  zoom = confirmLeave = false;
  for (uint32_t &r : toolReady) r = now;
  focus = -1;
  fixFocus();
  lastStep = lastSnap = lastMove = now;
  stage = COUNTDOWN;
}

void loadRecords() {
  Preferences prefs;
  prefs.begin("hungry", true);
  wins = prefs.getUShort("wins", 0);
  games = prefs.getUShort("games", 0);
  bestPlace = prefs.getUChar("best", 0);
  prefs.end();
}
void saveRecords() {
  Preferences prefs;
  prefs.begin("hungry", false);
  prefs.putUShort("wins", wins);
  prefs.putUShort("games", games);
  prefs.putUChar("best", bestPlace);
  prefs.end();
}

// This console's result, once the games are over.
void applyResult() {
  armedTool = -1;
  confirmLeave = false;
  stage = OVER;
  endAt = 0;
  if (me < 0) return;
  const Tribute &p = tributes[me];
  resultWon = winner == me;
  resultPlace = resultWon ? 1 : p.place;
  resultCause = p.cause;
  resultKills = p.kills;
  ++games;
  if (resultWon) ++wins;
  newBest = resultPlace && (!bestPlace || resultPlace < bestPlace);
  if (newBest) bestPlace = resultPlace;
  saveRecords();
  if (!resultWon) GameAudio::play(GameAudio::Lose);
  else if (role == GUEST) GameAudio::play(GameAudio::Win);
}
void finishGame(uint32_t now) {
  if (aliveCount <= 1) for (int k = 0; k < tributeCount; ++k) if (tributes[k].alive) winner = k;
  if (winner >= 0) tributes[winner].place = 1;
  resultSeconds = (uint16_t)elapsed;
  if (role == HOST) {
    uint8_t m[4 + tributeCount * 3];
    m[0] = 'O';
    m[1] = resultSeconds & 255; m[2] = resultSeconds >> 8;
    m[3] = winner >= 0 ? winner : 255;
    for (int k = 0; k < tributeCount; ++k) {
      m[4 + k * 3] = tributes[k].place;
      m[5 + k * 3] = tributes[k].cause;
      m[6 + k * 3] = tributes[k].kills;
    }
    NetLink::send(m, sizeof(m));
  }
  applyResult();
  (void)now;
}

void nightNews(uint32_t now) {
  armedTool = -1;
  if (night) { banner("NIGHT FALLS...", rgb(146,146,255), now); GameAudio::note(220, 400); }
  else { banner("THE SUN RISES", COLOR_GOLD, now); GameAudio::note(660, 300); }
}

// Walking your own tribute.
void localControl(Tribute &p, const Control &c, float dt) {
  p.moving = false;
  p.heading = wrapAngle(p.heading + c.turn * 3.2f * dt);
  if (c.touch) {
    const float dx = c.tx - p.x, dy = c.ty - p.y, d = hypotf(dx, dy);
    if (d > 5) walk(p, dx / d, dy / d, dt, 46);
  } else if (c.forward) walk(p, cosf(p.heading), sinf(p.heading), dt, 46);
}

// Beeps each time the countdown reaches a new number.
void countdownBeep() {
  const int left = (int)ceilf(countdownLeft);
  if (left != lastBeep && left > 0) { lastBeep = left; GameAudio::note(left <= 3 ? 660 : 440, 120); }
}
void beginPlay(uint32_t now) {
  stage = PLAY;
  countdownLeft = 0;
  GameAudio::note(880, 500);
  banner("LET THE GAMES BEGIN!", COLOR_GOLD, now);
}

// One step of the arena, on the console that runs it.
void step(float dt, const Control &c, uint32_t now) {
  for (Tribute &t : tributes) { t.attackIn -= dt; t.hurtFor -= dt; t.swingFor -= dt; t.calmFor -= dt; t.angryFor -= dt; }
  for (Tribute &u : mutts) u.hurtFor -= dt;
  if (me >= 0 && tributes[me].alive && !autopilot) localControl(tributes[me], c, dt);
  // Attacks from the other consoles land as soon as they're allowed.
  for (int k = 0; k < tributeCount; ++k) {
    if (pendingAttack[k] <= 0) continue;
    pendingAttack[k] -= dt;
    if (tributes[k].attackIn <= 0 && stage == PLAY) { attack(k, now); pendingAttack[k] = 0; }
  }
  if (stage == COUNTDOWN) {
    countdownLeft -= dt;
    countdownBeep();
    // Stepping off early sets off the platform.
    for (int k = 0; k < tributeCount; ++k) {
      Tribute &p = tributes[k];
      if (!human(k) || !p.alive || hypotf(p.x - p.homeX, p.y - p.homeY) <= 7) continue;
      burst(p.x, p.y - 6, rgb(255,182,0), 24, 90, now, 3);
      burst(p.x, p.y - 6, rgb(73,73,73), 16, 60, now, 4);
      fall(k, BY_MINE, now);
    }
    if (countdownLeft <= 0) {
      beginPlay(now);
      if (role == HOST) { const uint8_t m = 'B'; NetLink::send(&m, 1); }
    }
    if (endAt && now >= endAt) finishGame(now);
    return;
  }
  elapsed += dt;
  if (!finale && elapsed >= finaleTime) {
    finale = true;
    banner("THE FINALE! EVERYONE IS HUNTING!", rgb(255,73,73), now);
    GameAudio::play(GameAudio::Siren);
  }
  if (isNight(elapsed) != night) { night = !night; nightNews(now); }
  for (int k = 0; k < tributeCount; ++k) {
    Tribute &t = tributes[k];
    if (!t.alive || (human(k) && !(autopilot && k == me))) continue;
    t.thinkIn -= dt;
    if (t.thinkIn <= 0) think(k);
    act(k, dt, now);
  }
  // Tributes don't stand on top of each other.
  for (int a = 0; a < tributeCount; ++a)
    for (int b = a + 1; b < tributeCount; ++b) {
      Tribute &s = tributes[a], &t = tributes[b];
      if (!s.alive || !t.alive) continue;
      const float dx = t.x - s.x, dy = t.y - s.y, d = hypotf(dx, dy);
      if (d >= 9 || d < 0.01f) continue;
      const float push = (9 - d) / 2 / d;
      if (!blocked(t.x + dx * push, t.y + dy * push)) { t.x += dx * push; t.y += dy * push; }
      if (!blocked(s.x - dx * push, s.y - dy * push)) { s.x -= dx * push; s.y -= dy * push; }
    }
  for (int k = 0; k < tributeCount; ++k) {
    Tribute &t = tributes[k];
    if (!t.alive) continue;
    t.food = max(0.0f, t.food - hungerRate * dt);
    t.water = max(0.0f, t.water - hungerRate * dt);
    const int empty = (t.food <= 0) + (t.water <= 0);
    if (empty) drain(k, 1.5f * empty * dt, BY_HUNGER, now);
    else if (t.food > 50 && t.water > 50 && t.hurtFor < -3) t.hp = min(100.0f, t.hp + 0.5f * dt);  // Well fed: slowly heal.
    if (t.alive) supplies(k, dt, now);
  }
  stepMutts(dt, now);
  stepArrows(dt, now);
  stepHazards(dt, now);
  for (Item &it : items) if (it.active && it.dropFor > 0) it.dropFor -= dt;
  spawnSupplies(dt);
  if (!maker) autoMaker(dt, now);
  if (endAt && now >= endAt) finishGame(now);
}

// ---- The link ---------------------------------------------------------------------------
// Messages. Host to everyone: A snapshot (fast), G start of the countdown,
// B the countdown is over, K a tribute fell, H hazard released, S sponsor
// gift, O results, R play again, Y who's ready, D a player left. Joined console
// to host: L its look (ready), M where its tribute is (fast), T it attacks.
uint8_t facingOf(float heading) {
  const float c = cosf(heading), s = sinf(heading);
  if (fabsf(c) > fabsf(s) * 0.9f) return c >= 0 ? 2 : 3;  // Right, left.
  return s > 0 ? 0 : 1;                                     // Down, up.
}
const float facingHeading[4] = {PI / 2, -PI / 2, 0, PI};

// At most 5 + 70 + 49 + 17 + 31 + 19 = 191 bytes.
void sendSnapshot() {
  uint8_t m[NetLink::maxPayload];
  int n = 0;
  m[n++] = 'A';
  m[n++] = (stage == COUNTDOWN ? 0 : 1) | night << 6 | finale << 7;
  m[n++] = (uint8_t)max(0, (int)ceilf(countdownLeft));
  const uint16_t secs = (uint16_t)elapsed;
  m[n++] = secs & 255; m[n++] = secs >> 8;
  for (const Tribute &t : tributes) {
    m[n++] = (uint8_t)(t.x / 2);
    m[n++] = (uint8_t)(t.y / 2);
    m[n++] = (uint8_t)constrain((int)ceilf(t.hp), 0, 100);
    m[n++] = facingOf(t.heading) | t.weapon << 2 | t.moving << 4 | (t.hurtFor > 0) << 5 | (t.swingFor > 0) << 6 | t.alive << 7;
    m[n++] = (uint8_t)t.food;
    m[n++] = (uint8_t)t.water;
    const int eat = t.eatItem >= 0 ? min(7, (int)(t.eatTime * 2.5f)) : 0;
    m[n++] = min(15, (int)t.arrows) | eat << 4 | t.torch << 7;
  }
  const int itemsAt = n++;
  m[itemsAt] = 0;
  for (const Item &it : items) {
    if (!it.active) continue;
    m[n++] = it.type | it.gift << 3 | (it.dropFor > 0) << 4;
    m[n++] = (uint8_t)(it.x / 2);
    m[n++] = (uint8_t)(it.y / 2);
    ++m[itemsAt];
  }
  const int hazardsAt = n++;
  m[hazardsAt] = 0;
  for (const Hazard &h : hazards) {
    if (!h.active) continue;
    m[n++] = h.type;
    m[n++] = (uint8_t)(h.x / 2);
    m[n++] = (uint8_t)(h.y / 2);
    m[n++] = (uint8_t)h.radius;
    ++m[hazardsAt];
  }
  const int muttsAt = n++;
  m[muttsAt] = 0;
  for (const Tribute &u : mutts) {
    if (!u.alive) continue;
    m[n++] = (uint8_t)(u.x / 2);
    m[n++] = (uint8_t)(u.y / 2);
    m[n++] = (cosf(u.heading) < 0) | ((int)(u.walkTime * 8) & 1) << 1 | (u.hurtFor > 0) << 2 | u.moving << 3 | u.kind << 4;
    ++m[muttsAt];
  }
  const int arrowsAt = n++;
  m[arrowsAt] = 0;
  for (const Arrow &a : arrows) {
    if (!a.active) continue;
    m[n++] = (uint8_t)(a.x / 2);
    m[n++] = (uint8_t)(a.y / 2);
    m[n++] = (uint8_t)min(255.0f, (float)((atan2f(a.vy, a.vx) + PI) * 128 / PI));
    ++m[arrowsAt];
  }
  NetLink::sendFast(m, n);
}

// A joined console's copy of the arena. Its own tribute keeps the position it
// walked to; the host says how everyone is doing.
void takeSnapshot(const uint8_t *d, int len, uint32_t now) {
  if (len < 5 + tributeCount * 7 + 4) return;
  int n = 1;
  const uint8_t phase = d[n++];
  const uint8_t left = d[n++];
  elapsed = d[n] | d[n + 1] << 8; n += 2;
  if ((bool)(phase & 128) != finale) {
    finale = phase & 128;
    if (finale) { banner("THE FINALE! EVERYONE IS HUNTING!", rgb(255,73,73), now); GameAudio::play(GameAudio::Siren); }
  }
  if ((bool)(phase & 64) != night) { night = phase & 64; nightNews(now); }
  aliveCount = 0;
  for (int k = 0; k < tributeCount; ++k) {
    Tribute &t = tributes[k];
    const float x = d[n] * 2, y = d[n + 1] * 2, hp = d[n + 2];
    const uint8_t f = d[n + 3], extra = d[n + 6];
    const float food = d[n + 4], water = d[n + 5];
    n += 7;
    const bool alive = f & 128;
    const uint8_t weapon = (f >> 2) & 3;
    if (k == me) {
      if (hp < t.hp - 0.5f) t.hurtFor = 0.2f;
      if (hp < t.hp - 0.5f && now - hurtSoundAt > 300) { hurtSoundAt = now; GameAudio::play(GameAudio::Hurt); }
      if (water > t.water + 10) { GameAudio::play(GameAudio::Feed); banner(food > t.food + 10 ? "A JUICY APPLE!" : "AH, FRESH WATER!", rgb(146,255,146), now); }
      else if (food > t.food + 10) { GameAudio::play(GameAudio::Feed); banner("FOOD! YUM!", rgb(146,255,146), now); }
      if (weapon != t.weapon && weapon != FISTS) pickupNews(weapon - 1, now);
      if ((extra & 128) && !t.torch) pickupNews(I_TORCH, now);
      if (hp > t.hp + 30) pickupNews(I_BANDAGE, now);
      if (!alive) { t.x = x; t.y = y; t.moving = false; }
    } else {
      t.x = x; t.y = y;
      t.heading = facingHeading[f & 3];
      t.moving = f & 16;
      if (t.moving) t.walkTime += 0.08f;
      t.hurtFor = (f & 32) ? 0.1f : 0;
      t.swingFor = (f & 64) ? 0.2f : 0;
      if (alive && (!t.alive || hypotf(t.showX - x, t.showY - y) > 40)) { t.showX = x; t.showY = y; }
    }
    t.weapon = weapon;
    t.hp = hp; t.food = food; t.water = water;
    t.arrows = extra & 15;
    t.eatTime = ((extra >> 4) & 7) / 2.5f;
    t.eatItem = (extra >> 4) & 7 ? 0 : -1;
    t.torch = extra & 128;
    t.alive = alive;
    aliveCount += alive;
  }
  memset(items, 0, sizeof(items));
  int count = d[n++];
  for (int i = 0; i < count && i < maxItems && n + 3 <= len; ++i) {
    items[i] = {(float)(d[n + 1] * 2), (float)(d[n + 2] * 2), (d[n] & 16) ? 1.0f : 0.0f, (uint8_t)(d[n] & 7), true, (d[n] & 8) != 0, -1};
    n += 3;
  }
  memset(hazards, 0, sizeof(hazards));
  count = n < len ? d[n++] : 0;
  for (int i = 0; i < count && i < maxHazards && n + 4 <= len; ++i) {
    hazards[i] = {(float)(d[n + 1] * 2), (float)(d[n + 2] * 2), 1, (float)d[n + 3], (uint8_t)(d[n] & 7), true};
    n += 4;
  }
  for (Tribute &u : mutts) u.alive = false;
  count = n < len ? d[n++] : 0;
  for (int i = 0; i < count && i < maxCritters && n + 3 <= len; ++i) {
    Tribute &u = mutts[i];
    u.x = u.showX = d[n] * 2; u.y = u.showY = d[n + 1] * 2;
    u.heading = (d[n + 2] & 1) ? PI : 0;
    u.walkTime = (d[n + 2] & 2) ? 0.2f : 0;
    u.hurtFor = (d[n + 2] & 4) ? 0.1f : 0;
    u.moving = d[n + 2] & 8;
    u.kind = (d[n + 2] >> 4) & 1;
    u.alive = true;
    n += 3;
  }
  memset(arrows, 0, sizeof(arrows));
  count = n < len ? d[n++] : 0;
  for (int i = 0; i < count && i < maxArrows && n + 3 <= len; ++i) {
    const float a = d[n + 2] * PI / 128 - PI;
    arrows[i] = {(float)(d[n] * 2), (float)(d[n + 1] * 2), cosf(a), sinf(a), 1, -1, true};
    n += 3;
  }
  // This console counts down by itself; follow the host if they drift apart.
  if (stage != COUNTDOWN) return;
  if (phase & 63) beginPlay(now);
  else if (fabsf(countdownLeft - (left - 0.5f)) > 1) countdownLeft = left;
}

void sendMove() {
  const Tribute &p = tributes[me];
  const uint16_t x = (uint16_t)(p.x * 8), y = (uint16_t)(p.y * 8);
  const uint8_t m[7] = {'M', (uint8_t)(x & 255), (uint8_t)(x >> 8), (uint8_t)(y & 255), (uint8_t)(y >> 8),
                        (uint8_t)min(255.0f, (float)((wrapAngle(p.heading) + PI) * 128 / PI)), (uint8_t)p.moving};
  NetLink::sendFast(m, sizeof(m));
}

// Host: tells everyone who is linked and who has picked a look.
void sendReady() {
  readyMask = presentMask = 0;
  for (int s = 0; s < maxHumans; ++s) {
    if (present[s]) presentMask |= 1 << s;
    if (ready[s]) readyMask |= 1 << s;
  }
  if (role != HOST) return;
  const uint8_t m[3] = {'Y', readyMask, presentMask};
  NetLink::send(m, sizeof(m));
}

void startSolo(uint32_t now) {
  rng = (uint32_t)esp_random() | 1;
  memset(slotOf, -1, sizeof(slotOf));
  slotOf[0] = 0;
  me = 0;
  uint8_t looks[tributeCount * 2];
  bool taken[shirtCount] = {};
  looks[0] = myLook(); looks[1] = avatarShirt;
  taken[avatarShirt] = true;
  fillCpuLooks(looks, taken);
  resetArena(looks, now);
}
// Host: everyone is ready, so the games begin.
void startHosted(uint32_t now) {
  rng = (uint32_t)esp_random() | 1;
  memset(slotOf, -1, sizeof(slotOf));
  uint8_t looks[tributeCount * 2];
  bool taken[shirtCount] = {};
  for (int s = 0; s < maxHumans; ++s) {
    const int k = tributeOf(s);
    if (!present[s] || !ready[s] || k < 0) continue;
    slotOf[k] = s;
    looks[k * 2] = slotLooks[s][0];
    looks[k * 2 + 1] = slotLooks[s][1] % shirtCount;
    taken[looks[k * 2 + 1]] = true;
  }
  fillCpuLooks(looks, taken);
  me = maker ? -1 : 0;
  resetArena(looks, now);
  uint8_t m[1 + tributeCount * 3];
  m[0] = 'G';
  memcpy(m + 1, looks, tributeCount * 2);
  memcpy(m + 1 + tributeCount * 2, slotOf, tributeCount);
  NetLink::send(m, sizeof(m));
}
void startFromHost(const uint8_t *d, uint32_t now) {
  memcpy(slotOf, d + 1 + tributeCount * 2, tributeCount);
  me = -1;
  for (int k = 0; k < tributeCount; ++k) if (slotOf[k] == NetLink::playerIndex) me = k;
  resetArena(d + 1, now);
}
// Host: starts once every console playing a tribute has picked its look.
void checkStart(uint32_t now) {
  if (role != HOST || (stage != AVATAR && stage != WAITING)) return;
  int players = 0;
  for (int s = 0; s < maxHumans; ++s) {
    if (!present[s] || tributeOf(s) < 0) continue;
    if (!ready[s]) return;
    ++players;
  }
  if (players) startHosted(now);
}
void leave();
// Host: a console left. Its tribute carries on, played by the computer.
void dropPlayer(int s, uint32_t now) {
  if (s < 0 || s >= maxHumans) return;
  present[s] = ready[s] = false;
  for (int k = 0; k < tributeCount; ++k) {
    if (slotOf[k] != s) continue;
    slotOf[k] = -1;
    tributes[k].mode = M_WAIT;
    tributes[k].thinkIn = 0;
    const uint8_t m[2] = {'D', (uint8_t)k};
    NetLink::send(m, sizeof(m));
  }
  char text[32];
  snprintf(text, sizeof(text), "PLAYER %d LEFT", s + 1);
  banner(text, rgb(182,182,219), now);
  sendReady();
  int guests = 0;
  for (int i = 1; i < maxHumans; ++i) guests += present[i];
  if (maker && !guests) {  // Nobody left to play.
    leave();
    banner("EVERYONE LEFT THE GAMES", rgb(182,182,219), now);
    return;
  }
  if (stage == COUNTDOWN || stage == PLAY) checkEnd(now);
  else checkStart(now);
}
// Host: everyone back to choosing a look for another round.
void rematch() {
  for (bool &r : ready) r = false;
  const uint8_t m[1] = {'R'};
  NetLink::send(m, 1);
  stage = maker ? WAITING : AVATAR;
  confirmLeave = false;
  sendReady();
}
// The lobby has started: the host either runs the games or plays tribute 0.
void joined() {
  memset(present, 0, sizeof(present));
  memset(ready, 0, sizeof(ready));
  confirmLeave = false;
  if (NetLink::isHost) {
    role = HOST;
    maker = hostMaker;
    me = maker ? -1 : 0;
    for (int s = 0; s < NetLink::playerCount && s < maxHumans; ++s) present[s] = true;
    stage = maker ? WAITING : AVATAR;
    sendReady();
  } else {
    role = GUEST;
    maker = false;
    hostMaker = NetLink::startInfo[0];
    me = tributeOf(NetLink::playerIndex);
    stage = AVATAR;
  }
}

void pollNet(uint32_t now) {
  if (role == HOST) for (int s; (s = NetLink::dropped()) >= 0 && role == HOST;) dropPlayer(s, now);
  if (role == SOLO) return;
  NetLink::Message msg;
  while (NetLink::receive(msg)) {
    const uint8_t *d = msg.data;
    if (!msg.len) continue;
    const bool inGame = stage == COUNTDOWN || stage == PLAY;
    if (role == HOST) {
      const int s = msg.from;
      int k = -1;
      for (int i = 0; i < tributeCount; ++i) if (slotOf[i] == s) k = i;
      if (d[0] == 'L' && msg.len >= 3 && s < maxHumans && (stage == AVATAR || stage == WAITING)) {
        slotLooks[s][0] = d[1];
        slotLooks[s][1] = d[2];
        ready[s] = true;
        sendReady();
        checkStart(now);
      } else if (d[0] == 'M' && msg.len >= 7 && k >= 0 && inGame && tributes[k].alive) {
        Tribute &t = tributes[k];
        t.x = (d[1] | d[2] << 8) / 8.0f;
        t.y = (d[3] | d[4] << 8) / 8.0f;
        t.heading = d[5] * PI / 128 - PI;
        t.moving = d[6];
        if (t.moving) t.walkTime += 0.06f;
      } else if (d[0] == 'T' && k >= 0 && inGame) pendingAttack[k] = 0.3f;
      continue;
    }
    switch (d[0]) {  // A joined console; 'L', 'M' and 'T' from the others are passed along, and ignored.
      case 'A': if (inGame) takeSnapshot(d, msg.len, now); break;
      case 'G': if (msg.len >= 1 + tributeCount * 3) startFromHost(d, now); break;
      case 'B': if (stage == COUNTDOWN) beginPlay(now); break;
      case 'K':
        if (msg.len >= 3 && d[1] < tributeCount) {
          const Tribute &v = tributes[d[1]];
          burst(v.x, v.y - 8, rgb(255,255,255), 12, 60, now, 3);
          fallBanner(d[1], d[2], now);
        }
        break;
      case 'H': if (msg.len >= 2 && d[1] < 5) hazardNews(d[1], now); break;
      case 'S': if (msg.len >= 3) giftNews(d[1], d[2], now); break;
      case 'O':
        if (msg.len >= 4 + tributeCount * 3) {
          resultSeconds = d[1] | d[2] << 8;
          winner = d[3] < tributeCount ? d[3] : -1;
          for (int i = 0; i < tributeCount; ++i) {
            tributes[i].place = d[4 + i * 3];
            tributes[i].cause = d[5 + i * 3];
            tributes[i].kills = d[6 + i * 3];
          }
          applyResult();
        }
        break;
      case 'R': stage = AVATAR; confirmLeave = false; break;
      case 'Y': if (msg.len >= 3) { readyMask = d[1]; presentMask = d[2]; } break;
      case 'D': if (msg.len >= 2 && d[1] < tributeCount) slotOf[d[1]] = -1; break;
    }
  }
}

// ---- Drawing ----------------------------------------------------------------------------
const uint8_t *tributeRemap(const Tribute &t) {
  static uint8_t table[256];
  memcpy(table, GameGfx::bodyRemap(shirtColors[t.shirt], hairColors[t.hair][0], hairColors[t.hair][1]), 256);
  table[skinMarker] = GameGfx::pack(skinColors[t.skin][0]);
  table[skinShadeMarker] = GameGfx::pack(skinColors[t.skin][1]);
  return table;
}
const uint8_t *flashRemap() {
  static uint8_t table[256];
  static bool ready = false;
  if (!ready) { memset(table, 0xFF, sizeof(table)); ready = true; }
  return table;
}
// A joined console draws other tributes smoothed between snapshots.
bool smoothed(const Tribute &t) { return role == GUEST && !(me >= 0 && &t == &tributes[me]); }
float shownX(const Tribute &t) { return smoothed(t) ? t.showX : t.x; }
float shownY(const Tribute &t) { return smoothed(t) ? t.showY : t.y; }

void button(const TouchButton &b, const char *label, uint16_t fill, uint8_t font = 2) {
  gameFrame.fillRoundRect(b.x + 2, b.y + 3, b.w, b.h, 9, TFT_BLACK);
  gameFrame.fillRoundRect(b.x, b.y, b.w, b.h, 9, fill);
  gameFrame.drawRoundRect(b.x, b.y, b.w, b.h, 9, TFT_WHITE);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawCentreString(label, b.x + b.w / 2, b.y + b.h / 2 - (font == 2 ? 7 : 4), font);
}

// The weapon in a tribute's hand, swinging while it attacks.
void drawWeapon(const Tribute &t, int sx, int sy) {
  if (t.weapon == FISTS) return;
  const uint8_t f = facingOf(t.heading);
  const int hx = sx + (f == 0 ? 6 : f == 1 ? -6 : f == 2 ? 3 : -3), hy = sy - 9;
  float a = t.heading;
  if (t.swingFor > 0 && t.weapon != BOW) a += (t.swingFor / 0.25f - 0.5f) * 2.0f;
  const float c = cosf(a), s = sinf(a);
  if (t.weapon == SWORD) {
    gameFrame.drawLine(hx, hy, hx + (int)(c * 11), hy + (int)(s * 11), rgb(230,230,240));
    gameFrame.drawLine(hx + 1, hy, hx + 1 + (int)(c * 10), hy + (int)(s * 10), rgb(160,160,180));
    gameFrame.drawLine(hx - (int)(s * 3), hy + (int)(c * 3), hx + (int)(s * 3), hy - (int)(c * 3), rgb(182,146,36));
  } else if (t.weapon == TRIDENT) {
    const int ex = hx + (int)(c * 15), ey = hy + (int)(s * 15);
    gameFrame.drawLine(hx - (int)(c * 4), hy - (int)(s * 4), ex, ey, rgb(219,182,73));
    for (int i = -1; i <= 1; ++i) {
      const int bx = ex + (int)(-s * 3 * i), by = ey + (int)(c * 3 * i);
      gameFrame.drawLine(bx, by, bx + (int)(c * 4), by + (int)(s * 4), rgb(240,219,109));
    }
  } else {
    // A bow: an arc across the direction it points, and its string.
    int px = 0, py = 0;
    for (int i = 0; i <= 6; ++i) {
      const float u = (i - 3) / 3.0f;
      const int x = hx + (int)(c * (3 - u * u * 3) - s * u * 7), y = hy + (int)(s * (3 - u * u * 3) + c * u * 7);
      if (i) gameFrame.drawLine(px, py, x, y, rgb(146,91,36));
      px = x; py = y;
    }
    gameFrame.drawLine(hx - (int)(s * 7), hy + (int)(c * 7), hx + (int)(s * 7), hy - (int)(c * 7), rgb(219,219,219));
  }
}
// The hand without the weapon holds the torch.
void torchHand(const Tribute &t, int sx, int sy, int &hx, int &hy) {
  const uint8_t f = facingOf(t.heading);
  hx = sx + (f == 0 ? -6 : f == 1 ? 6 : f == 2 ? -2 : 2);
  hy = sy - 9;
}
void drawTorchFlame(int hx, int hy, uint32_t now) {
  const int flick = (int)((now / 70 + hx) % 3);
  gameFrame.fillTriangle(hx - 3, hy - 6, hx + 3, hy - 6, hx, hy - 13 - flick, rgb(255,109,0));
  gameFrame.fillTriangle(hx - 1, hy - 6, hx + 1, hy - 6, hx, hy - 10 - flick, rgb(255,255,109));
}

void drawTribute(const Tribute &t, int k, int sx, int sy, uint32_t now) {
  const uint8_t f = facingOf(t.heading);
  const int art = f >= 2 ? 2 : f;
  const int frame = t.moving ? 1 + ((int)(t.walkTime * 7) & 1) : 0;
  GameGfx::darkenEllipse(sx, sy, 6, 2);
  if (f == 1) drawWeapon(t, sx, sy);
  if (t.torch) {
    int hx, hy;
    torchHand(t, sx, sy, hx, hy);
    gameFrame.drawLine(hx, hy, hx, hy - 6, rgb(120,80,40));
  }
  const bool flash = t.hurtFor > 0 && (now / 60) % 2;
  GameGfx::drawImage(*tributeArt[t.girl][art][frame], sx, sy, f == 3, flash ? flashRemap() : tributeRemap(t));
  if (f != 1) drawWeapon(t, sx, sy);
  // Health above the head once hurt.
  if (t.hp < 100 && k != me) {
    gameFrame.fillRect(sx - 8, sy - 28, 16, 3, TFT_BLACK);
    const int w = constrain((int)(t.hp * 16 / 100), 1, 16);
    gameFrame.fillRect(sx - 8, sy - 28, w, 3, t.hp > 50 ? rgb(73,219,73) : t.hp > 25 ? rgb(255,182,0) : rgb(255,36,36));
  }
  if (k == me) {  // A marker over your own tribute.
    const int bob = (now / 200) % 2;
    gameFrame.fillTriangle(sx - 3, sy - 30 - bob, sx + 3, sy - 30 - bob, sx, sy - 26 - bob, COLOR_GOLD);
  } else if (human(k)) {  // Other players are labeled.
    char tag[4];
    snprintf(tag, sizeof(tag), "P%d", slotOf[k] + 1);
    gameFrame.setTextColor(TFT_BLACK);
    gameFrame.drawCentreString(tag, sx + 1, sy - 37, 1);
    gameFrame.setTextColor(TFT_WHITE);
    gameFrame.drawCentreString(tag, sx, sy - 38, 1);
  }
}
void drawMutt(const Tribute &u, int sx, int sy, uint32_t now) {
  const bool squirrel = u.kind == SQUIRREL;
  GameGfx::darkenEllipse(sx, sy, squirrel ? 5 : 9, squirrel ? 2 : 3);
  const bool flash = u.hurtFor > 0 && (now / 60) % 2;
  const bool stride = u.moving && (int)(u.walkTime * 8) % 2;
  const GameGfx::Image &img = squirrel ? (stride ? HungryArt::squirrel1 : HungryArt::squirrel0)
                                       : (stride ? HungryArt::mutt1 : HungryArt::mutt0);
  GameGfx::drawImage(img, sx, sy, cosf(u.heading) < 0, flash ? flashRemap() : nullptr);
}
void drawItem(const Item &it, int sx, int sy, uint32_t now) {
  if (it.dropFor > 0) {
    // Floating down under a parachute.
    const int lift = (int)(it.dropFor * 40);
    GameGfx::darkenEllipse(sx, sy + 2, 5, 2);
    GameGfx::drawImage(HungryArt::parachute, sx + (int)(sinf(now / 200.0f) * 3), sy - lift);
    GameGfx::drawImage(*itemArt[it.type], sx + (int)(sinf(now / 200.0f) * 3), sy - lift);
    return;
  }
  if (it.gift) GameGfx::glow(sx, sy, 12, COLOR_GOLD);
  GameGfx::drawImage(*itemArt[it.type], sx, sy);
  // A glint now and then.
  const uint32_t phase = (now / 80 + (int)it.x * 7 + (int)it.y * 3) % 30;
  if (phase < 3) {
    gameFrame.drawFastHLine(sx - 2 - phase, sy - 4, 5 + phase * 2, TFT_WHITE);
    gameFrame.drawFastVLine(sx, sy - 6 - phase, 5 + phase * 2, TFT_WHITE);
  }
}

// Gas, fire and flood: see-through fills with ragged edges. Floods and the
// scorched ground under a fire go beneath the tributes (ground); gas and the
// flames go over them.
void drawHazardFill(const Hazard &h, int cx, int cy, uint32_t now, bool ground) {
  if (!h.active || !isArea(h.type) || h.radius < 1) return;
  const float t = now / 1000.0f;
  const int r = (int)h.radius;
  const bool fill = ground ? h.type != GAS : h.type == GAS;
  if (fill) {
    const uint8_t c = GameGfx::pack(h.type == GAS ? rgb(120,219,60) : h.type == FIRE ? rgb(255,109,0) : rgb(60,140,240));
    for (int dy = -r; dy <= r; ++dy) {
      const float wob = h.type == FLOOD ? 2 * sinf(dy * 0.25f + t * 3) : 3 * sinf(dy * 0.4f + t * 5);
      const int span = (int)(sqrtf((float)(r * r - dy * dy)) + wob);
      if (span > 0) GameGfx::screenSpan(cx - span, cx + span, cy + dy, c);
    }
  }
  if (ground != (h.type == FLOOD)) return;  // Flames and gas edges on top; ripples below.
  if (h.type == FIRE) {
    // Flickering flames.
    const int count = r / 2;
    for (int i = 0; i < count; ++i) {
      const float a = i * 2.39996f, d = sqrtf((i + 0.5f) / count) * (r - 3);
      const int fx = cx + (int)(cosf(a) * d), fy = cy + (int)(sinf(a) * d * 0.9f);
      const int hgt = 5 + (int)(3 * sinf(t * 11 + i * 1.7f));
      gameFrame.fillTriangle(fx - 3, fy, fx + 3, fy, fx, fy - hgt - 3, rgb(219,36,0));
      gameFrame.fillTriangle(fx - 2, fy, fx + 2, fy, fx, fy - hgt, rgb(255,146,0));
      gameFrame.fillTriangle(fx - 1, fy, fx + 1, fy, fx, fy - hgt / 2, rgb(255,255,73));
    }
  } else if (h.type == FLOOD) {
    for (int i = 0; i < r / 6; ++i) {
      const float a = i * 2.39996f, d = sqrtf((i + 0.5f) / (r / 6)) * (r - 6);
      const int wx = cx + (int)(cosf(a) * d) + (int)(sinf(t * 2 + i) * 3), wy = cy + (int)(sinf(a) * d);
      gameFrame.drawFastHLine(wx - 3, wy, 7, rgb(182,219,255));
    }
  } else {
    gameFrame.drawCircle(cx, cy, r, rgb(73,146,36));
  }
}

void drawPuffs(int camX, int camY, uint32_t now) {
  for (const Puff &p : puffs) {
    if (!p.life) continue;
    const uint32_t age = now - p.born;
    if (age >= p.life) continue;
    const float s = age / 1000.0f;
    const int x = (int)(p.x + p.vx * s) - camX, y = (int)(p.y + p.vy * s) - camY;
    const int r = p.size + (int)(age * 3 / p.life);
    if (p.size >= 3) GameGfx::screenRect(x - r, y - r, r * 2, r * 2, p.color);
    else gameFrame.fillRect(x, y, p.size, p.size, p.color);
  }
}

// Night: everything outside the light is darkened, once near the edge of the
// light and twice beyond. You see a little way around your own tribute; torches
// and fires light up more.
void drawDarkness(int camX, int camY, uint32_t now) {
  uint8_t *px = GameGfx::pixels();
  if (!px) return;
  struct Light { int16_t x, y, r; };
  Light lights[tributeCount + maxHazards + 1];
  int n = 0;
  const int v = viewer();
  for (int k = 0; k < tributeCount; ++k) {
    const Tribute &t = tributes[k];
    if (!t.alive) continue;
    const int r = t.torch ? 78 + (int)(now / 90 % 3) : k == v ? 42 : 0;
    if (r) lights[n++] = {(int16_t)(shownX(t) - camX), (int16_t)(shownY(t) - 10 - camY), (int16_t)r};
  }
  if (!tributes[v].alive) lights[n++] = {(int16_t)(shownX(tributes[v]) - camX), (int16_t)(shownY(tributes[v]) - 10 - camY), 42};
  for (const Hazard &h : hazards)
    if (h.active && h.type == FIRE && h.radius > 4) lights[n++] = {(int16_t)(h.x - camX), (int16_t)(h.y - camY), (int16_t)(h.radius + 24)};
  static uint8_t level[GameDisplay::width];
  for (int y = 0; y < GameDisplay::height; ++y) {
    memset(level, 2, sizeof(level));
    for (int i = 0; i < n; ++i) {
      const Light &l = lights[i];
      const int dy = y - l.y, outer = l.r * 4 / 3;
      if (dy <= -outer || dy >= outer) continue;
      const int so = (int)sqrtf((float)(outer * outer - dy * dy));
      for (int x = max(0, l.x - so); x <= min(GameDisplay::width - 1, l.x + so); ++x) if (level[x] > 1) level[x] = 1;
      if (abs(dy) >= l.r) continue;
      const int si = (int)sqrtf((float)(l.r * l.r - dy * dy));
      for (int x = max(0, l.x - si); x <= min(GameDisplay::width - 1, l.x + si); ++x) level[x] = 0;
    }
    uint8_t *row = px + y * GameDisplay::width;
    for (int x = 0; x < GameDisplay::width; ++x)
      if (level[x] == 1) row[x] = GameGfx::half(row[x]);
      else if (level[x] == 2) row[x] = GameGfx::half(GameGfx::half(row[x]));
  }
}
// What still shows in the dark: torch flames and the eyes of mutts and squirrels.
void drawGlows(int camX, int camY, uint32_t now) {
  for (const Tribute &t : tributes) {
    if (!t.alive || !t.torch) continue;
    int hx, hy;
    torchHand(t, (int)shownX(t) - camX, (int)shownY(t) - camY, hx, hy);
    drawTorchFlame(hx, hy, now);
  }
  if (!night) return;
  for (const Tribute &u : mutts) {
    if (!u.alive) continue;
    const int dir = cosf(u.heading) < 0 ? -1 : 1;
    const int ex = (int)u.x - camX + dir * (u.kind == SQUIRREL ? 4 : 10), ey = (int)u.y - camY - (u.kind == SQUIRREL ? 6 : 11);
    gameFrame.fillRect(ex - 1, ey, 2, 2, rgb(255,36,36));
  }
}

// The arena at full size with (camX, camY) at the top left.
void drawWorld(int camX, int camY, uint32_t now, bool actors) {
  prepareTiles();
  const int tx0 = camX / tileSize, ty0 = camY / tileSize;
  for (int ty = ty0; ty <= ty0 + 15 && ty < mapH; ++ty)
    for (int tx = tx0; tx <= tx0 + 20 && tx < mapW; ++tx)
      GameGfx::drawImage(baseArt(tileArt[ty][tx]), tx * tileSize - camX, ty * tileSize - camY);
  if (actors) {
    for (const Hazard &h : hazards) drawHazardFill(h, (int)h.x - camX, (int)h.y - camY, now, true);
    for (const Tribute &t : tributes) GameGfx::drawImage(HungryArt::platform, (int)t.homeX - camX, (int)t.homeY - camY);
    for (const Item &it : items) if (it.active && it.dropFor <= 0) drawItem(it, (int)it.x - camX, (int)it.y - camY, now);
  }
  // Everything standing up, drawn from the back to the front.
  struct Sprite { int16_t y; uint8_t kind, index; };
  enum { S_TREE, S_ROCK, S_BUSH, S_CORN, S_TRIBUTE, S_MUTT };
  static Sprite list[300];
  int n = 0;
  // Scenery keeps its column in index; its row comes back from y.
  for (int ty = max(0, ty0 - 1); ty <= min(mapH - 1, ty0 + 17); ++ty)
    for (int tx = max(0, tx0 - 1); tx <= min(mapW - 1, tx0 + 21); ++tx) {
      const uint8_t t = HungryMap::tiles[ty][tx];
      if (t == TREE && n < 280) list[n++] = {(int16_t)(ty * tileSize + 14), S_TREE, (uint8_t)tx};
      else if (t == ROCK && n < 280) list[n++] = {(int16_t)(ty * tileSize + 14), S_ROCK, (uint8_t)tx};
      else if (t == BUSH && n < 280) list[n++] = {(int16_t)(ty * tileSize + 13), S_BUSH, (uint8_t)tx};
    }
  list[n++] = {(int16_t)(centreY + 6), S_CORN, 0};
  if (actors) {
    for (int k = 0; k < tributeCount; ++k)
      if (tributes[k].alive) list[n++] = {(int16_t)shownY(tributes[k]), S_TRIBUTE, (uint8_t)k};
    for (int m = 0; m < maxCritters; ++m)
      if (mutts[m].alive) list[n++] = {(int16_t)mutts[m].y, S_MUTT, (uint8_t)m};
  }
  for (int i = 1; i < n; ++i) {
    const Sprite s = list[i];
    int j = i - 1;
    while (j >= 0 && list[j].y > s.y) { list[j + 1] = list[j]; --j; }
    list[j + 1] = s;
  }
  for (int i = 0; i < n; ++i) {
    const Sprite &s = list[i];
    switch (s.kind) {
      case S_TREE: {
        const int ty = (s.y - 14) / tileSize, tx = s.index;
        GameGfx::drawImage(*treeArt[(tx * 7 + ty * 3) % 3], tx * tileSize + 8 - camX, s.y - camY);
        break;
      }
      case S_ROCK: GameGfx::drawImage(HungryArt::rock, s.index * tileSize + 8 - camX, s.y - camY); break;
      case S_BUSH: GameGfx::drawImage(HungryArt::bush, s.index * tileSize + 8 - camX, s.y - camY); break;
      case S_CORN: GameGfx::drawImage(HungryArt::cornucopia, (int)centreX + 10 - camX, s.y - camY); break;
      case S_TRIBUTE: {
        const Tribute &t = tributes[s.index];
        drawTribute(t, s.index, (int)shownX(t) - camX, (int)shownY(t) - camY, now);
        break;
      }
      case S_MUTT: drawMutt(mutts[s.index], (int)mutts[s.index].x - camX, (int)mutts[s.index].y - camY, now); break;
    }
  }
  if (!actors) return;
  for (const Arrow &a : arrows) {
    if (!a.active) continue;
    const float sp = hypotf(a.vx, a.vy);
    const float ux = a.vx / sp, uy = a.vy / sp;
    const int x = (int)a.x - camX, y = (int)a.y - camY;
    gameFrame.drawLine(x, y, x - (int)(ux * 8), y - (int)(uy * 8), rgb(146,109,73));
    gameFrame.drawPixel(x, y, TFT_WHITE);
  }
  for (const Hazard &h : hazards) drawHazardFill(h, (int)h.x - camX, (int)h.y - camY, now, false);
  drawPuffs(camX, camY, now);
  for (const Item &it : items) if (it.active && it.dropFor > 0) drawItem(it, (int)it.x - camX, (int)it.y - camY, now);
  if (night) drawDarkness(camX, camY, now);
  drawGlows(camX, camY, now);
}

void drawBanner(uint32_t now, int y) {
  if (!bannerAt || now - bannerAt > 2600) return;
  gameFrame.setTextColor(TFT_BLACK);
  gameFrame.drawCentreString(bannerText, 161, y + 1, 2);
  gameFrame.setTextColor(bannerColor);
  gameFrame.drawCentreString(bannerText, 160, y, 2);
}

void bar(int x, int y, int w, float value, uint16_t color, bool warn, uint32_t now) {
  gameFrame.fillRect(x, y, w, 6, rgb(36,36,36));
  const int fill = constrain((int)(value * w / 100), 0, w);
  gameFrame.fillRect(x, y, fill, 6, warn && (now / 250) % 2 ? rgb(255,36,36) : color);
  gameFrame.drawRect(x - 1, y - 1, w + 2, 8, rgb(146,146,146));
}
void drawStats(int x, int y, const Tribute &p, uint32_t now) {
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawString("HP", x, y, 1);
  bar(x + 14, y, 36, p.hp, rgb(219,36,36), p.hp < 25, now);
  gameFrame.drawString("FOOD", x + 56, y, 1);
  bar(x + 82, y, 30, p.food, rgb(255,146,0), p.food < 20, now);
  gameFrame.drawString("WATER", x + 118, y, 1);
  bar(x + 150, y, 30, p.water, rgb(36,146,255), p.water < 20, now);
}

void camera(const Tribute &t, int &camX, int &camY) {
  camX = constrain((int)shownX(t) - 160, 0, worldW - 320);
  camY = constrain((int)shownY(t) - 128, 0, worldH - 240);
}

// A small map in the corner: supplies, hazards and where you are.
void drawMiniMap(int x, int y, int camX, int camY, uint32_t now) {
  GameGfx::darkenRect(x, y, 64, 48);
  GameGfx::darkenRect(x, y, 64, 48);
  gameFrame.drawRect(x - 1, y - 1, 66, 50, rgb(146,146,146));
  for (const Hazard &h : hazards)
    if (h.active && h.radius > 2)
      gameFrame.fillCircle(x + (int)h.x / 8, y + (int)h.y / 8, max(1, (int)h.radius / 8),
                           h.type == GAS ? rgb(73,182,36) : h.type == FIRE ? rgb(255,109,0) : rgb(36,109,219));
  for (const Item &it : items) {
    if (!it.active) continue;
    const uint16_t c = it.type == I_WATER ? rgb(73,182,255) : it.type <= I_BOW ? rgb(200,200,200) : rgb(255,182,36);
    gameFrame.fillRect(x + (int)it.x / 8, y + (int)it.y / 8, 2, 2, it.gift ? COLOR_GOLD : c);
  }
  gameFrame.drawRect(x + camX / 8, y + camY / 8, 40, 30, rgb(109,109,109));
  const Tribute &v = tributes[viewer()];
  if (v.alive && (now / 300) % 2) gameFrame.fillRect(x + (int)shownX(v) / 8 - 1, y + (int)shownY(v) / 8 - 1, 3, 3, COLOR_GOLD);
}

void drawEatRing(int sx, int sy, float progress) {
  const int dots = (int)(progress * 16);
  for (int i = 0; i < 16; ++i) {
    const float a = -PI / 2 + i * PI / 8;
    gameFrame.fillRect(sx + (int)(cosf(a) * 13) - 1, sy - 10 + (int)(sinf(a) * 13) - 1, 3, 3, i < dots ? rgb(146,255,73) : rgb(36,36,36));
  }
}

void drawCountdown(int left, bool tribute) {
  if (left <= 0) return;
  char text[8];
  snprintf(text, sizeof(text), "%d", left);
  gameFrame.setFreeFont(FSSB24);
  drawTitle(text, 60, left <= 3 ? rgb(255,73,73) : TFT_WHITE, TFT_BLACK);
  gameFrame.setFreeFont(NULL);
  gameFrame.setTextColor(TFT_BLACK);
  const char *line = tribute ? "STAY ON YOUR PLATFORM!" : "THE TRIBUTES WAIT ON THEIR PLATFORMS";
  gameFrame.drawCentreString(line, 161, 113, 2);
  gameFrame.setTextColor(COLOR_GOLD);
  gameFrame.drawCentreString(line, 160, 112, 2);
}

void drawTributeView(uint32_t now) {
  const int v = viewer();
  const Tribute &p = tributes[v];
  const bool mine = v == me;
  int camX, camY;
  camera(p, camX, camY);
  drawWorld(camX, camY, now, true);
  if (p.alive && p.eatItem >= 0) drawEatRing((int)shownX(p) - camX, (int)shownY(p) - camY, p.eatTime / 3);
  // The top bar.
  GameGfx::darkenRect(0, 0, 320, 18);
  drawStats(4, 6, p, now);
  if (p.weapon != FISTS) GameGfx::drawImage(*itemArt[p.weapon - 1], 204, 9);
  gameFrame.setTextColor(TFT_WHITE);
  char text[40];
  if (p.weapon == BOW) { snprintf(text, sizeof(text), "%d", p.arrows); gameFrame.drawString(text, 214, 6, 1); }
  else if (p.weapon == FISTS) gameFrame.drawString("FISTS", 190, 6, 1);
  snprintf(text, sizeof(text), "ALIVE %d", aliveCount);
  gameFrame.drawString(text, 232, 6, 1);
  gameFrame.fillRect(300, 4, 3, 10, TFT_WHITE);
  gameFrame.fillRect(306, 4, 3, 10, TFT_WHITE);
  drawMiniMap(4, 188, camX, camY, now);
  if (night) {
    // A moon, and how long the night has left.
    gameFrame.fillCircle(84, 228, 6, rgb(219,219,182));
    gameFrame.fillCircle(87, 226, 5, rgb(18,18,54));
    snprintf(text, sizeof(text), "%ds", nightLeft());
    gameFrame.setTextColor(rgb(182,182,255));
    gameFrame.drawString(text, 94, 224, 1);
  }
  // The attack button.
  if (mine && p.alive && stage == PLAY) {
    const bool ready = p.attackIn <= 0;
    GameGfx::darkenEllipse(293, 214, 21, 21);
    gameFrame.drawCircle(293, 214, 21, ready ? rgb(255,182,73) : rgb(109,109,109));
    gameFrame.drawCircle(293, 214, 20, ready ? rgb(255,182,73) : rgb(109,109,109));
    gameFrame.setTextColor(ready ? TFT_WHITE : rgb(146,146,146));
    gameFrame.drawCentreString("ATK", 293, 207, 2);
  }
  if (stage == COUNTDOWN) drawCountdown((int)ceilf(countdownLeft), me >= 0);
  drawBanner(now, 30);
  if (me >= 0 && !tributes[me].alive && stage != COUNTDOWN) {
    gameFrame.setTextColor(TFT_BLACK);
    gameFrame.drawCentreString("YOU HAVE FALLEN", 161, 101, 4);
    gameFrame.setTextColor(rgb(255,73,73));
    gameFrame.drawCentreString("YOU HAVE FALLEN", 160, 100, 4);
  }
  if (!mine && p.alive) {
    snprintf(text, sizeof(text), "WATCHING %s - TAP TO SWITCH", nameOf(v));
    gameFrame.setTextColor(TFT_BLACK);
    gameFrame.drawCentreString(text, 161, 129, 1);
    gameFrame.setTextColor(TFT_WHITE);
    gameFrame.drawCentreString(text, 160, 128, 1);
  }
  if (mine && p.alive && (p.food < 15 || p.water < 15) && (now / 500) % 2 && stage == PLAY) {
    gameFrame.setTextColor(rgb(255,109,109));
    gameFrame.drawCentreString(p.food < p.water ? "FIND FOOD!" : "FIND WATER!", 160, 22, 2);
  }
}

// ---- The Game Maker's control room ------------------------------------------------------
// The tools on show (day or night); toolButtons[i] is tools[i], and button 6 is ZOOM.
int currentTools(const uint8_t *&tools) {
  tools = night ? nightTools : dayTools;
  return night ? 3 : 6;
}
void layoutTools() {
  if (night) for (int i = 0; i < 3; ++i) toolButtons[i] = {258, (int16_t)(26 + i * 54), 60, 50};
  else for (int i = 0; i < 6; ++i) toolButtons[i] = {258, (int16_t)(26 + i * 27), 60, 25};
  toolButtons[6] = {258, 188, 60, 25};
}
uint16_t toolColor(int tool) {
  static const uint16_t colors[toolKinds] = {rgb(36,128,36), rgb(109,54,36), rgb(200,73,0), rgb(36,91,182), rgb(109,109,128),
                                             rgb(182,36,54), rgb(146,73,18), rgb(182,109,0), rgb(146,146,164)};
  return colors[tool];
}
void drawToolIcon(int tool, int x, int y, uint32_t now) {
  switch (tool) {
    case T_GAS:
      gameFrame.fillCircle(x - 3, y + 1, 4, rgb(146,219,73));
      gameFrame.fillCircle(x + 3, y, 5, rgb(120,200,60));
      gameFrame.fillCircle(x, y - 3, 4, rgb(182,255,109));
      break;
    case T_MUTTS: GameGfx::drawImageScaled(HungryArt::mutt0, x, y + 6, 0.6f); break;
    case T_FIRE:
      gameFrame.fillTriangle(x - 5, y + 6, x + 5, y + 6, x, y - 7 + (int)(now / 120 % 2), rgb(255,73,0));
      gameFrame.fillTriangle(x - 3, y + 6, x + 3, y + 6, x, y - 2, rgb(255,219,0));
      break;
    case T_FLOOD:
      for (int r = 0; r < 3; ++r)
        for (int dx = -6; dx < 6; ++dx)
          gameFrame.drawPixel(x + dx, y - 4 + r * 4 + (int)(1.5f * sinf((dx + now / 100.0f) * 0.9f)), rgb(146,200,255));
      break;
    case T_SWORD: GameGfx::drawImage(HungryArt::itemSword, x, y); break;
    case T_APPLE: GameGfx::drawImage(HungryArt::itemApple, x, y); break;
    case T_SQUIRRELS: GameGfx::drawImage(HungryArt::squirrel0, x, y + 6); break;
    case T_TORCH: GameGfx::drawImage(HungryArt::itemTorch, x, y); break;
    case T_BANDAGE: GameGfx::drawImage(HungryArt::itemBandage, x, y); break;
    default:  // A magnifying glass.
      gameFrame.drawCircle(x - 1, y - 1, 5, TFT_WHITE);
      gameFrame.drawLine(x + 3, y + 3, x + 6, y + 6, TFT_WHITE);
      break;
  }
}
void drawTools(uint32_t now) {
  layoutTools();
  const uint8_t *tools;
  const int count = currentTools(tools);
  for (int i = 0; i < count; ++i) {
    const TouchButton &b = toolButtons[i];
    const int tool = tools[i];
    gameFrame.fillRoundRect(b.x, b.y, b.w, b.h, 6, toolColor(tool));
    // Cooling down: the button fills back up.
    const uint32_t ready = toolReady[tool];
    if (now < ready || stage != PLAY) {
      const int h = stage != PLAY ? b.h : (int)((ready - now) * b.h / toolCooldown[tool]);
      GameGfx::darkenRect(b.x, b.y, b.w, constrain(h, 0, (int)b.h));
    }
    const bool on = tool == armedTool && (now / 200) % 2;
    gameFrame.drawRoundRect(b.x, b.y, b.w, b.h, 6, on ? COLOR_GOLD : tool == armedTool ? TFT_WHITE : rgb(182,182,182));
    gameFrame.setTextColor(TFT_WHITE);
    if (night) {  // Tall buttons: the picture above the name.
      drawToolIcon(tool, b.x + b.w / 2, b.y + 18, now);
      gameFrame.drawCentreString(toolNames[tool], b.x + b.w / 2, b.y + 37, 1);
    } else {
      drawToolIcon(tool, b.x + 12, b.y + 12, now);
      gameFrame.drawString(toolNames[tool], b.x + 24, b.y + 9, 1);
    }
  }
  const TouchButton &z = toolButtons[6];
  gameFrame.fillRoundRect(z.x, z.y, z.w, z.h, 6, rgb(73,54,128));
  gameFrame.drawRoundRect(z.x, z.y, z.w, z.h, 6, rgb(182,182,182));
  drawToolIcon(toolKinds, z.x + 12, z.y + 12, now);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawString(zoom ? "MAP" : "ZOOM", z.x + 24, z.y + 9, 1);
}

// The whole arena at half size, drawn as a map.
void drawMap(int ox, int oy, uint32_t now) {
  for (int ty = 0; ty < mapH; ++ty)
    for (int tx = 0; tx < mapW; ++tx) {
      const uint8_t t = HungryMap::tiles[ty][tx];
      const int x = ox + tx * 8, y = oy + ty * 8;
      const uint16_t ground = t == SAND ? rgb(230,200,120) : t == WATER ? rgb(40,110,200) : rgb(54,146,54);
      gameFrame.fillRect(x, y, 8, 8, ground);
      if (t == FLOWERS) gameFrame.drawPixel(x + 3, y + 4, rgb(255,182,219));
      else if (t == TREE) { gameFrame.fillCircle(x + 4, y + 4, 4, rgb(20,90,30)); gameFrame.drawPixel(x + 3, y + 2, rgb(60,140,60)); }
      else if (t == ROCK) gameFrame.fillCircle(x + 4, y + 4, 3, rgb(128,128,128));
      else if (t == BUSH) gameFrame.fillCircle(x + 4, y + 4, 3, rgb(40,120,40));
      else if (t == WATER && ((tx * 5 + ty * 3 + now / 400) % 9) == 0) gameFrame.drawFastHLine(x + 2, y + 4, 3, rgb(146,200,255));
    }
  // The cornucopia and the platforms.
  gameFrame.fillEllipse(ox + (int)centreX / 2 + 5, oy + (int)centreY / 2 + 1, 12, 5, rgb(200,160,40));
  gameFrame.fillCircle(ox + (int)centreX / 2 - 6, oy + (int)centreY / 2 + 3, 4, rgb(120,90,20));
  if (night) GameGfx::darkenRect(ox, oy, mapW * 8, mapH * 8);
  if (stage == COUNTDOWN)
    for (const Tribute &t : tributes) gameFrame.fillCircle(ox + (int)t.homeX / 2, oy + (int)t.homeY / 2, 4, rgb(182,182,182));
  for (const Hazard &h : hazards) {
    if (!h.active || h.radius < 1) continue;
    const int cx = ox + (int)h.x / 2, cy = oy + (int)h.y / 2, r = (int)h.radius / 2;
    const uint16_t c = h.type == GAS ? rgb(120,219,60) : h.type == FIRE ? rgb(255,109,0) : rgb(60,140,240);
    for (int dy = -r; dy <= r; ++dy) {
      const int span = (int)sqrtf((float)(r * r - dy * dy));
      GameGfx::screenSpan(cx - span, cx + span, cy + dy, GameGfx::pack(c));
    }
    gameFrame.drawCircle(cx, cy, r, c);
  }
  for (const Item &it : items) {
    if (!it.active) continue;
    const int x = ox + (int)it.x / 2, y = oy + (int)it.y / 2;
    const uint16_t c = it.type == I_WATER ? rgb(146,219,255) : it.type == I_FOOD ? rgb(255,182,36) : it.type == I_APPLE ? rgb(255,36,36) : rgb(219,219,219);
    gameFrame.fillRect(x - 1, y - 1, 3, 3, c);
    if (it.gift) gameFrame.drawCircle(x, y, 4, COLOR_GOLD);
  }
  for (const Tribute &u : mutts)
    if (u.alive) {
      const int x = ox + (int)u.x / 2, y = oy + (int)u.y / 2;
      gameFrame.fillCircle(x, y, u.kind == SQUIRREL ? 1 : 2, u.kind == SQUIRREL ? rgb(182,91,36) : rgb(73,0,0));
      gameFrame.drawPixel(x + 1, y - 1, TFT_RED);
    }
  for (const Arrow &a : arrows) if (a.active) gameFrame.drawPixel(ox + (int)a.x / 2, oy + (int)a.y / 2, TFT_WHITE);
  for (int k = tributeCount - 1; k >= 0; --k) {
    const Tribute &t = tributes[k];
    if (!t.alive) continue;
    const int x = ox + (int)shownX(t) / 2, y = oy + (int)shownY(t) / 2 - 2;
    if (t.torch && night) GameGfx::glow(x, y, 12, rgb(255,182,73));
    if (k == focus) {
      gameFrame.drawCircle(x, y, 6 + (now / 150) % 3, COLOR_GOLD);
      int camX, camY;
      camera(t, camX, camY);
      gameFrame.drawRect(ox + camX / 2, oy + camY / 2, 160, 120, rgb(255,255,182));
    }
    gameFrame.fillCircle(x, y, human(k) ? 4 : 3, human(k) ? TFT_WHITE : TFT_BLACK);
    gameFrame.fillCircle(x, y, human(k) ? 3 : 2, t.hurtFor > 0 ? TFT_WHITE : shirtColors[t.shirt]);
    if (human(k)) {
      char tag[4];
      snprintf(tag, sizeof(tag), "P%d", slotOf[k] + 1);
      gameFrame.setTextColor(TFT_WHITE);
      gameFrame.drawString(tag, x + 5, y - 9, 1);
    }
  }
}

void drawMakerView(uint32_t now) {
  fixFocus();
  const Tribute &p = tributes[focus];
  if (zoom) {
    int camX, camY;
    camera(p, camX, camY);
    drawWorld(camX, camY, now, true);
    GameGfx::darkenRect(254, 24, 66, 192);
  } else {
    gameFrame.fillRect(0, 0, 320, 240, rgb(18,18,36));
    drawMap(0, 24, now);
  }
  // Top bar.
  GameGfx::darkenRect(0, 0, 320, 24);
  if (!zoom) gameFrame.fillRect(0, 0, 320, 24, rgb(18,18,36));
  drawBackButton(makerBack, 1);
  gameFrame.setTextColor(COLOR_GOLD);
  gameFrame.drawString("GAME MAKER", 54, 4, 2);
  char text[40];
  gameFrame.setTextColor(TFT_WHITE);
  snprintf(text, sizeof(text), "ALIVE %d", aliveCount);
  gameFrame.drawString(text, 150, 8, 1);
  snprintf(text, sizeof(text), "%d:%02d", (int)elapsed / 60, (int)elapsed % 60);
  gameFrame.drawRightString(text, 316, 8, 1);
  if (night) {
    snprintf(text, sizeof(text), "NIGHT %ds", nightLeft());
    gameFrame.setTextColor(rgb(182,182,255));
    gameFrame.drawString(text, 204, 8, 1);
  } else if (finale) { gameFrame.setTextColor(rgb(255,73,73)); gameFrame.drawString("FINALE", 210, 8, 1); }
  drawTools(now);
  // Bottom bar: what to do, and how the watched tribute is doing.
  GameGfx::darkenRect(0, 216, 320, 24);
  if (!zoom) gameFrame.fillRect(0, 216, 320, 24, rgb(18,18,36));
  gameFrame.setTextColor(rgb(182,182,219));
  if (armedTool >= 0) {
    gameFrame.setTextColor((now / 300) % 2 ? COLOR_GOLD : TFT_WHITE);
    snprintf(text, sizeof(text), "TAP WHERE TO SEND %s", toolNames[armedTool]);
    gameFrame.drawString(text, 4, 220, 1);
    gameFrame.setTextColor(rgb(182,182,219));
    gameFrame.drawString("OR PRESS IT AGAIN: NEAR THEM", 4, 230, 1);
  } else if (makerNoteAt && now - makerNoteAt < 3000) gameFrame.drawString(makerNote, 4, 225, 1);
  else {
    snprintf(text, sizeof(text), "WATCHING %s", nameOf(focus));
    gameFrame.drawString(text, 4, 220, 1);
    gameFrame.drawString("TAP A TRIBUTE TO WATCH IT", 4, 230, 1);
  }
  drawStats(134, 226, p, now);
  if (stage == COUNTDOWN) drawCountdown((int)ceilf(countdownLeft), false);
  drawBanner(now, 30);
}

// ---- Screens ----------------------------------------------------------------------------
void drawMenu(uint32_t now) {
  // The arena drifting by behind the title.
  const float t = now / 9000.0f;
  drawWorld((int)(96 + 90 * sinf(t)), (int)(72 + 60 * sinf(t * 0.7f)), now, false);
  GameGfx::darkenRect(0, 0, 320, 240);
  drawBackButton(backButton);
  gameFrame.setFreeFont(FSSBO18);
  drawTitle("HUNGRY", 22, COLOR_GOLD, rgb(109,36,0));
  drawTitle("GAMES", 52, rgb(255,109,36), rgb(73,18,0));
  gameFrame.setFreeFont(NULL);
  button(soloButton, "PLAY SOLO", rgb(0,128,73));
  button(nearbyButton, "PLAY NEARBY", rgb(36,73,182));
  button(hostRoleButton, hostMaker ? "HOST IS THE GAME MAKER" : "HOST IS A TRIBUTE TOO", rgb(73,54,128));
  gameFrame.setTextColor(rgb(182,219,255));
  gameFrame.drawCentreString("UP TO 4 CONSOLES: THE OTHERS JOIN AS TRIBUTES", 160, 184, 1);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawCentreString("BE THE LAST ONE STANDING OF 10 DISTRICTS", 160, 196, 1);
  char text[40];
  if (games) {
    snprintf(text, sizeof(text), "WINS %u   GAMES %u   BEST #%u", wins, games, bestPlace);
    gameFrame.setTextColor(COLOR_GOLD);
    gameFrame.drawCentreString(text, 160, 214, 2);
  }
  // A tribute walking along under the title.
  Tribute show = {};
  show.girl = (now / 6000) % 2; show.shirt = (now / 6000) % shirtCount; show.skin = (now / 6000) % skinCount;
  show.hair = (now / 3000) % hairCount;
  const int x = (int)((now / 25) % 380) - 30;
  GameGfx::drawImage(*tributeArt[show.girl][2][1 + (now / 140) % 2], x, 94, false, tributeRemap(show));
  drawBanner(now, 140);
}

void layoutAvatar() {
  for (int i = 0; i < shirtCount; ++i) shirtButtons[i] = {(int16_t)(176 + (i % 6) * 23), (int16_t)(78 + (i / 6) * 23), 20, 20};
  for (int i = 0; i < skinCount; ++i) skinButtons[i] = {(int16_t)(176 + i * 34), 140, 30, 20};
  for (int i = 0; i < hairCount; ++i) hairButtons[i] = {(int16_t)(176 + i * 34), 176, 30, 18};
}
void drawAvatar(uint32_t now) {
  layoutAvatar();
  GameGfx::gradient(0, 0, 320, 240, rgb(18,54,36), rgb(0,18,18));
  drawBackButton(backButton);
  gameFrame.setTextColor(COLOR_GOLD);
  gameFrame.drawCentreString("CHOOSE YOUR TRIBUTE", 112, 12, 2);
  // The tribute, turning and walking on its platform.
  Tribute show = {};
  show.girl = avatarGirl; show.shirt = avatarShirt; show.skin = avatarSkin; show.hair = avatarHair;
  const int turn = (now / 1500) % 4;
  const int art = turn == 0 ? 0 : turn == 2 ? 1 : 2;
  const int frame = 1 + (now / 180) % 2;
  GameGfx::glow(84, 190, 60, rgb(36,109,73));
  GameGfx::drawImageScaled(HungryArt::platform, 84, 196, 4);
  GameGfx::drawImageScaled(*tributeArt[show.girl][art][frame], 84, 196, 4, turn == 3, tributeRemap(show));
  char text[16];
  snprintf(text, sizeof(text), "DISTRICT %d", max(0, (int)me) + 1);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawCentreString(text, 84, 222, 2);
  button(boyButton, "BOY", !avatarGirl ? rgb(36,109,219) : rgb(36,54,73));
  button(girlButton, "GIRL", avatarGirl ? rgb(219,54,146) : rgb(73,36,54));
  gameFrame.setTextColor(rgb(182,219,182));
  gameFrame.drawString("SHIRT", 176, 66, 1);
  for (int i = 0; i < shirtCount; ++i) {
    const TouchButton &b = shirtButtons[i];
    gameFrame.fillRoundRect(b.x, b.y, b.w, b.h, 4, shirtColors[i]);
    gameFrame.drawRoundRect(b.x, b.y, b.w, b.h, 4, i == avatarShirt ? COLOR_GOLD : rgb(36,36,36));
    if (i == avatarShirt) gameFrame.drawRoundRect(b.x - 1, b.y - 1, b.w + 2, b.h + 2, 5, COLOR_GOLD);
  }
  gameFrame.drawString("SKIN", 176, 128, 1);
  for (int i = 0; i < skinCount; ++i) {
    const TouchButton &b = skinButtons[i];
    gameFrame.fillRoundRect(b.x, b.y, b.w, b.h, 4, skinColors[i][0]);
    gameFrame.fillRect(b.x + 4, b.y + b.h - 5, b.w - 8, 2, skinColors[i][1]);
    gameFrame.drawRoundRect(b.x, b.y, b.w, b.h, 4, i == avatarSkin ? COLOR_GOLD : rgb(36,36,36));
    if (i == avatarSkin) gameFrame.drawRoundRect(b.x - 1, b.y - 1, b.w + 2, b.h + 2, 5, COLOR_GOLD);
  }
  gameFrame.drawString("HAIR", 176, 164, 1);
  for (int i = 0; i < hairCount; ++i) {
    const TouchButton &b = hairButtons[i];
    gameFrame.fillRoundRect(b.x, b.y, b.w, b.h, 4, hairColors[i][0]);
    gameFrame.fillRect(b.x + 4, b.y + 3, b.w - 8, 3, hairColors[i][1]);
    gameFrame.drawRoundRect(b.x, b.y, b.w, b.h, 4, i == avatarHair ? COLOR_GOLD : rgb(109,109,109));
    if (i == avatarHair) gameFrame.drawRoundRect(b.x - 1, b.y - 1, b.w + 2, b.h + 2, 5, COLOR_GOLD);
  }
  button(readyButton, "READY!", rgb(0,146,73));
}

// Before a linked game: who's in and who has picked a look.
void drawWaiting(uint32_t now) {
  gameFrame.fillRect(0, 0, 320, 240, rgb(18,18,36));
  drawMap(32, 24, now);
  GameGfx::darkenRect(0, 0, 320, 240);
  gameFrame.setTextColor(COLOR_GOLD);
  gameFrame.drawCentreString(maker ? "YOU ARE THE GAME MAKER" : "WAITING FOR THE OTHERS", 160, 30, 4);
  static const char *const dots[4] = {"", ".", "..", "..."};
  char text[40];
  int row = 0;
  for (int s = 0; s < maxHumans; ++s) {
    if (!(presentMask & 1 << s)) continue;
    const int y = 74 + row++ * 20;
    const bool isMaker = tributeOf(s) < 0;
    snprintf(text, sizeof(text), "PLAYER %d%s", s + 1, s == mySlot() ? " (YOU)" : "");
    gameFrame.setTextColor(TFT_WHITE);
    gameFrame.drawString(text, 60, y, 2);
    if (isMaker) { gameFrame.setTextColor(COLOR_GOLD); snprintf(text, sizeof(text), "GAME MAKER"); }
    else if (readyMask & 1 << s) { gameFrame.setTextColor(rgb(73,255,109)); snprintf(text, sizeof(text), "READY"); }
    else { gameFrame.setTextColor(rgb(182,182,182)); snprintf(text, sizeof(text), "CHOOSING%s", dots[(now / 400) % 4]); }
    gameFrame.drawRightString(text, 262, y, 2);
  }
  gameFrame.setTextColor(rgb(182,182,219));
  if (maker) {
    gameFrame.drawCentreString("BY DAY: GAS, MUTTS, FIRE, FLOODS, SWORDS, APPLES", 160, 164, 1);
    gameFrame.drawCentreString("BY NIGHT: KILLER SQUIRRELS, TORCHES, BANDAGES", 160, 176, 1);
  } else gameFrame.drawCentreString("THE GAMES BEGIN WHEN EVERYONE IS READY", 160, 170, 1);
  button(leaveButton, "LEAVE", rgb(146,0,85));
}

const char *causeText(uint8_t cause) {
  static char text[32];
  switch (cause) {
    case BY_MINE: return "STEPPED OFF TOO SOON";
    case BY_GAS: return "LOST IN THE POISON GAS";
    case BY_MUTTS: return "CAUGHT BY THE MUTTS";
    case BY_FIRE: return "CAUGHT IN THE WILDFIRE";
    case BY_FLOOD: return "SWEPT AWAY BY THE FLOOD";
    case BY_HUNGER: return "RAN OUT OF FOOD AND WATER";
    case BY_SQUIRRELS: return "OVERRUN BY KILLER SQUIRRELS";
    default:
      snprintf(text, sizeof(text), "FELL TO %s", nameOf(cause));
      return text;
  }
}
const char *ordinal(int n) {
  static char text[8];
  snprintf(text, sizeof(text), "%d%s", n, n == 1 ? "ST" : n == 2 ? "ND" : n == 3 ? "RD" : "TH");
  return text;
}
void drawOver(uint32_t now) {
  if (maker) { gameFrame.fillRect(0, 0, 320, 240, rgb(18,18,36)); drawMap(32, 24, now); }
  else {
    int camX, camY;
    camera(tributes[viewer()], camX, camY);
    drawWorld(camX, camY, now, true);
  }
  GameGfx::darkenRect(0, 0, 320, 240);
  GameGfx::darkenRect(20, 10, 280, 220);
  const bool won = me >= 0 && winner == me;
  const bool humanWon = winner >= 0 && human(winner);
  gameFrame.drawRoundRect(20, 10, 280, 220, 10, won || humanWon ? COLOR_GOLD : rgb(182,73,73));
  char text[48];
  gameFrame.setFreeFont(FSSB18);
  if (me >= 0) {
    if (won) snprintf(text, sizeof(text), "VICTOR!");
    else snprintf(text, sizeof(text), "%s PLACE", ordinal(resultPlace));
  } else if (winner >= 0) snprintf(text, sizeof(text), "%s WINS!", nameOf(winner));
  else snprintf(text, sizeof(text), "GAMES OVER");
  drawTitle(text, 22, won || humanWon ? COLOR_GOLD : rgb(255,146,109), TFT_BLACK);
  gameFrame.setFreeFont(NULL);
  if (won || (me < 0 && humanWon)) {
    // Confetti.
    for (int i = 0; i < 40; ++i) {
      const int x = 24 + (i * 53 + (int)(now / 20) * (i % 3 + 1)) % 272, y = 14 + (i * 37 + (int)(now / 15)) % 210;
      gameFrame.fillRect(x, y, 2, 3, shirtColors[i % shirtCount]);
    }
  }
  if (me >= 0 && humanCount() <= 1) {
    // Playing alone: your tribute, how it ended and your record.
    if (won)
      for (int i = 0; i < 7; ++i) {
        const float a = PI + 0.2f + i * (PI - 0.4f) / 6;
        gameFrame.fillEllipse(160 + (int)(cosf(a) * 26), 96 + (int)(sinf(a) * 18), 5, 3, rgb(219,182,36));
      }
    const Tribute &p = tributes[me];
    GameGfx::drawImageScaled(*tributeArt[p.girl][0][0], 160, 118, 2, false, tributeRemap(p));
    gameFrame.setTextColor(TFT_WHITE);
    if (won) snprintf(text, sizeof(text), "YOU OUTLASTED ALL 9 DISTRICTS");
    else snprintf(text, sizeof(text), "%s", causeText(resultCause));
    gameFrame.drawCentreString(text, 160, 126, 2);
    gameFrame.setTextColor(rgb(182,182,219));
    snprintf(text, sizeof(text), "TIME %d:%02d    TAKEDOWNS %d", resultSeconds / 60, resultSeconds % 60, resultKills);
    gameFrame.drawCentreString(text, 160, 148, 2);
    if (newBest && !won) {
      gameFrame.setTextColor((now / 250) % 2 ? rgb(0,255,146) : TFT_WHITE);
      gameFrame.drawCentreString("YOUR BEST FINISH YET!", 160, 170, 2);
    } else {
      snprintf(text, sizeof(text), "WINS %u OF %u GAMES", wins, games);
      gameFrame.setTextColor(COLOR_GOLD);
      gameFrame.drawCentreString(text, 160, 170, 2);
    }
  } else {
    // Everyone who played, best first.
    int order[tributeCount], n = 0;
    for (int k = 0; k < tributeCount; ++k) if (human(k)) order[n++] = k;
    auto rankOf = [](int k) { return k == winner ? 0 : tributes[k].place ? tributes[k].place : 1; };
    for (int i = 1; i < n; ++i)
      for (int j = i; j > 0 && rankOf(order[j]) < rankOf(order[j - 1]); --j) { const int s = order[j]; order[j] = order[j - 1]; order[j - 1] = s; }
    for (int i = 0; i < n && i < maxHumans; ++i) {
      const int k = order[i], y = 58 + i * 26;
      const Tribute &t = tributes[k];
      GameGfx::drawImage(*tributeArt[t.girl][0][0], 44, y + 22, false, tributeRemap(t));
      const int place = k == winner ? 1 : t.place;
      gameFrame.setTextColor(place == 1 ? COLOR_GOLD : TFT_WHITE);
      gameFrame.drawString(place ? ordinal(place) : "-", 58, y + 4, 2);
      snprintf(text, sizeof(text), "%s  (DISTRICT %d)", k == me ? "YOU" : nameOf(k), k + 1);
      gameFrame.setTextColor(k == me ? COLOR_GOLD : TFT_WHITE);
      gameFrame.drawString(text, 94, y, 2);
      gameFrame.setTextColor(rgb(182,182,219));
      gameFrame.drawString(k == winner ? "THE VICTOR" : t.alive ? "STILL STANDING" : causeText(t.cause), 94, y + 15, 1);
    }
    snprintf(text, sizeof(text), "THE GAMES LASTED %d:%02d", resultSeconds / 60, resultSeconds % 60);
    gameFrame.setTextColor(rgb(182,182,219));
    gameFrame.drawCentreString(text, 160, 168, 2);
  }
  if (role == GUEST) {
    gameFrame.setTextColor(rgb(182,182,219));
    gameFrame.drawCentreString("THE HOST CAN START ANOTHER ROUND", 160, 184, 1);
    button(leaveButton, "LEAVE", rgb(146,0,85));
  } else {
    button(againButton, "PLAY AGAIN", rgb(0,146,73));
    button(menuButton, role == HOST ? "LEAVE" : "MENU", rgb(109,36,146));
  }
}

void drawPaused() {
  GameGfx::darkenRect(0, 0, 320, 240);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawCentreString("PAUSED", 160, 90, 4);
  button(resumeButton, "RESUME", rgb(0,109,170));
  button(quitButton, "QUIT", rgb(146,0,85));
}
void drawLeaveConfirm() {
  GameGfx::darkenRect(0, 0, 320, 240);
  gameFrame.setTextColor(TFT_WHITE);
  if (role == HOST) gameFrame.drawCentreString("END THE GAMES FOR EVERYONE?", 160, 96, 2);
  else gameFrame.drawCentreString("LEAVE THE GAMES?", 160, 90, 4);
  button(stayButton, "STAY", rgb(0,109,170));
  button(quitMakerButton, "LEAVE", rgb(146,0,85));
}

bool linked() { return role != SOLO && stage != MENU && stage != LOBBY; }
bool playing() { return stage == COUNTDOWN || stage == PLAY; }

void render(uint32_t now = millis()) {
  lastFrame = now;
  switch (stage) {
    case MENU: drawMenu(now); break;
    case LOBBY: NetLink::drawLobby("HUNGRY GAMES", now); break;
    case AVATAR: drawAvatar(now); break;
    case WAITING: drawWaiting(now); break;
    case OVER: drawOver(now); break;
    default:
      if (maker) drawMakerView(now);
      else {
        drawTributeView(stage == PAUSED ? pausedAt : now);
        if (stage == PAUSED) drawPaused();
      }
      if (confirmLeave) drawLeaveConfirm();
  }
  if (linked() && NetLink::lost()) NetLink::drawLost();
  UiNavigation::draw();
  gameFrame.pushSprite(0, 0);
}

// ---- Input ------------------------------------------------------------------------------
int navItems(const TouchButton **items) {
  int n = 0;
  if (linked() && NetLink::lost()) { items[0] = &NetLink::okButton; return 1; }
  if (confirmLeave && playing()) { items[n++] = &stayButton; items[n++] = &quitMakerButton; return n; }
  switch (stage) {
    case MENU: items[n++] = &soloButton; items[n++] = &nearbyButton; items[n++] = &hostRoleButton; break;
    case LOBBY: return NetLink::navItems(items);
    case AVATAR:
      layoutAvatar();
      items[n++] = &boyButton; items[n++] = &girlButton;
      for (int i = 0; i < shirtCount; ++i) items[n++] = &shirtButtons[i];
      for (int i = 0; i < skinCount; ++i) items[n++] = &skinButtons[i];
      for (int i = 0; i < hairCount; ++i) items[n++] = &hairButtons[i];
      items[n++] = &readyButton;
      break;
    case WAITING: items[n++] = &leaveButton; break;
    case PAUSED: items[n++] = &resumeButton; items[n++] = &quitButton; break;
    case COUNTDOWN:
    case PLAY:
      if (!maker) break;  // A tribute's buttons walk and fight.
      {
        layoutTools();
        const uint8_t *tools;
        const int count = currentTools(tools);
        for (int i = 0; i < count; ++i) items[n++] = &toolButtons[i];
        items[n++] = &toolButtons[6];
      }
      break;
    case OVER:
      if (role == GUEST) items[n++] = &leaveButton;
      else { items[n++] = &againButton; items[n++] = &menuButton; }
      break;
  }
  return n;
}
const TouchButton *navBack() {
  if (linked() && NetLink::lost()) return &NetLink::okButton;
  if (confirmLeave && playing()) return &stayButton;
  switch (stage) {
    case MENU: return &backButton;
    case LOBBY: return NetLink::back();
    case AVATAR: return &backButton;
    case WAITING: return &leaveButton;
    case PAUSED: return &resumeButton;
    case COUNTDOWN:
    case PLAY: return maker ? &makerBack : nullptr;
    case OVER: return role == GUEST ? &leaveButton : &menuButton;
  }
  return nullptr;
}
int navContext() {
  if (linked() && NetLink::lost()) return 15;
  if (confirmLeave && playing()) return 10;
  switch (stage) {
    case MENU: return 0;
    case LOBBY: return 1 + NetLink::navContext() % 4;
    case AVATAR: return 5;
    case WAITING: return 6;
    case OVER: return 7;
    case PAUSED: return 8;
    default: return maker ? (night ? 12 : 11) : 9;
  }
}

void leave() {
  if (role != SOLO) NetLink::close();
  role = SOLO;
  maker = false;
  me = 0;
  stage = MENU;
  armedTool = -1;
  zoom = confirmLeave = false;
  endAt = 0;
  GameAudio::stop();
}

void pause(uint32_t pausedFor) {
  // Arena time runs in steps, so only the step clock needs to skip the sleep.
  lastStep += pausedFor;
  if (endAt) endAt += pausedFor;
  for (uint32_t &r : toolReady) r += pausedFor;
}

// The Game Maker releases a hazard at (x, y) in the arena.
void release(int tool, float x, float y, uint32_t now) {
  armedTool = -1;
  if (!spawnHazard(toolHazard[tool], x, y, now)) { note("TOO MUCH IS GOING ON ALREADY", now); return; }
  toolReady[tool] = now + toolCooldown[tool];
  burst(x, y, rgb(255,255,255), 10, 40, now, 2);
}
void updateMaker(uint32_t now, bool tapped, uint16_t x, uint16_t y) {
  fixFocus();
  if (!tapped) return;
  if (makerBack.contains(x, y)) { confirmLeave = true; armedTool = -1; GameAudio::play(GameAudio::Click); return; }
  layoutTools();
  if (toolButtons[6].contains(x, y)) { zoom = !zoom; GameAudio::play(GameAudio::Click); return; }
  const Tribute &f = tributes[focus];
  const uint8_t *tools;
  const int count = currentTools(tools);
  for (int i = 0; i < count; ++i) {
    if (!toolButtons[i].contains(x, y)) continue;
    const int tool = tools[i];
    if (stage != PLAY) { note("WAIT FOR THE GAMES TO BEGIN", now); GameAudio::play(GameAudio::Click); return; }
    if (now < toolReady[tool]) { note("THAT ONE IS STILL RECHARGING", now); GameAudio::play(GameAudio::Click); return; }
    if (toolGift[tool] >= 0) {
      // Sponsor whoever is being watched.
      if (!gift(focus, toolGift[tool], now)) { note("NO ROOM FOR A GIFT RIGHT NOW", now); return; }
      toolReady[tool] = now + toolCooldown[tool];
      char text[40];
      snprintf(text, sizeof(text), "SENT %s TO %s", itemNames[giftItems[toolGift[tool]]], nameOf(focus));
      note(text, now);
      GameAudio::play(GameAudio::Happy);
      return;
    }
    if (armedTool == tool) {
      // Pressed again: send it somewhere near the watched tribute.
      const bool far = !isArea(toolHazard[tool]);
      float hx = f.x, hy = f.y;
      openSpot(f.x, f.y, far ? 90 : 45, far ? 120 : 70, hx, hy, false);
      release(tool, hx, hy, now);
      return;
    }
    armedTool = tool;
    GameAudio::play(GameAudio::Click);
    return;
  }
  if (x >= 254 || y < 24 || y >= 216) return;
  float wx, wy;
  if (zoom) {
    int camX, camY;
    camera(f, camX, camY);
    wx = camX + x; wy = camY + y + 8;
  } else { wx = x * 2; wy = (y - 24) * 2; }
  if (armedTool >= 0) { release(armedTool, wx, wy, now); return; }
  // Otherwise a tap picks the tribute to watch.
  int best = -1;
  float bestD = 18;
  for (int k = 0; k < tributeCount; ++k) {
    if (!tributes[k].alive) continue;
    const float d = hypotf(tributes[k].x - wx, tributes[k].y - wy);
    if (d < bestD) { bestD = d; best = k; }
  }
  if (best >= 0) { focus = best; GameAudio::play(GameAudio::Click); }
}

// A joined console between host snapshots: its own tribute walks here.
void guestStep(float dt, const Control &c, uint32_t now) {
  // Counts down even if snapshots go missing; the host says when it's over.
  if (stage == COUNTDOWN) { countdownLeft = max(0.0f, countdownLeft - dt); countdownBeep(); }
  if (me < 0) return;
  Tribute &p = tributes[me];
  p.attackIn -= dt; p.swingFor -= dt; p.hurtFor -= dt; p.calmFor -= dt; p.angryFor -= dt;
  if (!p.alive) return;
  if (autopilot) {
    if (stage != PLAY) return;
    p.thinkIn -= dt;
    if (p.thinkIn <= 0) think(me);
    act(me, dt, now);
  } else localControl(p, c, dt);
}

void updateArena(uint32_t now, bool touching, bool tapped, uint16_t x, uint16_t y, uint8_t held, uint8_t pressed) {
  // Leaving a linked game, or pausing alone.
  if (confirmLeave) {
    if (tapped && stayButton.contains(x, y)) confirmLeave = false;
    else if (tapped && quitMakerButton.contains(x, y)) { leave(); return; }
    touching = tapped = false;
    held = pressed = 0;  // The games go on while you decide.
  } else if (!maker && ((tapped && pauseButton.contains(x, y)) || ((held & 3) == 3 && (pressed & 3)))) {
    GameAudio::play(GameAudio::Click);
    if (role == SOLO) { pausedAt = now; pausedFrom = stage; stage = PAUSED; return; }
    confirmLeave = true;
    touching = tapped = false;
    held = pressed = 0;
  }
  if (maker) updateMaker(now, tapped, x, y);
  Control c = {0, false, false, 0, 0};
  if (!maker) {
    const int v = viewer();
    int camX, camY;
    camera(tributes[v], camX, camY);
    if (me >= 0 && tributes[me].alive) {
      const bool onButton = attackButton.contains(x, y) && stage == PLAY;
      if (touching && !onButton && y > 18) { c.touch = true; c.tx = camX + x; c.ty = camY + y + 8; }
      if ((held & 3) != 3) c.turn = (held & 2 ? 1 : 0) - (held & 1 ? 1 : 0);
      c.forward = held & 4;
      // Attack: P3, the ATK button, or a tap right on someone.
      bool strike = pressed & 8;
      if (tapped && onButton) strike = true;
      if (tapped && !onButton && y > 18) {
        const float wx = camX + x, wy = camY + y;
        for (int k = 0; k < tributeCount; ++k)
          if (k != me && tributes[k].alive && hypotf(shownX(tributes[k]) - wx, shownY(tributes[k]) - 10 - wy) < 18) strike = true;
        for (const Tribute &u : mutts)
          if (u.alive && hypotf(u.x - wx, u.y - 6 - wy) < 18) strike = true;
        if (strike) c.touch = false;
      }
      if (strike) attack(me, now);
    } else if ((tapped && y > 18) || (pressed & 4)) {
      // Fallen: watch someone else.
      for (int i = 1; i <= tributeCount; ++i) {
        const int k = (v + i) % tributeCount;
        if (tributes[k].alive) { focus = k; break; }
      }
    }
  }
  if (now - lastStep > 200) lastStep = now - 200;
  if (role == GUEST) {
    while (now - lastStep >= 20) { lastStep += 20; guestStep(stepTime, c, now); }
    if (me >= 0 && tributes[me].alive && now - lastMove >= 60) { lastMove = now; sendMove(); }
    for (Tribute &t : tributes) {
      t.showX += (t.x - t.showX) * 0.35f;
      t.showY += (t.y - t.showY) * 0.35f;
    }
    return;
  }
  while (stage != OVER && now - lastStep >= 20) {
    lastStep += 20;
    step(stepTime, c, now);
  }
  if (role == HOST && stage != OVER && now - lastSnap >= 80) { lastSnap = now; sendSnapshot(); }
}

void update(uint32_t now, bool touching, bool tapped, uint16_t x, uint16_t y, uint8_t held, uint8_t pressed) {
  if (linked()) {
    NetLink::poll(now);
    pollNet(now);
    if (stage == MENU) { render(now); return; }  // Everyone left.
    if (NetLink::lost()) {
      if (tapped && NetLink::okButton.contains(x, y)) { leave(); render(now); return; }
      if (tapped || now - lastFrame >= 150) render(now);
      return;
    }
  }
  switch (stage) {
    case MENU:
      if (tapped) {
        if (backButton.contains(x, y)) { drawGameList(); return; }
        if (soloButton.contains(x, y)) { role = SOLO; maker = false; me = 0; stage = AVATAR; GameAudio::play(GameAudio::Click); }
        else if (nearbyButton.contains(x, y)) {
          const uint8_t info[1] = {(uint8_t)hostMaker};
          NetLink::beginGroup("HG2", maxHumans, info, sizeof(info));
          stage = LOBBY;
          GameAudio::play(GameAudio::Click);
        } else if (hostRoleButton.contains(x, y)) { hostMaker = !hostMaker; GameAudio::play(GameAudio::Click); }
      }
      if (tapped || now - lastFrame >= 50) render(now);
      return;
    case LOBBY:
      switch (NetLink::lobbyUpdate(now, tapped, x, y)) {
        case NetLink::CANCELLED: stage = MENU; break;
        case NetLink::JOINED: joined(); break;
        default: break;
      }
      if (tapped || now - lastFrame >= 100) render(now);
      return;
    case AVATAR:
      if (tapped) {
        layoutAvatar();
        bool changed = true;
        if (backButton.contains(x, y)) {
          if (role == SOLO) stage = MENU; else leave();
          GameAudio::play(GameAudio::Click);
          render(now);
          return;
        } else if (boyButton.contains(x, y)) avatarGirl = false;
        else if (girlButton.contains(x, y)) avatarGirl = true;
        else if (readyButton.contains(x, y)) {
          GameAudio::play(GameAudio::Start);
          if (role == SOLO) startSolo(now);
          else if (role == HOST) {
            slotLooks[0][0] = myLook(); slotLooks[0][1] = avatarShirt;
            ready[0] = true;
            stage = WAITING;
            sendReady();
            checkStart(now);
          } else {
            const uint8_t m[3] = {'L', myLook(), avatarShirt};
            NetLink::send(m, sizeof(m));
            stage = WAITING;
          }
          render(now);
          return;
        } else {
          changed = false;
          for (int i = 0; i < shirtCount; ++i) if (shirtButtons[i].contains(x, y)) { avatarShirt = i; changed = true; }
          for (int i = 0; i < skinCount; ++i) if (skinButtons[i].contains(x, y)) { avatarSkin = i; changed = true; }
          for (int i = 0; i < hairCount; ++i) if (hairButtons[i].contains(x, y)) { avatarHair = i; changed = true; }
        }
        if (changed) GameAudio::play(GameAudio::Click);
      }
      if (tapped || now - lastFrame >= 60) render(now);
      return;
    case WAITING:
      if (tapped && leaveButton.contains(x, y)) { leave(); render(now); return; }
      if (tapped || now - lastFrame >= 120) render(now);
      return;
    case COUNTDOWN:
    case PLAY:
      updateArena(now, touching, tapped, x, y, held, pressed);
      if (stage == MENU || stage == PAUSED) { render(now); return; }
      if (tapped || now - lastFrame >= 33) render(now);
      return;
    case PAUSED:
      if (tapped && resumeButton.contains(x, y)) {
        const uint32_t d = now - pausedAt;
        lastStep += d;
        if (endAt) endAt += d;
        stage = pausedFrom;
      } else if (tapped && quitButton.contains(x, y)) { leave(); render(now); return; }
      if (tapped || now - lastFrame >= 200) render(now);
      return;
    case OVER:
      if (role == GUEST) {
        if (tapped && leaveButton.contains(x, y)) { leave(); render(now); return; }
      } else if (tapped && againButton.contains(x, y)) {
        if (role == HOST) rematch(); else stage = AVATAR;
        GameAudio::play(GameAudio::Click);
      } else if (tapped && menuButton.contains(x, y)) { leave(); GameAudio::play(GameAudio::Click); }
      if (tapped || now - lastFrame >= 50) render(now);
      return;
  }
}
} // namespace HungryGames

void beginHungryGames() {
  GameAudio::stop();
  GameAudio::play(GameAudio::Click);
  gameState = HUNGRY_GAMES;
  HungryGames::loadRecords();
  // A solo game left mid-way waits paused; a linked one was closed on the way out.
  if (HungryGames::role == HungryGames::SOLO &&
      (HungryGames::stage == HungryGames::PLAY || HungryGames::stage == HungryGames::COUNTDOWN)) {
    HungryGames::pausedFrom = HungryGames::stage;
    HungryGames::stage = HungryGames::PAUSED;
    HungryGames::pausedAt = millis();
  } else if (HungryGames::role != HungryGames::SOLO) HungryGames::leave();
  else if (HungryGames::stage != HungryGames::PAUSED && HungryGames::stage != HungryGames::AVATAR) HungryGames::stage = HungryGames::MENU;
  HungryGames::render();
}
