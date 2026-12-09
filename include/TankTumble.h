#pragma once
#include <WiFi.h>
#include <WiFiUdp.h>
#include <stdarg.h>
// Tank Tumble: two tanks on rolling hills take turns lobbing shells. Set the
// barrel's angle and the shot's power, mind the wind, and blow the other tank
// (and the hills) apart. Between rounds each player spends prize money in a
// shop of special shells. First to win 3 rounds wins the match.
//
// Modes: two players taking turns on one console, against the computer, or
// two consoles on the same Wi-Fi network (one hosts, the other joins).
// Networked consoles run the same simulation in fixed steps from a shared
// seed, so only the shots and shop picks travel over the network.
//
// Buttons while aiming: P3 picks ANGLE / POWER / WEAPON / EXIT, P0/P1 change
// it (hold to go faster), P2 fires. Or drag on the sky to aim and tap FIRE.
namespace TankTumble {
using GameGfx::rgb;

enum Stage { MENU, HOST_LOBBY, JOIN_LOBBY, SHOP, PLAY, ROUND_OVER, MATCH_OVER };
enum Mode { LOCAL, VS_CPU, NET };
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
constexpr float dt = 1.0f / 120, gravity = 160, speedPerPower = 3.0f, windPush = 4.0f;
constexpr uint16_t port = 4210;
const char *const playerNames[2] = {"RED", "BLUE"};
const uint16_t tankColors[2] = {rgb(219,36,0), rgb(0,109,255)};
const char *const levelNames[3] = {"EASY", "MEDIUM", "HARD"};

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
Tank tanks[2];
uint8_t ground[320];
Shell shells[8];
Blast blasts[8];
int wind = 0, turn = 0, roundNum = 0, roundWinner = -1, localPlayer = 0, shopPlayer = 0;
int flightSteps = 0, simSteps = 0;
bool resolving = false;
uint32_t matchSeed = 1, rngState = 1, lastFrame = 0, simClock = 0;

// ---- Shared random numbers -------------------------------------------------------------
// Both networked consoles draw the same numbers from the same seed.
uint32_t rng() { rngState ^= rngState << 13; rngState ^= rngState >> 17; rngState ^= rngState << 5; return rngState; }
int rngRange(int lo, int hi) { return lo + (int)(rng() % (uint32_t)(hi - lo + 1)); }

// ---- Network ------------------------------------------------------------------------------
WiFiUDP udp;
bool udpOpen = false, joining = false, remoteReady = false, localReady = false, netLost = false;
IPAddress peer, joinTarget;
const char *netLostText = "";
uint32_t lastBeacon = 0, lastHeard = 0, lastPing = 0, lastJoin = 0, lastAimSent = 0;
struct Found { IPAddress ip; char name[24]; uint32_t seen; };
Found found[4];
int foundCount = 0;
// Reliable messages go out one at a time, in order, until acknowledged.
struct Outgoing { int seq; char text[80]; };
Outgoing outbox[6];
int outCount = 0, outSeq = 0, inSeq = 0;
uint32_t outSentAt = 0;
struct RemoteShop { int money; uint8_t ammo[weaponCount], shields; } remoteShop;
bool remoteShot = false;
int remoteAngle = 0, remotePower = 0, remoteWeapon = 0, sentAngle = -1, sentPower = -1, sentWeapon = -1;
TouchButton foundButtons[4];

void sendRaw(const IPAddress &to, const char *text) {
  udp.beginPacket(to, port);
  udp.write((const uint8_t *)text, strlen(text));
  udp.endPacket();
}

void sendReliable(const char *format, ...) {
  if (outCount >= 6) return;
  Outgoing &o = outbox[outCount++];
  o.seq = ++outSeq;
  char payload[64];
  va_list args;
  va_start(args, format);
  vsnprintf(payload, sizeof(payload), format, args);
  va_end(args);
  snprintf(o.text, sizeof(o.text), "TT1 R %d %s", o.seq, payload);
  if (outCount == 1) { sendRaw(peer, o.text); outSentAt = millis(); }
}

bool openUdp() {
  if (WiFi.status() != WL_CONNECTED) return false;
  if (!udpOpen) udpOpen = udp.begin(port);
  return udpOpen;
}

void closeNet() {
  if (udpOpen && mode == NET && stage != HOST_LOBBY && stage != JOIN_LOBBY)
    for (int i = 0; i < 3; ++i) sendRaw(peer, "TT1 BYE");
  if (udpOpen) udp.stop();
  udpOpen = false;
  outCount = 0;
  joining = false;
}

void deviceName(char *out, size_t size) {
  uint8_t mac[6];
  WiFi.macAddress(mac);
  snprintf(out, size, "CONSOLE-%02X%02X", mac[4], mac[5]);
}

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
  for (int i = 0; i < 2; ++i) {
    const float dx = tanks[i].x - x, dy = tanks[i].y - 4 - y, d = sqrtf(dx * dx + dy * dy), reach = w.radius + 8.0f;
    if (d < reach) hurt(i, (int)(w.damage * (1 - d / reach) + 0.5f), owner);
  }
}

