#pragma once
#include "NetLink.h"
#include <stdarg.h>
// Tank Tumble: 2 to 4 tanks on rolling hills take turns lobbing shells. Set
// the barrel's angle and the shot's power, mind the wind, and blow the other
// tanks (and the hills) apart. The last tank standing wins the round; between
// rounds each player spends prize money in a shop of special shells. First to
// win 3 rounds wins the match.
//
// Seats: RED, BLUE, GREEN and GOLD can each be a PLAYER, the computer (CPU)
// or OFF. On one console the players take turns on the same screen.
// On 2-4 consoles (NEARBY, through the NetLink lobby) each console plays one
// tank, in the order they joined; seats switched on beyond that are CPU
// tanks, run by the host. If a console leaves, the computer takes over its
// tank. Consoles run the same simulation in fixed steps from a shared seed,
// so only the shots and shop picks travel over the radio.
//
// Buttons while aiming: P3 picks ANGLE / POWER / WEAPON / EXIT, P0/P1 change
// it (hold to go faster), P2 fires. Or drag on the sky to aim and tap FIRE.
namespace TankTumble {
using GameGfx::rgb;

enum Stage { MENU, LOBBY, SHOP, PLAY, ROUND_OVER, MATCH_OVER };
enum Mode { LOCAL, NET };
enum Seat : uint8_t { SEAT_PLAYER, SEAT_CPU, SEAT_OFF };
enum Kind : uint8_t { NORMAL, TRIPLE, BOUNCE, DRILL, MUD, CLUSTER };
struct Weapon { const char *name, *info; uint16_t price; uint8_t pack, radius, damage; Kind kind; uint16_t color; };
const Weapon weapons[] = {
  {"PEA SHOT",   "never runs out",   0,   0,  9, 30, NORMAL,  rgb(219,219,219)},
  {"BIG BANG",   "huge blast",       120, 2, 20, 55, NORMAL,  rgb(255,73,0)},
  {"TRIPLE",     "3 shells at once", 150, 2, 10, 28, TRIPLE,  rgb(255,219,0)},
  {"BOINGER",    "bounces twice",    100, 3, 13, 40, BOUNCE,  rgb(0,255,170)},
  {"TUNNEL BUG", "digs into hills",  90,  3,  7, 35, DRILL,   rgb(182,109,36)},
  {"MUD PIE",    "builds a hill",    60,  3, 22,  0, MUD,     rgb(146,73,0)},
  {"SPARKLES",   "splits in 5",      180, 2,  8, 24, CLUSTER, rgb(255,109,255)},
};
constexpr int weaponCount = 7, shieldItem = 7, shopRows = 8, shieldPrice = 150, shieldHp = 60;
constexpr int fieldTop = 24, groundBottom = 208, roundsToWin = 3, startMoney = 200;
constexpr int maxTanks = 4;
constexpr float dt = 1.0f / 120, gravity = 160, speedPerPower = 3.0f, windPush = 4.0f;
const char *const playerNames[maxTanks] = {"RED", "BLUE", "GREEN", "GOLD"};
const uint16_t tankColors[maxTanks] = {rgb(219,36,0), rgb(0,109,255), rgb(0,182,0), rgb(255,182,0)};
const char *const levelNames[3] = {"EASY", "MEDIUM", "HARD"};
const char *const seatNames[3] = {"PLAYER", "CPU", "OFF"};

struct Tank {
  float x, y, fallFrom;
  int health, angle, power, weapon, money, wins, shield;
  uint8_t ammo[weaponCount], shields;
  bool alive, falling;
};
struct Shell { float x, y, vx, vy; uint8_t weapon, bounces; int8_t owner; bool active, child; };
struct Blast { int16_t x, y, r, t; bool dirt; };

Stage stage = MENU;
Mode mode = LOCAL;
int level = 1;
Seat seats[maxTanks] = {SEAT_PLAYER, SEAT_CPU, SEAT_OFF, SEAT_OFF};
Tank tanks[maxTanks];
int tankCount = 2;
bool cpu[maxTanks];                          // Played by the computer.
uint8_t colorOf[maxTanks] = {0, 1, 2, 3};    // Each tank's seat color.
uint8_t ground[320];
Shell shells[8];
Blast blasts[8];
int wind = 0, turn = 0, roundNum = 0, roundWinner = -1, localPlayer = 0, shopPlayer = 0;
int flightSteps = 0;
bool resolving = false;
uint32_t matchSeed = 1, rngState = 1, lastFrame = 0, simClock = 0;

const char *name(int i) { return playerNames[colorOf[i]]; }
uint16_t color(int i) { return tankColors[colorOf[i]]; }
// The computer's tanks run on one console only: the host's, when networked.
bool runsCpu(int p) { return cpu[p] && (mode == LOCAL || NetLink::isHost); }
bool isLocal(int p) { return !cpu[p] && (mode == LOCAL || p == localPlayer); }
bool controls(int p) { return isLocal(p) || runsCpu(p); }

// ---- Shared random numbers -------------------------------------------------------------
// Networked consoles draw the same numbers from the same seed.
uint32_t rng() { rngState ^= rngState << 13; rngState ^= rngState >> 17; rngState ^= rngState << 5; return rngState; }
int rngRange(int lo, int hi) { return lo + (int)(rng() % (uint32_t)(hi - lo + 1)); }

// ---- Network ------------------------------------------------------------------------------
// Messages are short text naming the tank, like "SHOT 2 45 70 1", carried by
// NetLink; the host passes each one on to the other consoles.
//   SHOT p angle power weapon       a tank fires (reliable)
//   READY p money ammo x7 shields   a tank's shopping is done (reliable)
//   CPU p                           the computer takes over tank p (host)
//   AIM p angle power weapon        the barrel moving while aiming (fast)
bool netLost = false, localReady = false;
const char *netLostText = "";
uint8_t readyMask = 0;
struct ShopState { int money; uint8_t ammo[weaponCount], shields; } shopState[maxTanks];
struct PendingShot { int p, angle, power, weapon; } pendingShots[4];
int pendingCount = 0;
uint32_t lastAimSent = 0;
int sentAngle = -1, sentPower = -1, sentWeapon = -1;

void sendReliable(const char *format, ...) {
  char text[80];
  va_list args;
  va_start(args, format);
  vsnprintf(text, sizeof(text), format, args);
  va_end(args);
  NetLink::send(text, strlen(text) + 1);
}

void closeNet() { NetLink::close(); }

// ---- The world ------------------------------------------------------------------------------
int restY(float x) {
  int best = groundBottom;
  for (int c = (int)x - 7; c <= (int)x + 7; ++c) if (c >= 0 && c < 320 && ground[c] < best) best = ground[c];
  return best;
}

void makeTerrain() {
  const float base = rngRange(125, 165);
  const float a1 = rngRange(15, 40), f1 = 6.2832f / rngRange(180, 360), p1 = rngRange(0, 628) / 100.0f;
  const float a2 = rngRange(5, 20), f2 = 6.2832f / rngRange(60, 120), p2 = rngRange(0, 628) / 100.0f;
  const float a3 = rngRange(2, 6), f3 = 6.2832f / rngRange(20, 40), p3 = rngRange(0, 628) / 100.0f;
  for (int x = 0; x < 320; ++x) {
    const float h = base + a1 * sinf(x * f1 + p1) + a2 * sinf(x * f2 + p2) + a3 * sinf(x * f3 + p3);
    ground[x] = (uint8_t)constrain((int)h, 70, 200);
  }
}

void placeTank(Tank &t, int x) {
  t.x = x;
  const int flat = ground[x];
  for (int c = x - 9; c <= x + 9; ++c) if (c >= 0 && c < 320) ground[c] = flat;
  t.y = restY(t.x);
}

void carve(int cx, int cy, int r) {
  for (int x = max(0, cx - r); x <= min(319, cx + r); ++x) {
    const int dy = (int)sqrtf((float)(r * r - (x - cx) * (x - cx)));
    const int top = max(cy - dy, (int)ground[x]), bottom = min(cy + dy, groundBottom);
    if (bottom > top) ground[x] = (uint8_t)min(groundBottom, ground[x] + (bottom - top));  // Dirt above falls in.
  }
}

void addDirt(int cx, int r) {
  for (int x = max(0, cx - r); x <= min(319, cx + r); ++x) {
    const int chord = (int)(2 * sqrtf((float)(r * r - (x - cx) * (x - cx))) * 0.6f);
    ground[x] = (uint8_t)max(40, ground[x] - chord);
  }
}

void addBlast(int x, int y, int r, bool dirt) {
  for (auto &b : blasts) if (b.t <= 0) { b = {(int16_t)x, (int16_t)y, (int16_t)r, 36, dirt}; return; }
}

void hurt(int victim, int amount, int owner) {
  Tank &t = tanks[victim];
  if (!t.alive || amount <= 0) return;
  const int blocked = min(t.shield, amount);
  t.shield -= blocked;
  amount -= blocked;
  if (owner >= 0 && owner != victim) tanks[owner].money += (amount + blocked) * 2;
  t.health -= amount;
  if (t.health <= 0) {
    t.health = 0;
    t.alive = false;
    carve((int)t.x, (int)t.y - 4, 14);
    addBlast((int)t.x, (int)t.y - 4, 22, false);
  }
}

void explode(float x, float y, int weapon, int owner) {
  const Weapon &w = weapons[weapon];
  carve((int)x, (int)y, w.radius);
  addBlast((int)x, (int)y, w.radius, false);
  for (int i = 0; i < tankCount; ++i) {
    const float dx = tanks[i].x - x, dy = tanks[i].y - 4 - y, d = sqrtf(dx * dx + dy * dy), reach = w.radius + 8.0f;
    if (d < reach) hurt(i, (int)(w.damage * (1 - d / reach) + 0.5f), owner);
  }
}

void fire(int who, int angle, int power, int weapon) {
  Tank &t = tanks[who];
  t.angle = angle; t.power = power;
  if (weapon && t.ammo[weapon]) --t.ammo[weapon];
  else weapon = 0;
  t.weapon = weapon;
  const Weapon &w = weapons[weapon];
  const int spread = w.kind == TRIPLE ? 1 : 0;
  for (int k = -spread; k <= spread; ++k) {
    const float a = (angle + k * 5) * PI / 180;
    for (auto &s : shells)
      if (!s.active) {
        s = {t.x + cosf(a) * 11, t.y - 7 - sinf(a) * 11, cosf(a) * power * speedPerPower, -sinf(a) * power * speedPerPower,
             (uint8_t)weapon, (uint8_t)(w.kind == BOUNCE ? 2 : 0), (int8_t)who, true, false};
        break;
      }
  }
  resolving = true;
  flightSteps = 0;
  GameAudio::play(GameAudio::Shot);
}

void landShell(Shell &s) {
  const Weapon &w = weapons[s.weapon];
  const int ix = constrain((int)s.x, 0, 319);
  if (w.kind == BOUNCE && s.bounces > 0 && fabsf(s.vy) > 40) {
    --s.bounces;
    s.y = ground[ix] - 1;
    s.vy = -fabsf(s.vy) * 0.6f;
    s.vx *= 0.85f;
    GameAudio::play(GameAudio::Pop);
    return;
  }
  s.active = false;
  if (w.kind == MUD) {
    addDirt(ix, w.radius);
    addBlast(ix, ground[ix], w.radius, true);
    for (int i = 0; i < tankCount; ++i) {
      Tank &t = tanks[i];
      if (t.alive && t.y > restY(t.x)) t.y = restY(t.x);
    }
    GameAudio::play(GameAudio::Pop);
    return;
  }
  if (w.kind == DRILL) {
    // Burrow down along the shot's path, then pop at the end of the tunnel.
    float dx = s.vx, dy = max(s.vy, fabsf(s.vx));
    const float len = sqrtf(dx * dx + dy * dy);
    dx /= len; dy /= len;
    for (int d = 0; d < 48; d += 4) carve((int)(s.x + dx * d), (int)(s.y + dy * d), 6);
    explode(s.x + dx * 48, s.y + dy * 48, s.weapon, s.owner);
  } else explode(s.x, s.y, s.weapon, s.owner);
  GameAudio::play(w.radius >= 18 ? GameAudio::Crash : GameAudio::Hit);
}

// One fixed simulation step; identical on every networked console.
void simStep() {
  for (auto &s : shells) {
    if (!s.active) continue;
    const float oldVy = s.vy;
    s.vx += wind * windPush * dt;
    s.vy += gravity * dt;
    s.x += s.vx * dt;
    s.y += s.vy * dt;
    if (weapons[s.weapon].kind == CLUSTER && !s.child && oldVy < 0 && s.vy >= 0) {
      // Split at the top of the arc.
      s.active = false;
      int made = 0;
      for (auto &c : shells)
        if (!c.active && made < 5) { c = s; c.active = true; c.child = true; c.vx = s.vx + (made - 2) * 30; ++made; }
      GameAudio::play(GameAudio::Pop);
      continue;
    }
    if (s.x < -30 || s.x > 350 || s.y > 260) { s.active = false; continue; }
    if (s.x < 0 || s.x >= 320) continue;
    bool hitTank = false;
    for (int i = 0; i < tankCount; ++i) {
      const Tank &t = tanks[i];
      if (t.alive && fabsf(s.x - t.x) <= 8 && s.y >= t.y - 9 && s.y <= t.y + 1) hitTank = true;
    }
    if (hitTank) { s.active = false; explode(s.x, s.y, s.weapon, s.owner); GameAudio::play(GameAudio::Crash); continue; }
    if (s.y >= ground[(int)s.x]) landShell(s);
  }
  for (auto &b : blasts) if (b.t > 0) --b.t;
  for (int i = 0; i < tankCount; ++i) {
    Tank &t = tanks[i];
    const int rest = restY(t.x);
    if (t.y < rest) {
      if (!t.falling) { t.falling = true; t.fallFrom = t.y; }
      t.y = min((float)rest, t.y + 1.2f);
    } else {
      t.y = rest;
      if (t.falling) {
        t.falling = false;
        const int drop = (int)(t.y - t.fallFrom) - 14;
        if (drop > 0 && t.alive) hurt(i, drop / 2, -1);
      }
    }
  }
  if (++flightSteps > 120 * 15) for (auto &s : shells) s.active = false;
}

bool settled() {
  for (auto &s : shells) if (s.active) return false;
  for (auto &b : blasts) if (b.t > 0) return false;
  for (int i = 0; i < tankCount; ++i) if (tanks[i].falling) return false;
  return true;
}

int aliveCount() {
  int n = 0;
  for (int i = 0; i < tankCount; ++i) n += tanks[i].alive;
  return n;
}
int matchWinner() {
  for (int i = 0; i < tankCount; ++i) if (tanks[i].wins >= roundsToWin) return i;
  return -1;
}

// ---- Rounds -----------------------------------------------------------------------------------
uint32_t cpuReadyAt = 0;
int cpuAngle = 0, cpuPower = 0;
bool cpuPlanned = false;
int cpuShots[maxTanks];  // Shots this round, for zeroing in.

void beginAim(uint32_t now) {
  cpuPlanned = false;
  cpuReadyAt = now + 700;
  // A shot from another console may already be waiting: it is kept.
}

void startRound(uint32_t now) {
  ++roundNum;
  rngState = matchSeed ^ (roundNum * 2654435761u);
  if (!rngState) rngState = 1;
  makeTerrain();
  // Each tank gets its own stretch of hills, in a shuffled order.
  int order[maxTanks];
  for (int i = 0; i < tankCount; ++i) order[i] = i;
  for (int i = tankCount - 1; i > 0; --i) { const int j = rng() % (i + 1); const int k = order[i]; order[i] = order[j]; order[j] = k; }
  const int stretch = 320 / tankCount;
  for (int i = 0; i < tankCount; ++i)
    placeTank(tanks[order[i]], constrain(i * stretch + stretch / 2 + rngRange(-stretch / 4, stretch / 4), 20, 300));
  wind = rngRange(-8, 8);
  turn = (roundNum - 1) % tankCount;
  for (int i = 0; i < tankCount; ++i) {
    Tank &t = tanks[i];
    if (mode == NET) {
      // Everyone's shopping, as each console reported it.
      t.money = shopState[i].money;
      memcpy(t.ammo, shopState[i].ammo, sizeof(t.ammo));
      t.shields = shopState[i].shields;
    }
    t.health = 100; t.alive = true; t.falling = false;
    t.angle = t.x < 160 ? 45 : 135; t.power = 55; t.weapon = 0;
    t.shield = 0;
    if (t.shields) { --t.shields; t.shield = shieldHp; }
    cpuShots[i] = 0;
  }
  for (auto &s : shells) s.active = false;
  for (auto &b : blasts) b.t = 0;
  resolving = false;
  readyMask = 0;
  localReady = false;
  stage = PLAY;
  simClock = now;
  GameAudio::play(GameAudio::Start);
  beginAim(now);
}

void endTurn(uint32_t now) {
  resolving = false;
  if (aliveCount() < 2) {
    roundWinner = -1;
    for (int i = 0; i < tankCount; ++i) {
      tanks[i].money += 60;
      if (tanks[i].alive) roundWinner = i;
    }
    if (roundWinner >= 0) { ++tanks[roundWinner].wins; tanks[roundWinner].money += 150; }
    stage = matchWinner() >= 0 ? MATCH_OVER : ROUND_OVER;
    bool anyLocal = false;
    for (int i = 0; i < tankCount; ++i) anyLocal |= isLocal(i);
    const bool cheer = roundWinner < 0 || isLocal(roundWinner) || !anyLocal;
    GameAudio::play(cheer ? GameAudio::Win : GameAudio::Lose);
    return;
  }
  for (int k = 1; k <= tankCount; ++k) {
    const int next = (turn + k) % tankCount;
    if (tanks[next].alive) { turn = next; break; }
  }
  wind = constrain(wind + rngRange(-2, 2), -10, 10);
  beginAim(now);
}

// ---- Computer player ---------------------------------------------------------------------------
// Flies a test shell without touching the world; returns how far from the
// target it lands, with a penalty for landing near itself.
float tryShot(int who, int target, int angle, int power) {
  const Tank &me = tanks[who], &them = tanks[target];
  const float a = angle * PI / 180;
  float x = me.x + cosf(a) * 11, y = me.y - 7 - sinf(a) * 11;
  float vx = cosf(a) * power * speedPerPower, vy = -sinf(a) * power * speedPerPower;
  for (int step = 0; step < 120 * 12; ++step) {
    vx += wind * windPush * dt; vy += gravity * dt;
    x += vx * dt; y += vy * dt;
    if (x < -30 || x > 350 || y > 260) return 9999;
    if (x < 0 || x >= 320) continue;
    if (fabsf(x - them.x) <= 8 && y >= them.y - 9 && y <= them.y + 1) return 0;
    if (y >= ground[(int)x]) {
      const float miss = fabsf(x - them.x) + fabsf(y - them.y) * 0.5f;
      return miss + (fabsf(x - me.x) < 25 ? 300 : 0);
    }
  }
  return 9999;
}

// Easy picks any tank; Medium the nearest; Hard leans toward weak ones.
int cpuTarget(int who) {
  int best = -1;
  float bestScore = 1e9f;
  for (int i = 0; i < tankCount; ++i) {
    if (i == who || !tanks[i].alive) continue;
    const float d = fabsf(tanks[i].x - tanks[who].x);
    const float score = level == 0 ? random(1000) : level == 1 ? d : d * 0.6f + tanks[i].health;
    if (score < bestScore) { bestScore = score; best = i; }
  }
  return best;
}

void cpuPlan(int who) {
  Tank &me = tanks[who];
  const int target = cpuTarget(who);
  cpuAngle = me.angle; cpuPower = me.power;
  cpuPlanned = true;
  if (target < 0) return;
  float best = 1e9f;
  for (int angle = 10; angle <= 170; angle += 3)
    for (int power = 20; power <= 100; power += 3) {
      const float miss = tryShot(who, target, angle, power);
      if (miss < best) { best = miss; cpuAngle = angle; cpuPower = power; }
    }
  // Fine-tune around the best coarse shot.
  const int coarseAngle = cpuAngle, coarsePower = cpuPower;
  for (int angle = coarseAngle - 2; angle <= coarseAngle + 2; ++angle)
    for (int power = coarsePower - 2; power <= coarsePower + 2; ++power) {
      if (angle < 0 || angle > 180 || power < 5 || power > 100) continue;
      const float miss = tryShot(who, target, angle, power);
      if (miss < best) { best = miss; cpuAngle = angle; cpuPower = power; }
    }
  // Aim wobbles by level and settles a little with every shot, like a
  // player correcting after each miss.
  const float settle = max(0.3f, 1.0f - 0.2f * cpuShots[who]++);
  const int angleError = (int)((level == 0 ? 8 : level == 1 ? 4 : 1) * settle + 0.5f);
  const int powerError = (int)((level == 0 ? 10 : level == 1 ? 5 : 1) * settle + 0.5f);
  cpuAngle = constrain(cpuAngle + (int)random(-angleError, angleError + 1), 0, 180);
  cpuPower = constrain(cpuPower + (int)random(-powerError, powerError + 1), 5, 100);
  // Pick a shell: the harder levels use their strongest one.
  int weapon = 0;
  const int order[] = {1, 6, 2, 3, 4};
  if (level == 0) { for (int tries = 0; tries < 6 && !weapon; ++tries) { const int w = random(1, weaponCount); if (me.ammo[w] && w != 5) weapon = w; } }
  else for (int w : order) if (me.ammo[w]) { weapon = w; break; }
  me.weapon = weapon;
}

void cpuShop(Tank &t) {
  if (level > 0 && t.money >= shieldPrice && !t.shields) { t.money -= shieldPrice; ++t.shields; }
  const int wishes[] = {1, 6, 2, 3, 1, 2};
  for (int round = 0; round < 3; ++round)
    for (int w : wishes)
      if (t.money >= weapons[w].price && t.ammo[w] < 6 && (level > 0 || random(2))) { t.money -= weapons[w].price; t.ammo[w] += weapons[w].pack; }
}

// ---- Shop ----------------------------------------------------------------------------------------
const TouchButton menuBack = {8, 6, 60, 25};
const TouchButton seatButtons[maxTanks] = {{8, 56, 73, 40}, {85, 56, 73, 40}, {162, 56, 73, 40}, {239, 56, 73, 40}};
const TouchButton playButton = {8, 104, 228, 32};
const TouchButton levelButton = {240, 104, 72, 32};
const TouchButton consolesButton = {8, 142, 304, 32};
TouchButton shopButtons[shopRows];
const TouchButton doneButton = {220, 212, 96, 26};
const TouchButton nextButton = {48, 156, 106, 32};
const TouchButton leaveButton = {166, 156, 106, 32};
const TouchButton exitButton = {2, 2, 34, 20};
const TouchButton angleLeft = {2, 211, 30, 27}, angleRight = {70, 211, 30, 27};
const TouchButton powerDown = {104, 211, 30, 27}, powerUp = {170, 211, 30, 27};
const TouchButton weaponButton = {204, 211, 72, 27}, fireButton = {280, 211, 38, 27};

int itemPrice(int i) { return i == shieldItem ? shieldPrice : weapons[i].price; }

void saveShop(int p) {
  const Tank &t = tanks[p];
  shopState[p].money = t.money;
  memcpy(shopState[p].ammo, t.ammo, sizeof(t.ammo));
  shopState[p].shields = t.shields;
  readyMask |= 1 << p;
}

// A tank this console shops for is done: tell the others.
void sendReady(int p) {
  saveShop(p);
  const Tank &t = tanks[p];
  sendReliable("READY %d %d %d %d %d %d %d %d %d %d", p, t.money, t.ammo[0], t.ammo[1], t.ammo[2], t.ammo[3], t.ammo[4], t.ammo[5], t.ammo[6], t.shields);
}

void tryStartRound(uint32_t now) {
  if (stage == SHOP && localReady && readyMask == (1 << tankCount) - 1) startRound(now);
}

int nextHuman(int after) {
  for (int i = after + 1; i < tankCount; ++i) if (!cpu[i]) return i;
  return -1;
}

void enterShop(uint32_t now) {
  stage = SHOP;
  if (mode == NET) {
    shopPlayer = localPlayer;
    localReady = readyMask & (1 << localPlayer);
    // The host shops for the computer's tanks.
    if (NetLink::isHost)
      for (int i = 0; i < tankCount; ++i)
        if (cpu[i] && !(readyMask & (1 << i))) { cpuShop(tanks[i]); sendReady(i); }
    tryStartRound(now);
    return;
  }
  for (int i = 0; i < tankCount; ++i) if (cpu[i]) cpuShop(tanks[i]);
  shopPlayer = nextHuman(-1);
  if (shopPlayer < 0) startRound(now);  // Computer tanks only: straight to the fight.
}

void finishShop(uint32_t now) {
  if (mode == NET) {
    sendReady(localPlayer);
    localReady = true;
    tryStartRound(now);
    return;
  }
  shopPlayer = nextHuman(shopPlayer);
  if (shopPlayer < 0) startRound(now);
}

void buy(int i) {
  Tank &t = tanks[shopPlayer];
  if (i == 0 || t.money < itemPrice(i)) return;
  t.money -= itemPrice(i);
  if (i == shieldItem) ++t.shields;
  else t.ammo[i] = min(99, t.ammo[i] + weapons[i].pack);
  GameAudio::play(GameAudio::Feed);
}

void startMatch(uint32_t now) {
  for (auto &t : tanks) {
    memset(&t, 0, sizeof(t));
    t.money = startMoney;
  }
  roundNum = 0;
  readyMask = 0;
  localReady = netLost = false;
  pendingCount = 0;
  if (mode != NET) matchSeed = esp_random() | 1;
  enterShop(now);
}

// One console: the seats switched on become the tanks.
void startLocalMatch(uint32_t now) {
  mode = LOCAL;
  tankCount = 0;
  for (int s = 0; s < maxTanks; ++s)
    if (seats[s] != SEAT_OFF) { colorOf[tankCount] = s; cpu[tankCount] = seats[s] == SEAT_CPU; ++tankCount; }
  startMatch(now);
}

// Consoles: one tank each in joining order, then computer tanks up to the
// number of seats the host switched on.
void startNetMatch(uint32_t now) {
  mode = NET;
  localPlayer = NetLink::playerIndex;
  matchSeed = NetLink::seed;
  const int humans = NetLink::playerCount;
  level = constrain((int)NetLink::startInfo[1], 0, 2);
  tankCount = constrain(max(humans, (int)NetLink::startInfo[0]), 2, maxTanks);
  for (int i = 0; i < maxTanks; ++i) { colorOf[i] = i; cpu[i] = i >= humans; }
  startMatch(now);
}

// The host hands a departed console's tank to the computer.
void makeCpu(int p, uint32_t now) {
  if (p < 0 || p >= tankCount || cpu[p]) return;
  cpu[p] = true;
  if (!NetLink::isHost) return;
  sendReliable("CPU %d", p);
  if (stage == SHOP && !(readyMask & (1 << p))) { cpuShop(tanks[p]); sendReady(p); tryStartRound(now); }
  if (stage == PLAY && turn == p) beginAim(now);
}

// ---- Network messages -----------------------------------------------------------------------
void handleReliable(const char *payload, uint32_t now) {
  int p, a, b, c;
  if (sscanf(payload, "SHOT %d %d %d %d", &p, &a, &b, &c) == 4) {
    if (pendingCount < 4 && p >= 0 && p < tankCount) pendingShots[pendingCount++] = {p, a, b, c};
  } else if (!strncmp(payload, "READY", 5)) {
    int v[10];
    if (sscanf(payload + 5, "%d %d %d %d %d %d %d %d %d %d", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7], &v[8], &v[9]) == 10 &&
        v[0] >= 0 && v[0] < tankCount) {
      ShopState &s = shopState[v[0]];
      s.money = v[1];
      for (int i = 0; i < weaponCount; ++i) s.ammo[i] = v[2 + i];
      s.shields = v[9];
      readyMask |= 1 << v[0];
      tryStartRound(now);
    }
  } else if (sscanf(payload, "CPU %d", &p) == 1 && p >= 0 && p < tankCount) {
    cpu[p] = true;
  }
}

void pollNet(uint32_t now) {
  if (mode != NET || stage == LOBBY || stage == MENU) return;
  NetLink::poll(now);
  NetLink::Message m;
  while (NetLink::receive(m)) {
    char text[NetLink::maxPayload + 1];
    memcpy(text, m.data, m.len);
    text[m.len] = 0;
    int p, a, b, c;
    if (m.reliable) handleReliable(text, now);
    else if (sscanf(text, "AIM %d %d %d %d", &p, &a, &b, &c) == 4 && p >= 0 && p < tankCount) {
      Tank &t = tanks[p];
      if (stage == PLAY && !resolving && turn == p && !controls(p)) { t.angle = a; t.power = b; t.weapon = c; }
    }
  }
  if (NetLink::isHost) for (int p; (p = NetLink::dropped()) >= 0;) makeCpu(p, now);
  // Once the match is over, someone leaving is no news.
  if (NetLink::lost() && !netLost && stage != MATCH_OVER) { netLost = true; netLostText = NetLink::lostReason; }
}

// ---- Drawing -------------------------------------------------------------------------------------
void drawButton(const TouchButton &b, const char *label, uint16_t fill, bool enabled = true, uint8_t font = 2) {
  if (!enabled) fill = rgb(36,36,73);
  gameFrame.fillRoundRect(b.x, b.y, b.w, b.h, 7, fill);
  gameFrame.drawRoundRect(b.x, b.y, b.w, b.h, 7, enabled ? TFT_WHITE : rgb(73,73,109));
  gameFrame.setTextColor(enabled ? TFT_WHITE : rgb(109,109,146));
  gameFrame.drawCentreString(label, b.x + b.w / 2, b.y + b.h / 2 - (font == 1 ? 4 : 7), font);
}