void fire(int who, int angle, int power, int weapon) {
  Tank &t = tanks[who];
  if (weapon && t.ammo[weapon]) --t.ammo[weapon];
  else if (weapon && (mode != NET || who == localPlayer)) weapon = 0;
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
    for (auto &t : tanks) if (t.alive && t.y > restY(t.x)) t.y = restY(t.x);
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

// One fixed simulation step; identical on both networked consoles.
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
    for (auto &t : tanks)
      if (t.alive && fabsf(s.x - t.x) <= 8 && s.y >= t.y - 9 && s.y <= t.y + 1) hitTank = true;
    if (hitTank) { s.active = false; explode(s.x, s.y, s.weapon, s.owner); GameAudio::play(GameAudio::Crash); continue; }
    if (s.y >= ground[(int)s.x]) landShell(s);
  }
  for (auto &b : blasts) if (b.t > 0) --b.t;
  for (int i = 0; i < 2; ++i) {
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
  for (auto &t : tanks) if (t.falling) return false;
  return true;
}

// ---- Rounds -----------------------------------------------------------------------------------
bool isCpu(int who) { return mode == VS_CPU && who == 1; }
bool isLocal(int who) { return mode == LOCAL || (mode == VS_CPU && who == 0) || (mode == NET && who == localPlayer); }

uint32_t cpuReadyAt = 0;
int cpuAngle = 0, cpuPower = 0;
bool cpuPlanned = false;
int cpuShots = 0;  // Shots this round, for zeroing in.

void beginAim(uint32_t now) {
  cpuPlanned = false;
  cpuReadyAt = now + 700;
  // A shot from the other console may already be waiting: it is kept.
}

void startRound(uint32_t now) {
  ++roundNum;
  rngState = matchSeed ^ (roundNum * 2654435761u);
  if (!rngState) rngState = 1;
  makeTerrain();
  placeTank(tanks[0], rngRange(24, 90));
  placeTank(tanks[1], rngRange(230, 296));
  wind = rngRange(-8, 8);
  turn = (roundNum - 1) % 2;
  if (mode == NET) {
    Tank &r = tanks[1 - localPlayer];
    r.money = remoteShop.money;
    memcpy(r.ammo, remoteShop.ammo, sizeof(r.ammo));
    r.shields = remoteShop.shields;
  }
  for (int i = 0; i < 2; ++i) {
    Tank &t = tanks[i];
    t.health = 100; t.alive = true; t.falling = false;
    t.angle = i ? 135 : 45; t.power = 55; t.weapon = 0;
    t.shield = 0;
    if (t.shields) { --t.shields; t.shield = shieldHp; }
  }
  for (auto &s : shells) s.active = false;
  for (auto &b : blasts) b.t = 0;
  resolving = false;
  remoteReady = localReady = false;
  cpuShots = 0;
  stage = PLAY;
  simClock = now;
  GameAudio::play(GameAudio::Start);
  beginAim(now);
}

void endTurn(uint32_t now) {
  resolving = false;
  const int alive = tanks[0].alive + tanks[1].alive;
  if (alive < 2) {
    roundWinner = alive ? (tanks[0].alive ? 0 : 1) : -1;
    for (auto &t : tanks) t.money += 60;
    if (roundWinner >= 0) { ++tanks[roundWinner].wins; tanks[roundWinner].money += 150; }
    stage = tanks[0].wins >= roundsToWin || tanks[1].wins >= roundsToWin ? MATCH_OVER : ROUND_OVER;
    const bool iWon = roundWinner >= 0 && isLocal(roundWinner);
    GameAudio::play(roundWinner < 0 || mode == LOCAL || iWon ? GameAudio::Win : GameAudio::Lose);
    return;
  }
  turn = 1 - turn;
  wind = constrain(wind + rngRange(-2, 2), -10, 10);
  beginAim(now);
}

// ---- Computer player ---------------------------------------------------------------------------
// Flies a test shell without touching the world; returns how far from the
// target it lands, with a penalty for landing near itself.
float tryShot(int who, int angle, int power) {
  const Tank &me = tanks[who], &them = tanks[1 - who];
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

void cpuPlan() {
  const Tank &me = tanks[1];
  float best = 1e9f;
  for (int angle = 10; angle <= 170; angle += 3)
    for (int power = 20; power <= 100; power += 3) {
      const float miss = tryShot(1, angle, power);
      if (miss < best) { best = miss; cpuAngle = angle; cpuPower = power; }
    }
  // Fine-tune around the best coarse shot.
  const int coarseAngle = cpuAngle, coarsePower = cpuPower;
  for (int angle = coarseAngle - 2; angle <= coarseAngle + 2; ++angle)
    for (int power = coarsePower - 2; power <= coarsePower + 2; ++power) {
      if (angle < 0 || angle > 180 || power < 5 || power > 100) continue;
      const float miss = tryShot(1, angle, power);
      if (miss < best) { best = miss; cpuAngle = angle; cpuPower = power; }
    }
  // Aim wobbles by level and settles a little with every shot, like a
  // player correcting after each miss.
  const float settle = max(0.3f, 1.0f - 0.2f * cpuShots++);
  const int angleError = (int)((level == 0 ? 8 : level == 1 ? 4 : 1) * settle + 0.5f);
  const int powerError = (int)((level == 0 ? 10 : level == 1 ? 5 : 1) * settle + 0.5f);
  cpuAngle = constrain(cpuAngle + (int)random(-angleError, angleError + 1), 0, 180);
  cpuPower = constrain(cpuPower + (int)random(-powerError, powerError + 1), 5, 100);
  // Pick a shell: the harder levels use their strongest one.
  int weapon = 0;
  const int order[] = {1, 6, 2, 3, 4};
  if (level == 0) { for (int tries = 0; tries < 6 && !weapon; ++tries) { const int w = random(1, weaponCount); if (me.ammo[w] && w != 5) weapon = w; } }
  else for (int w : order) if (me.ammo[w]) { weapon = w; break; }
  tanks[1].weapon = weapon;
  cpuPlanned = true;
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
const TouchButton localButton = {40, 44, 240, 32};
const TouchButton cpuButton = {40, 82, 170, 32};
const TouchButton levelButton = {214, 82, 66, 32};
const TouchButton hostButton = {40, 120, 240, 32};
const TouchButton joinButton = {40, 158, 240, 32};
const TouchButton cancelButton = {100, 200, 120, 30};
TouchButton shopButtons[shopRows];
const TouchButton doneButton = {220, 212, 96, 26};
const TouchButton nextButton = {48, 152, 106, 32};
const TouchButton leaveButton = {166, 152, 106, 32};
const TouchButton exitButton = {104, 2, 40, 20};
const TouchButton angleLeft = {2, 211, 30, 27}, angleRight = {70, 211, 30, 27};
const TouchButton powerDown = {104, 211, 30, 27}, powerUp = {170, 211, 30, 27};
const TouchButton weaponButton = {204, 211, 72, 27}, fireButton = {280, 211, 38, 27};

int itemPrice(int i) { return i == shieldItem ? shieldPrice : weapons[i].price; }

void enterShop(uint32_t now) {
  stage = SHOP;
  if (mode == NET) shopPlayer = localPlayer;
  else {
    shopPlayer = 0;
    if (mode == VS_CPU) cpuShop(tanks[1]);
  }
}

void finishShop(uint32_t now) {
  if (mode == NET) {
    const Tank &t = tanks[localPlayer];
    sendReliable("READY %d %d %d %d %d %d %d %d %d", t.money, t.ammo[0], t.ammo[1], t.ammo[2], t.ammo[3], t.ammo[4], t.ammo[5], t.ammo[6], t.shields);
    localReady = true;
    if (remoteReady) startRound(now);
  } else if (mode == LOCAL && shopPlayer == 0) shopPlayer = 1;
  else startRound(now);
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
  outCount = 0; outSeq = 0; inSeq = 0;
  remoteReady = localReady = netLost = remoteShot = false;
  remoteShop = {startMoney, {0}, 0};
  lastHeard = now;
  if (mode != NET) matchSeed = esp_random() | 1;
  enterShop(now);
}

// ---- Network messages -----------------------------------------------------------------------
void handleReliable(const char *payload, uint32_t now) {
  int a, b, c;
  if (sscanf(payload, "SHOT %d %d %d", &a, &b, &c) == 3) {
    remoteShot = true; remoteAngle = a; remotePower = b; remoteWeapon = c;
  } else if (!strncmp(payload, "READY", 5)) {
    int v[9];
    if (sscanf(payload + 5, "%d %d %d %d %d %d %d %d %d", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7], &v[8]) == 9) {
      remoteShop.money = v[0];
      for (int i = 0; i < weaponCount; ++i) remoteShop.ammo[i] = v[1 + i];
      remoteShop.shields = v[8];
      remoteReady = true;
      if (localReady && stage == SHOP) startRound(now);
    }
  }
}

void pollNet(uint32_t now) {
  if (!udpOpen) return;
  char buf[128];
  for (int guard = 0; guard < 8; ++guard) {
    const int size = udp.parsePacket();
    if (size <= 0) break;
    const int n = udp.read(buf, sizeof(buf) - 1);
    buf[max(0, n)] = 0;
    const IPAddress from = udp.remoteIP();
    if (strncmp(buf, "TT1 ", 4)) continue;
    const char *msg = buf + 4;
    if (!strncmp(msg, "HOST ", 5)) {
      if (stage != JOIN_LOBBY || from == WiFi.localIP()) continue;
      int slot = -1;
      for (int i = 0; i < foundCount; ++i) if (found[i].ip == from) slot = i;
      if (slot < 0 && foundCount < 4) slot = foundCount++;
      if (slot >= 0) {
        found[slot].ip = from; found[slot].seen = now;
        strncpy(found[slot].name, msg + 5, sizeof(found[slot].name) - 1);
        found[slot].name[sizeof(found[slot].name) - 1] = 0;
      }
      continue;
    }
    if (!strcmp(msg, "JOIN")) {
      if (stage == HOST_LOBBY) {
        peer = from; mode = NET; localPlayer = 0;
        matchSeed = esp_random() | 1;
        startMatch(now);
      }
      if (mode == NET && from == peer) {
        char reply[32];
        snprintf(reply, sizeof(reply), "TT1 WELCOME %lu", (unsigned long)matchSeed);
        sendRaw(peer, reply);
      }
      continue;
    }
    unsigned long seed;
    if (sscanf(msg, "WELCOME %lu", &seed) == 1) {
      if (stage == JOIN_LOBBY && joining && from == joinTarget) {
        peer = from; mode = NET; localPlayer = 1; matchSeed = seed;
        GameAudio::play(GameAudio::Start);
        startMatch(now);
      }
      continue;
    }
    if (mode != NET || from != peer) continue;
    lastHeard = now;
    int seq, a, b, c;
    if (sscanf(msg, "ACK %d", &seq) == 1) {
      if (outCount && outbox[0].seq == seq) {
        for (int i = 1; i < outCount; ++i) outbox[i - 1] = outbox[i];
        if (--outCount) { sendRaw(peer, outbox[0].text); outSentAt = now; }
      }
    } else if (sscanf(msg, "R %d %n", &seq, &a) >= 1) {
      // In order only: a later message waits for the earlier one's resend.
      if (seq <= inSeq + 1) {
        char ack[24];
        snprintf(ack, sizeof(ack), "TT1 ACK %d", seq);
        sendRaw(peer, ack);
      }
      if (seq == inSeq + 1) {
        inSeq = seq;
        const char *payload = strchr(msg + 2, ' ');
        if (payload) handleReliable(payload + 1, now);
      }
    } else if (sscanf(msg, "AIM %d %d %d", &a, &b, &c) == 3) {
      Tank &r = tanks[1 - localPlayer];
      if (stage == PLAY && !resolving && turn != localPlayer) { r.angle = a; r.power = b; r.weapon = c; }
    } else if (!strcmp(msg, "BYE")) {
      netLost = true; netLostText = "THE OTHER PLAYER LEFT";
    }
  }
  if (outCount && now - outSentAt > 250) { sendRaw(peer, outbox[0].text); outSentAt = now; }
  if (stage == HOST_LOBBY && now - lastBeacon > 1000) {
    lastBeacon = now;
    char name[24], text[40];
    deviceName(name, sizeof(name));
    snprintf(text, sizeof(text), "TT1 HOST %s", name);
    sendRaw(WiFi.broadcastIP(), text);
  }
  if (stage == JOIN_LOBBY) {
    for (int i = 0; i < foundCount; ++i)
      if (now - found[i].seen > 4000) { found[i] = found[--foundCount]; --i; }
    if (joining && now - lastJoin > 500) { lastJoin = now; sendRaw(joinTarget, "TT1 JOIN"); }
  }
  if (mode == NET && stage >= SHOP) {
    if (now - lastPing > 1000) { lastPing = now; sendRaw(peer, "TT1 PING"); }
    if (!netLost && now - lastHeard > 10000) { netLost = true; netLostText = "CONNECTION LOST"; }
  }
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
  const uint16_t body = t.alive ? tankColors[i] : rgb(73,73,73);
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
  for (int i = 0; i < 2; ++i) drawTank(tanks[i], i);
  // Aim guide for the player aiming on this console.
  const Tank &t = tanks[turn];
  if (stage == PLAY && !resolving && t.alive && isLocal(turn)) {
    const float a = t.angle * PI / 180;
    for (int d = 16; d < 16 + t.power; d += 6)
      gameFrame.drawPixel((int)(t.x + cosf(a) * d), (int)(t.y - 7 - sinf(a) * d), TFT_WHITE);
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

void drawHud() {
  gameFrame.fillRect(0, 0, 320, fieldTop, rgb(0,0,36));
  for (int i = 0; i < 2; ++i) {
    const Tank &t = tanks[i];
    const int x = i ? 216 : 4;
    gameFrame.setTextColor(tankColors[i] | (turn == i ? 0x4208 : 0));
    char label[24];
    snprintf(label, sizeof(label), "%s%s %d", playerNames[i], isCpu(i) ? " CPU" : mode == NET && i == localPlayer ? " (YOU)" : "", t.wins);
    if (i) gameFrame.drawRightString(label, 316, 1, 2);
    else gameFrame.drawString(label, x, 1, 2);
    gameFrame.fillRect(x, 17, 100, 5, rgb(73,0,0));
    gameFrame.fillRect(x, 17, t.health, 5, t.health > 30 ? rgb(0,219,0) : rgb(255,182,0));
    if (t.shield > 0) gameFrame.fillRect(x, 22, t.shield * 100 / shieldHp, 2, rgb(0,219,255));
  }
  drawButton(exitButton, "EXIT", rgb(146,0,85));
  // Wind: an arrow whose length shows its strength.
  gameFrame.setTextColor(TFT_WHITE);
  char text[16];
  snprintf(text, sizeof(text), "WIND %d", abs(wind));
  gameFrame.drawCentreString(text, 180, 2, 1);
  const int len = wind * 3;
  if (wind) {
    gameFrame.drawFastHLine(180 - (len > 0 ? 0 : -len), 15, abs(len), rgb(146,219,255));
    const int tip = 180 + len;
    gameFrame.fillTriangle(tip, 15, tip - (wind > 0 ? 4 : -4), 12, tip - (wind > 0 ? 4 : -4), 18, rgb(146,219,255));
  } else gameFrame.drawCentreString("CALM", 180, 12, 1);
}

int selection = 0;  // Physical buttons: 0 angle, 1 power, 2 weapon, 3 exit.
bool buttonFocus = false;

void drawControls(uint32_t now) {
  gameFrame.fillRect(0, groundBottom, 320, 240 - groundBottom, rgb(0,0,36));
  const Tank &t = tanks[turn];
  const bool mine = stage == PLAY && !resolving && isLocal(turn) && t.alive;
  if (!mine) {
    gameFrame.setTextColor(tankColors[turn]);
    const char *text = resolving ? "BOOM!" : isCpu(turn) ? "COMPUTER IS AIMING..." : "BLUE IS AIMING...";
    char buf[32];
    if (!resolving && mode == NET) { snprintf(buf, sizeof(buf), "%s IS AIMING...", playerNames[turn]); text = buf; }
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
  gameFrame.drawRoundRect(weaponButton.x, weaponButton.y, weaponButton.w, weaponButton.h, 7, TFT_WHITE);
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

void drawMenu(uint32_t now) {
  bands(0, 0, 320, 240, rgb(36,0,85), rgb(219,73,85), 10);
  drawBackButton(menuBack);
  gameFrame.setFreeFont(FSSBO12);
  drawTitle("TANK TUMBLE", 12, rgb(255,219,0), rgb(146,36,0));
  gameFrame.setFreeFont(NULL);
  const bool wifi = WiFi.status() == WL_CONNECTED;
  drawButton(localButton, "2 PLAYERS, 1 CONSOLE", rgb(0,109,170));
  drawButton(cpuButton, "VS COMPUTER", rgb(0,146,85));
  drawButton(levelButton, levelNames[level], level == 0 ? rgb(0,146,85) : level == 1 ? rgb(219,109,0) : rgb(182,0,0));
  drawButton(hostButton, "HOST WI-FI GAME", rgb(146,36,170), wifi);
  drawButton(joinButton, "JOIN WI-FI GAME", rgb(146,36,170), wifi);
  gameFrame.setTextColor(wifi ? COLOR_MINT : rgb(255,219,170));
  gameFrame.drawCentreString(wifi ? "BOTH CONSOLES MUST BE ON THE SAME WI-FI" : "FOR WI-FI GAMES, CONNECT IN SETTINGS > WI-FI", 160, 200, 1);
  UiNavigation::draw();
}

void drawLobby(uint32_t now) {
  bands(0, 0, 320, 240, rgb(36,0,85), rgb(0,0,36), 8);
  gameFrame.setTextColor(COLOR_GOLD);
  if (stage == HOST_LOBBY) {
    gameFrame.drawCentreString("HOSTING A GAME", 160, 30, 4);
    char line[48], name[24];
    deviceName(name, sizeof(name));
    gameFrame.setTextColor(TFT_WHITE);
    gameFrame.drawCentreString((now / 500) % 2 ? "WAITING FOR A PLAYER..." : "WAITING FOR A PLAYER", 160, 80, 2);
    snprintf(line, sizeof(line), "THIS CONSOLE IS %s", name);
    gameFrame.drawCentreString(line, 160, 110, 2);
    gameFrame.setTextColor(rgb(182,182,219));
    gameFrame.drawCentreString("ON THE OTHER CONSOLE: TANK TUMBLE > JOIN", 160, 140, 1);
  } else {
    gameFrame.drawCentreString("JOIN A GAME", 160, 10, 4);
    if (!foundCount) {
      gameFrame.setTextColor(TFT_WHITE);
      gameFrame.drawCentreString((now / 500) % 2 ? "LOOKING FOR GAMES..." : "LOOKING FOR GAMES", 160, 90, 2);
      gameFrame.setTextColor(rgb(182,182,219));
      gameFrame.drawCentreString("ASK THE OTHER PLAYER TO HOST", 160, 116, 1);
    }
    for (int i = 0; i < foundCount; ++i) {
      foundButtons[i] = {40, (int16_t)(46 + i * 36), 240, 30};
      drawButton(foundButtons[i], joining && found[i].ip == joinTarget ? "JOINING..." : found[i].name, rgb(0,109,170));
    }
  }
  drawButton(cancelButton, "CANCEL", rgb(146,0,85));
  UiNavigation::draw();
}

void drawShop() {
  bands(0, 0, 320, 240, rgb(36,0,36), rgb(0,0,36), 6);
  const Tank &t = tanks[shopPlayer];
  char title[40];
  snprintf(title, sizeof(title), "%s'S SHOP - ROUND %d", playerNames[shopPlayer], roundNum + 1);
  gameFrame.setTextColor(tankColors[shopPlayer]);
  gameFrame.drawString(title, 6, 6, 2);
  snprintf(title, sizeof(title), "$%d", t.money);
  gameFrame.setTextColor(rgb(255,219,0));
  gameFrame.drawRightString(title, 314, 6, 2);
  for (int i = 0; i < shopRows; ++i) {
    TouchButton &b = shopButtons[i];
    b = {4, (int16_t)(26 + i * 23), 312, 21};
    const bool canBuy = i && t.money >= itemPrice(i);
    gameFrame.fillRoundRect(b.x, b.y, b.w, b.h, 5, canBuy ? rgb(36,36,109) : rgb(36,36,54));
    const uint16_t color = i == shieldItem ? rgb(0,219,255) : weapons[i].color;
    gameFrame.fillCircle(b.x + 10, b.y + 10, 4, color);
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
  gameFrame.drawString(localReady ? "WAITING FOR THE OTHER PLAYER..." : "TAP AN ITEM TO BUY IT", 6, 220, 1);
  drawButton(doneButton, localReady ? "WAITING" : "DONE", rgb(0,146,0), !localReady);
  UiNavigation::draw();
}

void drawResult() {
  GameGfx::darkenRect(0, fieldTop, 320, groundBottom - fieldTop);
  gameFrame.fillRoundRect(30, 60, 260, 136, 12, rgb(0,0,36));
  const uint16_t c = roundWinner >= 0 ? tankColors[roundWinner] : TFT_WHITE;
  gameFrame.drawRoundRect(30, 60, 260, 136, 12, c);
  char line[40];
  if (stage == MATCH_OVER) snprintf(line, sizeof(line), "%s WINS THE MATCH!", playerNames[tanks[0].wins >= roundsToWin ? 0 : 1]);
  else if (roundWinner < 0) snprintf(line, sizeof(line), "BOTH TANKS ARE OUT!");
  else snprintf(line, sizeof(line), "%s WINS ROUND %d!", playerNames[roundWinner], roundNum);
  gameFrame.setTextColor(c);
  gameFrame.drawCentreString(line, 160, 74, 4);
  snprintf(line, sizeof(line), "RED %d  -  %d BLUE", tanks[0].wins, tanks[1].wins);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawCentreString(line, 160, 108, 2);
  gameFrame.setTextColor(rgb(182,182,219));
  gameFrame.drawCentreString("FIRST TO 3 ROUNDS WINS", 160, 128, 1);
  const bool again = stage == ROUND_OVER || mode != NET;
  if (again) drawButton(nextButton, stage == MATCH_OVER ? "PLAY AGAIN" : "TO THE SHOP", rgb(0,146,0));
  drawButton(leaveButton, "MENU", COLOR_PURPLE);
}

void render(uint32_t now = millis()) {
  lastFrame = now;
  if (stage == MENU) drawMenu(now);
  else if (stage == HOST_LOBBY || stage == JOIN_LOBBY) drawLobby(now);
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
      items[n++] = &localButton; items[n++] = &cpuButton; items[n++] = &levelButton;
      if (WiFi.status() == WL_CONNECTED) { items[n++] = &hostButton; items[n++] = &joinButton; }
      return n;
    case HOST_LOBBY: items[n++] = &cancelButton; return n;
    case JOIN_LOBBY:
      for (int i = 0; i < foundCount; ++i) items[n++] = &foundButtons[i];
      items[n++] = &cancelButton;
      return n;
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
  if (stage == HOST_LOBBY || stage == JOIN_LOBBY) return &cancelButton;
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

void localFire(uint32_t now) {
  Tank &t = tanks[turn];
  if (mode == NET) sendReliable("SHOT %d %d %d", t.angle, t.power, t.weapon);
  fire(turn, t.angle, t.power, t.weapon);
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
  if ((tapped && fireButton.contains(x, y)) || ((pressed & 4) && selection != 3)) { localFire(now); return; }
  if ((pressed & 4) && selection == 3) { leaveToMenu(); return; }
  if (mode == NET && now - lastAimSent > 150 && (t.angle != sentAngle || t.power != sentPower || t.weapon != sentWeapon)) {
    lastAimSent = now; sentAngle = t.angle; sentPower = t.power; sentWeapon = t.weapon;
    char text[40];
    snprintf(text, sizeof(text), "TT1 AIM %d %d %d", t.angle, t.power, t.weapon);
    sendRaw(peer, text);
  }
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
      if (localButton.contains(x, y)) { mode = LOCAL; startMatch(now); GameAudio::play(GameAudio::Click); }
      else if (cpuButton.contains(x, y)) { mode = VS_CPU; startMatch(now); GameAudio::play(GameAudio::Click); }
      else if (levelButton.contains(x, y)) { level = (level + 1) % 3; GameAudio::play(GameAudio::Click); }
      else if ((hostButton.contains(x, y) || joinButton.contains(x, y)) && openUdp()) {
        stage = hostButton.contains(x, y) ? HOST_LOBBY : JOIN_LOBBY;
        foundCount = 0; joining = false; lastBeacon = 0;
        GameAudio::play(GameAudio::Click);
      }
      break;
    case HOST_LOBBY:
    case JOIN_LOBBY:
      if (tapped && cancelButton.contains(x, y)) { leaveToMenu(); break; }
      if (tapped && stage == JOIN_LOBBY)
        for (int i = 0; i < foundCount; ++i)
          if (foundButtons[i].contains(x, y)) { joining = true; joinTarget = found[i].ip; lastJoin = 0; GameAudio::play(GameAudio::Click); }
      break;
    case SHOP:
      if (!tapped || localReady) break;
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
      if (isCpu(turn)) {
        if ((int32_t)(now - cpuReadyAt) < 0) break;
        if (!cpuPlanned) { cpuPlan(); break; }
        // Swing the barrel to the chosen aim, then fire.
        if (t.angle != cpuAngle) t.angle += t.angle < cpuAngle ? 1 : -1;
        else if (t.power != cpuPower) t.power += t.power < cpuPower ? 1 : -1;
        else { fire(turn, t.angle, t.power, t.weapon); }
      } else if (isLocal(turn)) updateAim(now, touching, tapped, x, y, held, pressed);
      else if (remoteShot) {
        remoteShot = false;
        t.angle = remoteAngle; t.power = remotePower; t.weapon = remoteWeapon;
        fire(turn, remoteAngle, remotePower, remoteWeapon);
      }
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
  // A local or computer match in progress resumes; network games end on exit.
  if (TankTumble::stage == TankTumble::HOST_LOBBY || TankTumble::stage == TankTumble::JOIN_LOBBY ||
      TankTumble::mode == TankTumble::NET)
    TankTumble::stage = TankTumble::MENU;
  TankTumble::simClock = millis();
  TankTumble::render();
}