void drawTank(const Tank &t, int i) {
  const int x = (int)t.x, y = (int)t.y;
  const uint16_t body = t.alive ? color(i) : rgb(73,73,73);
  if (t.alive) {
    const float a = t.angle * PI / 180;
    gameFrame.drawWideLine(x, y - 7, x + cosf(a) * 11, y - 7 - sinf(a) * 11, 3, rgb(182,182,170));
  }
  gameFrame.fillCircle(x, y - 6, 4, body);
  gameFrame.fillRoundRect(x - 8, y - 6, 17, 5, 2, body);
  gameFrame.fillRoundRect(x - 9, y - 2, 19, 3, 1, rgb(36,36,36));
  for (int k = -6; k <= 6; k += 4) gameFrame.drawPixel(x + k, y - 1, rgb(146,146,146));
  if (t.alive && t.shield > 0) gameFrame.drawCircle(x, y - 5, 14, rgb(0,219,255));
}

void drawField(uint32_t now) {
  bands(0, fieldTop, 320, groundBottom - fieldTop, rgb(36,0,85), rgb(219,73,85), 10);
  gameFrame.fillCircle(262, 70, 14, rgb(255,182,85));
  for (int x = 0; x < 320; ++x) {
    const int top = ground[x];
    if (top >= groundBottom) continue;
    gameFrame.drawFastVLine(x, top, groundBottom - top, ((top + x / 3) / 14) % 2 ? rgb(146,73,36) : rgb(109,73,36));
    gameFrame.drawFastVLine(x, top, min(3, groundBottom - top), rgb(73,182,36));
  }
  for (int i = 0; i < tankCount; ++i) drawTank(tanks[i], i);
  const Tank &t = tanks[turn];
  if (stage == PLAY && !resolving && t.alive) {
    // A bobbing arrow over whoever's turn it is.
    const int bob = (now / 150) % 2 * 2, ax = (int)t.x, ay = (int)t.y - 24 - bob;
    gameFrame.fillTriangle(ax - 4, ay, ax + 4, ay, ax, ay + 5, color(turn));
    // Aim guide for the player aiming on this console.
    if (isLocal(turn)) {
      const float a = t.angle * PI / 180;
      for (int d = 16; d < 16 + t.power; d += 6)
        gameFrame.drawPixel((int)(t.x + cosf(a) * d), (int)(t.y - 7 - sinf(a) * d), TFT_WHITE);
    }
  }
  for (const auto &s : shells) {
    if (!s.active) continue;
    if (s.y < fieldTop) {
      // Above the screen: an arrow marks where it will come down.
      gameFrame.fillTriangle((int)s.x, fieldTop + 1, (int)s.x - 3, fieldTop + 6, (int)s.x + 3, fieldTop + 6, weapons[s.weapon].color);
    } else gameFrame.fillCircle((int)s.x, (int)s.y, 2, weapons[s.weapon].color);
  }
  for (const auto &b : blasts) {
    if (b.t <= 0) continue;
    const int age = 36 - b.t, r = b.r * min(12, age + 4) / 12;
    if (b.dirt) { gameFrame.drawCircle(b.x, b.y, r, rgb(182,109,36)); continue; }
    gameFrame.fillCircle(b.x, b.y, r, age < 8 ? TFT_WHITE : age < 18 ? rgb(255,219,0) : rgb(255,73,0));
    if (age > 10) gameFrame.fillCircle(b.x, b.y, r * (age - 10) / 26, rgb(73,0,0));
  }
}

// Top bar: EXIT, then a slot per tank (name, rounds won, health), then wind.
void drawHud() {
  gameFrame.fillRect(0, 0, 320, fieldTop, rgb(0,0,36));
  drawButton(exitButton, "EXIT", rgb(146,0,85), true, 1);
  const int left = 40, w = (282 - left) / tankCount, barW = w - 6;
  for (int i = 0; i < tankCount; ++i) {
    const Tank &t = tanks[i];
    const int x = left + i * w;
    if (turn == i && stage == PLAY) gameFrame.fillRect(x, 0, w - 2, fieldTop, rgb(18,18,73));
    gameFrame.setTextColor(t.alive || stage != PLAY ? color(i) : rgb(109,109,109));
    gameFrame.drawString(name(i), x + 2, 2, 1);
    char text[8];
    snprintf(text, sizeof(text), "%d", t.wins);
    gameFrame.setTextColor(TFT_WHITE);
    gameFrame.drawRightString(text, x + w - 5, 2, 1);
    const char *tagText = cpu[i] ? "CPU" : mode == NET && i == localPlayer ? "YOU" : "";
    gameFrame.setTextColor(rgb(146,146,182));
    gameFrame.drawString(tagText, x + 2, 11, 1);
    gameFrame.fillRect(x + 2, 19, barW, 3, rgb(73,0,0));
    gameFrame.fillRect(x + 2, 19, barW * t.health / 100, 3, t.health > 30 ? rgb(0,219,0) : rgb(255,182,0));
    if (t.shield > 0) gameFrame.fillRect(x + 2, 22, barW * t.shield / shieldHp, 2, rgb(0,219,255));
  }
  // Wind: an arrow whose length shows its strength.
  gameFrame.setTextColor(TFT_WHITE);
  char text[12];
  snprintf(text, sizeof(text), "WIND %d", abs(wind));
  gameFrame.drawCentreString(wind ? text : "CALM", 301, 2, 1);
  if (wind) {
    const int len = wind * 3 / 2, tip = 301 + len;
    gameFrame.drawFastHLine(301 - (len > 0 ? 0 : -len), 15, abs(len), rgb(146,219,255));
    gameFrame.fillTriangle(tip, 15, tip - (wind > 0 ? 4 : -4), 12, tip - (wind > 0 ? 4 : -4), 18, rgb(146,219,255));
  }
}

int selection = 0;  // Physical buttons: 0 angle, 1 power, 2 weapon, 3 exit.
bool buttonFocus = false;

void drawControls(uint32_t now) {
  gameFrame.fillRect(0, groundBottom, 320, 240 - groundBottom, rgb(0,0,36));
  const Tank &t = tanks[turn];
  const bool mine = stage == PLAY && !resolving && isLocal(turn) && t.alive;
  if (!mine) {
    gameFrame.setTextColor(color(turn));
    char text[40];
    if (resolving) snprintf(text, sizeof(text), "BOOM!");
    else snprintf(text, sizeof(text), cpu[turn] ? "%s (CPU) IS AIMING..." : "%s IS AIMING...", name(turn));
    gameFrame.drawCentreString(text, 160, 218, 2);
    return;
  }
  drawButton(angleLeft, "<", rgb(36,73,146));
  drawButton(angleRight, ">", rgb(36,73,146));
  drawButton(powerDown, "-", rgb(36,73,146));
  drawButton(powerUp, "+", rgb(36,73,146));
  char value[8];
  gameFrame.setTextColor(rgb(182,182,219));
  gameFrame.drawCentreString("ANGLE", 51, 211, 1);
  gameFrame.drawCentreString("POWER", 152, 211, 1);
  gameFrame.setTextColor(TFT_WHITE);
  snprintf(value, sizeof(value), "%d", t.angle);
  gameFrame.drawCentreString(value, 51, 221, 2);
  snprintf(value, sizeof(value), "%d", t.power);
  gameFrame.drawCentreString(value, 152, 221, 2);
  gameFrame.fillRoundRect(weaponButton.x, weaponButton.y, weaponButton.w, weaponButton.h, 7, rgb(73,36,109));
  gameFrame.drawRoundRect(weaponButton.x, weaponButton.y, weaponButton.w, weaponButton.h, 7, color(turn));
  gameFrame.setTextColor(weapons[t.weapon].color);
  gameFrame.drawCentreString(weapons[t.weapon].name, 240, 214, 1);
  gameFrame.setTextColor(TFT_WHITE);
  if (t.weapon) snprintf(value, sizeof(value), "x%d", t.ammo[t.weapon]);
  else snprintf(value, sizeof(value), "ALWAYS");
  gameFrame.drawCentreString(value, 240, 225, 1);
  drawButton(fireButton, "FIRE", rgb(219,36,0));
  if (buttonFocus) {
    const int x0[4] = {1, 103, 203, exitButton.x - 1}, x1[4] = {101, 201, 277, exitButton.x + exitButton.w + 1};
    const int y0 = selection == 3 ? 1 : 209, y1 = selection == 3 ? 23 : 239;
    gameFrame.drawRect(x0[selection], y0, x1[selection] - x0[selection], y1 - y0, COLOR_GOLD);
  }
}

int seatsOn() {
  int n = 0;
  for (Seat s : seats) n += s != SEAT_OFF;
  return n;
}

void drawMenu(uint32_t now) {
  bands(0, 0, 320, 240, rgb(36,0,85), rgb(219,73,85), 10);
  drawBackButton(menuBack);
  gameFrame.setFreeFont(FSSBO12);
  drawTitle("TANK TUMBLE", 12, rgb(255,219,0), rgb(146,36,0));
  gameFrame.setFreeFont(NULL);
  gameFrame.setTextColor(rgb(255,219,170));
  gameFrame.drawCentreString("TANKS - TAP TO CHANGE", 160, 44, 1);
  for (int i = 0; i < maxTanks; ++i) {
    const TouchButton &b = seatButtons[i];
    const bool on = seats[i] != SEAT_OFF;
    gameFrame.fillRoundRect(b.x, b.y, b.w, b.h, 7, on ? rgb(0,0,54) : rgb(36,36,54));
    gameFrame.drawRoundRect(b.x, b.y, b.w, b.h, 7, on ? tankColors[i] : rgb(73,73,109));
    gameFrame.fillCircle(b.x + 10, b.y + 11, 4, on ? tankColors[i] : rgb(73,73,73));
    gameFrame.setTextColor(on ? tankColors[i] : rgb(109,109,146));
    gameFrame.drawString(playerNames[i], b.x + 18, b.y + 4, 2);
    gameFrame.setTextColor(on ? TFT_WHITE : rgb(109,109,146));
    gameFrame.drawCentreString(seatNames[seats[i]], b.x + b.w / 2, b.y + 25, 1);
  }
  char label[32];
  snprintf(label, sizeof(label), "PLAY %d TANKS ON 1 CONSOLE", seatsOn());
  drawButton(playButton, label, rgb(0,109,170));
  drawButton(levelButton, levelNames[level], level == 0 ? rgb(0,146,85) : level == 1 ? rgb(219,109,0) : rgb(182,0,0));
  drawButton(consolesButton, "PLAY ON 2-4 CONSOLES", rgb(146,36,170));
  gameFrame.setTextColor(rgb(255,219,170));
  gameFrame.drawCentreString("THE COLORED BUTTON SETS HOW GOOD THE CPU IS", 160, 180, 1);
  gameFrame.drawCentreString("CONSOLES: ONE TANK EACH. EXTRA TANKS ARE CPU", 160, 194, 1);
  gameFrame.drawCentreString("NEARBY - NO ROUTER NEEDED", 160, 208, 1);
  UiNavigation::draw();
}

void drawShop() {
  bands(0, 0, 320, 240, rgb(36,0,36), rgb(0,0,36), 6);
  const Tank &t = tanks[shopPlayer];
  char title[40];
  snprintf(title, sizeof(title), "%s'S SHOP - ROUND %d", name(shopPlayer), roundNum + 1);
  gameFrame.setTextColor(color(shopPlayer));
  gameFrame.drawString(title, 6, 6, 2);
  snprintf(title, sizeof(title), "$%d", t.money);
  gameFrame.setTextColor(rgb(255,219,0));
  gameFrame.drawRightString(title, 314, 6, 2);
  for (int i = 0; i < shopRows; ++i) {
    TouchButton &b = shopButtons[i];
    b = {4, (int16_t)(26 + i * 23), 312, 21};
    const bool canBuy = i && t.money >= itemPrice(i);
    gameFrame.fillRoundRect(b.x, b.y, b.w, b.h, 5, canBuy ? rgb(36,36,109) : rgb(36,36,54));
    const uint16_t c = i == shieldItem ? rgb(0,219,255) : weapons[i].color;
    gameFrame.fillCircle(b.x + 10, b.y + 10, 4, c);
    gameFrame.setTextColor(canBuy || !i ? TFT_WHITE : rgb(146,146,146));
    gameFrame.drawString(i == shieldItem ? "SHIELD" : weapons[i].name, b.x + 20, b.y + 3, 2);
    gameFrame.setTextColor(rgb(182,182,219));
    gameFrame.drawString(i == shieldItem ? "blocks 60 damage" : weapons[i].info, b.x + 108, b.y + 7, 1);
    char right[16];
    if (!i) snprintf(right, sizeof(right), "FREE");
    else if (i == shieldItem) snprintf(right, sizeof(right), "$%d", shieldPrice);
    else snprintf(right, sizeof(right), "$%d x%d", weapons[i].price, weapons[i].pack);
    gameFrame.setTextColor(canBuy ? rgb(255,219,0) : rgb(146,146,146));
    gameFrame.drawRightString(right, b.x + 270, b.y + 3, 2);
    snprintf(right, sizeof(right), "%d", i == shieldItem ? t.shields : i ? t.ammo[i] : 0);
    gameFrame.setTextColor(TFT_WHITE);
    if (i) gameFrame.drawRightString(right, b.x + 306, b.y + 3, 2);
  }
  gameFrame.setTextColor(rgb(182,182,219));
  if (localReady) {
    // Who the round is waiting for.
    char line[48] = "WAITING FOR";
    for (int i = 0; i < tankCount; ++i)
      if (!(readyMask & (1 << i))) { strncat(line, " ", sizeof(line) - strlen(line) - 1); strncat(line, name(i), sizeof(line) - strlen(line) - 1); }
    gameFrame.drawString(line, 6, 220, 1);
  } else gameFrame.drawString("TAP AN ITEM TO BUY IT", 6, 220, 1);
  drawButton(doneButton, localReady ? "WAITING" : "DONE", rgb(0,146,0), !localReady);
  UiNavigation::draw();
}

void drawResult() {
  GameGfx::darkenRect(0, fieldTop, 320, groundBottom - fieldTop);
  gameFrame.fillRoundRect(26, 56, 268, 140, 12, rgb(0,0,36));
  const uint16_t c = roundWinner >= 0 ? color(roundWinner) : TFT_WHITE;
  gameFrame.drawRoundRect(26, 56, 268, 140, 12, c);
  char line[40];
  const int champ = matchWinner();
  if (stage == MATCH_OVER) snprintf(line, sizeof(line), "%s WINS THE MATCH!", name(champ));
  else if (roundWinner < 0) snprintf(line, sizeof(line), "NO TANKS LEFT!");
  else snprintf(line, sizeof(line), "%s WINS ROUND %d!", name(roundWinner), roundNum);
  gameFrame.setTextColor(stage == MATCH_OVER ? color(champ) : c);
  gameFrame.drawCentreString(line, 160, 68, 4);
  // Rounds won so far, one column per tank.
  const int colW = 248 / tankCount;
  for (int i = 0; i < tankCount; ++i) {
    snprintf(line, sizeof(line), "%s %d", name(i), tanks[i].wins);
    gameFrame.setTextColor(color(i));
    gameFrame.drawCentreString(line, 36 + colW * i + colW / 2, 104, 2);
  }
  gameFrame.setTextColor(rgb(182,182,219));
  gameFrame.drawCentreString("FIRST TO 3 ROUNDS WINS", 160, 132, 1);
  const bool again = stage == ROUND_OVER || mode != NET;
  if (again) drawButton(nextButton, stage == MATCH_OVER ? "PLAY AGAIN" : "TO THE SHOP", rgb(0,146,0));
  drawButton(leaveButton, "MENU", COLOR_PURPLE);
}

void render(uint32_t now = millis()) {
  lastFrame = now;
  if (stage == MENU) drawMenu(now);
  else if (stage == LOBBY) { NetLink::drawLobby("TANK TUMBLE", now); UiNavigation::draw(); }
  else if (stage == SHOP) drawShop();
  else {
    drawField(now);
    drawHud();
    drawControls(now);
    if (stage == ROUND_OVER || stage == MATCH_OVER) drawResult();
  }
  if (netLost && stage >= SHOP) {
    gameFrame.fillRoundRect(40, 80, 240, 90, 12, rgb(36,0,0));
    gameFrame.drawRoundRect(40, 80, 240, 90, 12, COLOR_PINK);
    gameFrame.setTextColor(COLOR_PINK);
    gameFrame.drawCentreString(netLostText, 160, 96, 2);
    drawButton(leaveButton, "MENU", COLOR_PURPLE);
  }
  if (stage >= PLAY) UiNavigation::draw();
  gameFrame.pushSprite(0, 0);
}

// ---- Input ------------------------------------------------------------------------------------------
int navItems(const TouchButton **items) {
  int n = 0;
  if (netLost && stage >= SHOP) { items[n++] = &leaveButton; return n; }
  switch (stage) {
    case MENU:
      for (int i = 0; i < maxTanks; ++i) items[n++] = &seatButtons[i];
      items[n++] = &playButton; items[n++] = &levelButton; items[n++] = &consolesButton;
      return n;
    case LOBBY: return NetLink::navItems(items);
    case SHOP:
      for (int i = 1; i < shopRows; ++i) items[n++] = &shopButtons[i];
      items[n++] = &doneButton;
      return n;
    case ROUND_OVER: items[n++] = &nextButton; items[n++] = &leaveButton; return n;
    case MATCH_OVER:
      if (mode != NET) items[n++] = &nextButton;
      items[n++] = &leaveButton;
      return n;
    default: return 0;
  }
}
const TouchButton *backButton() {
  if (stage == MENU) return &menuBack;
  if (stage == LOBBY) return NetLink::back();
  if (stage == PLAY && !netLost) return nullptr;  // P3 picks what to adjust.
  return &leaveButton;
}

void leaveToMenu() {
  closeNet();
  stage = MENU;
  netLost = false;
  GameAudio::play(GameAudio::Click);
}

// Hold-to-repeat for the aim buttons, by touch or by P0/P1.
uint32_t holdStart = 0, lastRepeat = 0;
bool repeatTick(bool held, bool justPressed, uint32_t now) {
  if (!held) { holdStart = 0; return false; }
  if (justPressed || !holdStart) { holdStart = lastRepeat = now; return true; }
  const uint32_t gap = now - holdStart > 1500 ? 20 : 60;
  if (now - holdStart > 300 && now - lastRepeat >= gap) { lastRepeat = now; return true; }
  return false;
}

void nextWeapon(Tank &t) {
  for (int k = 1; k <= weaponCount; ++k) {
    const int w = (t.weapon + k) % weaponCount;
    if (!w || t.ammo[w]) { t.weapon = w; return; }
  }
}

// Fires the turn's tank from this console, telling the others.
void fireHere(int angle, int power, int weapon) {
  if (mode == NET) sendReliable("SHOT %d %d %d %d", turn, angle, power, weapon);
  fire(turn, angle, power, weapon);
}

bool touchWasDown = false;

void updateAim(uint32_t now, bool touching, bool tapped, uint16_t x, uint16_t y, uint8_t held, uint8_t pressed) {
  Tank &t = tanks[turn];
  if (pressed & 8) { selection = (selection + 1) % 4; buttonFocus = true; }
  if (pressed & 7) buttonFocus = true;
  const bool tapNew = touching && !touchWasDown;
  touchWasDown = touching;
  if (tapped) buttonFocus = false;
  // Which aim control is held: 1 angle left, 2 angle right, 3 power down, 4 power up.
  static int lastControl = 0;
  int control = 0;
  if (touching) {
    control = angleLeft.contains(x, y) ? 1 : angleRight.contains(x, y) ? 2 : powerDown.contains(x, y) ? 3 : powerUp.contains(x, y) ? 4 : 0;
  } else if ((held & 3) && selection < 2) {
    control = selection == 0 ? ((held & 1) ? 1 : 2) : ((held & 1) ? 3 : 4);
  }
  const bool fresh = control != lastControl || (touching ? tapNew : (pressed & 3) != 0);
  lastControl = control;
  if (repeatTick(control != 0, fresh, now)) {
    if (control == 1) t.angle = min(180, t.angle + 1);
    else if (control == 2) t.angle = max(0, t.angle - 1);
    else if (control == 3) t.power = max(5, t.power - 1);
    else t.power = min(100, t.power + 1);
  }
  if (selection == 2 && (pressed & 3)) nextWeapon(t);
  if (tapped && weaponButton.contains(x, y)) { nextWeapon(t); GameAudio::play(GameAudio::Click); }
  // Dragging on the sky aims from the tank toward the finger.
  if (touching && y > fieldTop && y < groundBottom) {
    const float dx = x - t.x, dy = (t.y - 7) - y;
    if (dx * dx + dy * dy > 100) {
      t.angle = constrain((int)(atan2f(dy, dx) * 180 / PI + 0.5f), 0, 180);
      t.power = constrain((int)(sqrtf(dx * dx + dy * dy) * 100 / 160), 5, 100);
    }
  }
  if ((tapped && fireButton.contains(x, y)) || ((pressed & 4) && selection != 3)) { fireHere(t.angle, t.power, t.weapon); return; }
  if ((pressed & 4) && selection == 3) { leaveToMenu(); return; }
}

// The computer swings its barrel to the planned aim, then fires.
void updateCpu(uint32_t now) {
  Tank &t = tanks[turn];
  if ((int32_t)(now - cpuReadyAt) < 0) return;
  if (!cpuPlanned) { cpuPlan(turn); return; }
  if (t.angle != cpuAngle) t.angle += t.angle < cpuAngle ? 1 : -1;
  else if (t.power != cpuPower) t.power += t.power < cpuPower ? 1 : -1;
  else fireHere(t.angle, t.power, t.weapon);
}

// Lets the other consoles watch this console's barrel move.
void sendAim(uint32_t now) {
  const Tank &t = tanks[turn];
  if (now - lastAimSent < 150 || (t.angle == sentAngle && t.power == sentPower && t.weapon == sentWeapon)) return;
  lastAimSent = now; sentAngle = t.angle; sentPower = t.power; sentWeapon = t.weapon;
  char text[40];
  snprintf(text, sizeof(text), "AIM %d %d %d %d", turn, t.angle, t.power, t.weapon);
  NetLink::sendFast(text, strlen(text) + 1);
}

void update(uint32_t now, bool touching, bool tapped, uint16_t x, uint16_t y, uint8_t held, uint8_t pressed) {
  pollNet(now);
  if (netLost && stage >= SHOP) {
    if (tapped && leaveButton.contains(x, y)) leaveToMenu();
    if (tapped || now - lastFrame >= 100) render(now);
    return;
  }
  if (stage >= PLAY && tapped && exitButton.contains(x, y)) { leaveToMenu(); render(now); return; }
  switch (stage) {
    case MENU:
      if (!tapped) break;
      if (menuBack.contains(x, y)) { drawGameList(); return; }
      for (int i = 0; i < maxTanks; ++i)
        if (seatButtons[i].contains(x, y)) {
          // PLAYER -> CPU -> OFF, keeping at least 2 tanks.
          Seat next = (Seat)((seats[i] + 1) % 3);
          if (next == SEAT_OFF && seatsOn() <= 2) next = SEAT_PLAYER;
          seats[i] = next;
          GameAudio::play(GameAudio::Click);
        }
      if (playButton.contains(x, y)) { startLocalMatch(now); GameAudio::play(GameAudio::Click); }
      else if (levelButton.contains(x, y)) { level = (level + 1) % 3; GameAudio::play(GameAudio::Click); }
      else if (consolesButton.contains(x, y)) {
        const uint8_t setup[2] = {(uint8_t)seatsOn(), (uint8_t)level};
        NetLink::beginGroup("TT3", maxTanks, setup, 2);
        stage = LOBBY;
        GameAudio::play(GameAudio::Click);
      }
      break;
    case LOBBY:
      switch (NetLink::lobbyUpdate(now, tapped, x, y)) {
        case NetLink::CANCELLED: stage = MENU; break;
        case NetLink::JOINED: startNetMatch(now); break;
        default: break;
      }
      break;
    case SHOP:
      tryStartRound(now);
      if (stage != SHOP || !tapped || localReady) break;
      if (doneButton.contains(x, y)) { GameAudio::play(GameAudio::Click); finishShop(now); break; }
      for (int i = 1; i < shopRows; ++i) if (shopButtons[i].contains(x, y)) buy(i);
      break;
    case PLAY: {
      // Advance the simulation in fixed steps, whatever the frame rate.
      if (resolving) {
        int steps = 0;
        while ((int32_t)(now - simClock) >= 0 && steps < 24) { simStep(); simClock += 8; ++steps; }
        if (settled()) endTurn(now);
        break;
      }
      simClock = now;
      Tank &t = tanks[turn];
      if (!t.alive) { endTurn(now); break; }
      // Shots from other consoles, in the order they were fired.
      while (pendingCount && !tanks[pendingShots[0].p].alive) {
        for (int i = 1; i < pendingCount; ++i) pendingShots[i - 1] = pendingShots[i];
        --pendingCount;
      }
      if (pendingCount && pendingShots[0].p == turn) {
        const PendingShot s = pendingShots[0];
        for (int i = 1; i < pendingCount; ++i) pendingShots[i - 1] = pendingShots[i];
        --pendingCount;
        fire(turn, s.angle, s.power, s.weapon);
        break;
      }
      if (runsCpu(turn)) updateCpu(now);
      else if (isLocal(turn)) updateAim(now, touching, tapped, x, y, held, pressed);
      if (mode == NET && stage == PLAY && !resolving && controls(turn)) sendAim(now);
      break;
    }
    case ROUND_OVER:
    case MATCH_OVER:
      if (tapped && leaveButton.contains(x, y)) { leaveToMenu(); break; }
      if (tapped && nextButton.contains(x, y) && (stage == ROUND_OVER || mode != NET)) {
        if (stage == MATCH_OVER) startMatch(now);
        else enterShop(now);
        GameAudio::play(GameAudio::Click);
      }
      break;
  }
  if (tapped || now - lastFrame >= 33) render(now);
}

void pause(uint32_t pausedFor) { simClock += pausedFor; cpuReadyAt += pausedFor; }
} // namespace TankTumble

void beginTankTumble() {
  GameAudio::stop();
  GameAudio::play(GameAudio::Click);
  gameState = TANK_TUMBLE;
  // A one-console match in progress resumes; network games end on exit.
  if (TankTumble::stage == TankTumble::LOBBY || TankTumble::mode == TankTumble::NET) {
    NetLink::close();
    TankTumble::stage = TankTumble::MENU;
  }
  TankTumble::simClock = millis();
  TankTumble::render();
}
