#pragma once
#include <Preferences.h>
#include "GameAudio.h"
#include "DamageLed.h"
#include "GameGfx.h"
#include "art/NovaArt.h"
#include <math.h>

// Nova Strike: a vertical space shooter. Your fighter slides left and right
// along the bottom of the screen while waves of drones, gunships and missile
// carriers pour down from the top. Each sector ends with a dreadnought boss.
//
// Weapons: the guns fire by themselves (B power-ups add more streams),
// homing missiles fire in pairs (M power-ups refill them), and the laser
// cuts straight up the screen once its meter is full (L fills it).
// S power-ups repair the shield. Three ships; the shield takes four hits.
//
// Buttons: P0/P1 move, P2 missiles, P3 laser, P0 + P1 together pause.
// Touch: drag anywhere to steer; tap MSL or LASER at the bottom.
namespace NovaStrike {
using GameGfx::rgb;
using GameGfx::Image;
namespace Art = NovaArt;

enum Stage { TITLE, PLAY, PAUSED, SECTOR_CLEAR, GAME_OVER };
enum Type : uint8_t { DART, RAIDER, LANCER, HORNET, CARRIER, ROCK_BIG, ROCK_MID, ROCK_SMALL };
enum Path : uint8_t { DIVE, SINE, SWOOP, HOVER, DRIFT };
enum Power : uint8_t { P_GUN, P_MISSILES, P_SHIELD, P_LASER };

constexpr int W = 320, H = 240, hudH = 16, playerY = 196;
constexpr int maxShots = 40, maxFoeShots = 72, maxEnemies = 18, maxMissiles = 8, maxFoeMissiles = 8;
constexpr int maxBooms = 18, maxPowers = 4;
constexpr int maxHp = 4, startLives = 3, maxGun = 4, maxAmmo = 20;
constexpr float playerSpeed = 170, fireGap = 0.12f, shotSpeed = 360;
constexpr float laserTime = 1.6f, laserDps = 34, laserHalf = 7;
constexpr int sectorCount = 3;
const char *const sectorNames[sectorCount] = {"ORBITAL RING", "ASTEROID BELT", "NEBULA CORE"};

// Per enemy type: picture, hit radius, health, score, laser meter gain.
struct TypeInfo { const Image *img; uint8_t radius, hp; uint16_t score; uint8_t charge; };
const TypeInfo types[] = {
  {&Art::dart,      8,  1, 100,  5},
  {&Art::raider,   11,  4, 300, 10},
  {&Art::lancer,   17, 14, 800, 25},
  {&Art::hornet,   14,  8, 500, 15},
  {&Art::carrier,  13,  5, 400, 10},
  {&Art::rockBig,  15,  6, 150,  3},
  {&Art::rockMid,   9,  3, 100,  3},
  {&Art::rockSmall, 5,  1,  50,  3},
};
const Image *const powerImages[4] = {&Art::powerGun, &Art::powerMissiles, &Art::powerShield, &Art::powerLaser};
const Image *const booms[6] = {&Art::boom0, &Art::boom1, &Art::boom2, &Art::boom3, &Art::boom4, &Art::boom5};
const Image *const myMissiles[16] = {
  &Art::missileMine0, &Art::missileMine1, &Art::missileMine2, &Art::missileMine3, &Art::missileMine4, &Art::missileMine5,
  &Art::missileMine6, &Art::missileMine7, &Art::missileMine8, &Art::missileMine9, &Art::missileMine10, &Art::missileMine11,
  &Art::missileMine12, &Art::missileMine13, &Art::missileMine14, &Art::missileMine15};
const Image *const foeMissiles[16] = {
  &Art::missileFoe0, &Art::missileFoe1, &Art::missileFoe2, &Art::missileFoe3, &Art::missileFoe4, &Art::missileFoe5,
  &Art::missileFoe6, &Art::missileFoe7, &Art::missileFoe8, &Art::missileFoe9, &Art::missileFoe10, &Art::missileFoe11,
  &Art::missileFoe12, &Art::missileFoe13, &Art::missileFoe14, &Art::missileFoe15};
const Image *const sceneryImages[4] = {&Art::planetRinged, &Art::moon, &Art::planetRed, &Art::station};
// Background colors per sector: top and bottom of the sky.
const uint16_t skyTop[sectorCount] = {rgb(0,0,36), rgb(18,0,18), rgb(36,0,54)};
const uint16_t skyBottom[sectorCount] = {rgb(0,36,85), rgb(54,18,36), rgb(109,0,85)};

struct Shot { float x, y, vx, vy; bool active; };
struct Enemy {
  float x, y, vx, vy, t, fire, flash, hp, a, b, charge, beam;
  uint8_t type, path, burst;
  bool active, drops;
};
struct Missile { float x, y, angle, speed, life; int target; bool active; };  // target -2: the boss.
struct Boom { float x, y, t, scale; bool active; };
struct PowerUp { float x, y, t; uint8_t kind; bool active; };
struct Scenery { const Image *img; float x, y, speed; bool active; };
struct Star { int16_t x; float y; uint8_t layer; };

Stage stage = TITLE;
Shot shots[maxShots], foeShots[maxFoeShots];
Enemy enemies[maxEnemies];
Missile missiles[maxMissiles], foeMissileList[maxFoeMissiles];
Boom boomList[maxBooms];
PowerUp powers[maxPowers];
Scenery scenery[2];
Star stars[54];

// The player.
float px = 160, bank = 0, fireT = 0, invuln = 0, respawnT = 0, hurtFlash = 0;
float laserMeter = 0, laserT = 0;
int hp = maxHp, lives = startLives, gun = 1, ammo = 6;
bool alive = true;
uint32_t score = 0, best = 0;
bool newBest = false;

// The sector and its waves.
int sectorIndex = 0, loop = 0, waveCount = 0;
float sectorTime = 0, nextWave = 0, stageT = 0, sceneryT = 0;
uint32_t lastFrame = 0;
uint8_t pendingPresses = 0;

// The dreadnought.
struct Boss {
  bool active, entering, dying;
  float x, y, hp, hpMax, t, rest, stepT, beamCharge, beamFire, flash, deathT;
  int attack, step;
} boss;
float warnT = 0;  // "WARNING" banner before the boss arrives.

const TouchButton backButton = {8, 6, 60, 25};
const TouchButton startButton = {100, 168, 120, 36};
const TouchButton pauseButton = {294, 0, 26, 16};
const TouchButton missileButton = {2, 218, 64, 20};
const TouchButton laserButton = {254, 218, 64, 20};
const TouchButton resumeButton = {60, 120, 96, 34};
const TouchButton quitButton = {164, 120, 96, 34};
const TouchButton againButton = {60, 168, 96, 34};
const TouchButton menuButton = {164, 168, 96, 34};

float difficulty() { return sectorIndex + 3.0f * loop; }
float frand(float lo, float hi) { return lo + (hi - lo) * (random(10001) / 10000.0f); }

void loadBest() {
  Preferences prefs;
  if (prefs.begin("nova", true)) { best = prefs.getUInt("best", 0); prefs.end(); }
}
void saveBest() {
  Preferences prefs;
  if (prefs.begin("nova", false)) { prefs.putUInt("best", best); prefs.end(); }
}

// ---- Spawning -----------------------------------------------------------------------------
Enemy *spawn(Type type, Path path, float x, float y, float vx, float vy, float a = 0, float b = 0) {
  for (Enemy &e : enemies) {
    if (e.active) continue;
    e = {};
    e.type = type; e.path = path;
    e.x = x; e.y = y; e.vx = vx; e.vy = vy; e.a = a; e.b = b;
    e.hp = types[type].hp * (1 + 0.15f * difficulty());
    e.fire = frand(1.0f, 3.0f);
    e.active = true;
    return &e;
  }
  return nullptr;
}

void boom(float x, float y, float scale) {
  for (Boom &b : boomList) if (!b.active) { b = {x, y, 0, scale, true}; return; }
}

void dropPower(float x, float y) {
  // Weighted toward what the player is short of.
  int kind = random(4);
  if (gun < 2 && random(2)) kind = P_GUN;
  else if (hp <= 2 && random(2)) kind = P_SHIELD;
  for (PowerUp &p : powers) if (!p.active) { p = {x, y, 0, (uint8_t)kind, true}; return; }
}

void waveV() {
  const float cx = frand(70, 250), speed = 62 + 5 * difficulty();
  for (int k = -2; k <= 2; ++k) spawn(DART, DIVE, cx + k * 20, -12 - abs(k) * 16, 0, speed);
}
void waveSnake() {
  const float cx = frand(90, 230), speed = 55 + 4 * difficulty();
  for (int i = 0; i < 6; ++i) spawn(DART, SINE, cx, -12 - i * 24, 0, speed, cx, frand(50, 80));
}
void waveSwoop() {
  const bool fromLeft = random(2);
  const float dir = fromLeft ? 1 : -1;
  for (int i = 0; i < 5; ++i) {
    Enemy *e = spawn(DART, SWOOP, fromLeft ? -14 - i * 26 : W + 14 + i * 26, 28 + frand(0, 12), dir * 135, 12);
    if (e) e->a = dir * 1.35f;  // Turning rate: curls down the screen.
  }
}
void waveRaiders() {
  const int n = difficulty() >= 2 ? 3 : 2;
  for (int i = 0; i < n; ++i) spawn(RAIDER, HOVER, 60 + i * (200.0f / (n - 1)), -20 - i * 10, frand(-30, 30), 70, frand(44, 76), 7);
}
void waveLancer() {
  spawn(LANCER, HOVER, frand(60, 260), -24, frand(-20, 20), 50, 44, 10);
  if (difficulty() >= 3) spawn(LANCER, HOVER, frand(60, 260), -60, frand(-20, 20), 50, 70, 10);
}
void waveHornet() { spawn(HORNET, HOVER, frand(60, 260), -20, frand(-25, 25), 55, 40, 9); }
void waveRocks() {
  const int n = 4 + random(3);
  for (int i = 0; i < n; ++i) {
    const int size = random(10) < 4 ? ROCK_BIG : random(2) ? ROCK_MID : ROCK_SMALL;
    spawn((Type)size, DRIFT, frand(20, 300), -20 - i * 30, frand(-22, 22), frand(40, 70) + 4 * difficulty());
  }
}
void waveCarrier() {
  const bool fromLeft = random(2);
  Enemy *e = spawn(CARRIER, DRIFT, fromLeft ? -20 : W + 20, frand(46, 90), fromLeft ? 60 : -60, 6);
  if (e) e->drops = true;
}

int activeEnemies() {
  int n = 0;
  for (const Enemy &e : enemies) n += e.active;
  return n;
}

// Picks the next wave from what this sector has, harder each sector.
void nextWaveNow() {
  ++waveCount;
  const int s = sectorIndex;
  const int pool = s == 0 ? 4 : s == 1 ? 6 : 7;
  int pick = random(pool);
  if (waveCount <= 2) pick = waveCount - 1;  // Two easy waves to start.
  switch (pick) {
    case 0: waveV(); break;
    case 1: waveSnake(); break;
    case 2: waveSwoop(); break;
    case 3: waveRaiders(); break;
    case 4: waveRocks(); break;
    case 5: waveHornet(); break;
    case 6: waveLancer(); break;
  }
  if (s == 1 && random(3) == 0) waveRocks();  // The asteroid belt has extra rocks.
  if (waveCount % 4 == 0) waveCarrier();
}

float sectorLength() { return 55 + 5 * sectorIndex; }

void startBoss() {
  boss = {};
  boss.active = boss.entering = true;
  boss.x = W / 2; boss.y = -50;
  boss.hpMax = boss.hp = (160 + 90 * sectorIndex) * (1 + 0.5f * loop);
  boss.rest = 1.5f;
  GameAudio::play(GameAudio::Siren);
}

// ---- Weapons ------------------------------------------------------------------------------
void addShot(Shot *list, int count, float x, float y, float vx, float vy) {
  for (int i = 0; i < count; ++i) if (!list[i].active) { list[i] = {x, y, vx, vy, true}; return; }
}

void fireGuns() {
  const float y = playerY - 16;
  auto angled = [&](float dx, float deg) {
    const float a = deg * PI / 180;
    addShot(shots, maxShots, px + dx, y, sinf(a) * shotSpeed, -cosf(a) * shotSpeed);
  };
  if (gun == 1) angled(0, 0);
  else if (gun == 2) { angled(-4, 0); angled(4, 0); }
  else if (gun == 3) { angled(0, 0); angled(-8, -12); angled(8, 12); }
  else { angled(-4, 0); angled(4, 0); angled(-8, -12); angled(8, 12); angled(-12, -24); angled(12, 24); }
}

// Foe bullets: aimed at the player, or along a fixed angle.
void foeShot(float x, float y, float angleDeg) {
  const float speed = 85 + 12 * difficulty(), a = angleDeg * PI / 180;
  addShot(foeShots, maxFoeShots, x, y, sinf(a) * speed, cosf(a) * speed);
}
float aimAt(float x, float y) { return atan2f(px - x, playerY - y) * 180 / PI; }

// The nearest live enemy (or the boss) for a missile to chase.
int pickTarget(float x, float y) {
  int best = -1;
  float bestD = 1e9f;
  for (int i = 0; i < maxEnemies; ++i) {
    const Enemy &e = enemies[i];
    if (!e.active || e.y < hudH) continue;
    const float d = (e.x - x) * (e.x - x) + (e.y - y) * (e.y - y);
    if (d < bestD) { bestD = d; best = i; }
  }
  if (boss.active && !boss.entering && !boss.dying) {
    const float d = (boss.x - x) * (boss.x - x) + (boss.y - y) * (boss.y - y);
    if (best < 0 || d < bestD) best = -2;
  }
  return best;
}

void launchMissiles() {
  if (ammo <= 0 || !alive) return;
  --ammo;
  for (int side = -1; side <= 1; side += 2)
    for (Missile &m : missiles)
      if (!m.active) {
        m = {px + side * 12, playerY - 4, side * 0.5f, 120, 3.5f, pickTarget(px, playerY), true};
        break;
      }
  GameAudio::play(GameAudio::Shot);
}

void launchFoeMissile(float x, float y) {
  for (Missile &m : foeMissileList)
    if (!m.active) { m = {x, y, PI, 70 + 5 * difficulty(), 4.5f, 0, true}; return; }
}

// Turns a missile toward a point, no faster than its turning rate.
void steer(Missile &m, float tx, float ty, float rate, float dt) {
  const float want = atan2f(tx - m.x, -(ty - m.y));
  float diff = want - m.angle;
  while (diff > PI) diff -= 2 * PI;
  while (diff < -PI) diff += 2 * PI;
  m.angle += constrain(diff, -rate * dt, rate * dt);
}

int dirIndex(float angle) {
  int d = (int)lroundf(angle / (2 * PI) * 16);
  return ((d % 16) + 16) % 16;
}

// ---- Damage --------------------------------------------------------------------------------
void killEnemy(Enemy &e) {
  const TypeInfo &info = types[e.type];
  e.active = false;
  score += info.score;
  laserMeter = min(100.0f, laserMeter + info.charge);
  boom(e.x, e.y, info.radius / 9.0f);
  GameAudio::play(e.type == LANCER || e.type == HORNET ? GameAudio::Crash : GameAudio::Pop);
  // Big rocks break into smaller ones.
  if (e.type == ROCK_BIG || e.type == ROCK_MID) {
    const Type smaller = e.type == ROCK_BIG ? ROCK_MID : ROCK_SMALL;
    for (int side = -1; side <= 1; side += 2) spawn(smaller, DRIFT, e.x + side * 6, e.y, e.vx + side * 35, e.vy * 0.8f);
  }
  if (e.drops || random(18) == 0) dropPower(e.x, e.y);
}

void hitEnemy(Enemy &e, float damage) {
  e.hp -= damage;
  e.flash = 0.08f;
  if (e.hp <= 0) killEnemy(e);
}

void hitBoss(float damage) {
  if (!boss.active || boss.entering || boss.dying) return;
  boss.hp -= damage;
  boss.flash = 0.08f;
  if (boss.hp <= 0) {
    boss.hp = 0;
    boss.dying = true;
    boss.deathT = 2.2f;
    score += 5000 * (sectorIndex + 1) * (loop + 1);
    GameAudio::play(GameAudio::Crash);
  }
}

bool onBoss(float x, float y) { return fabsf(x - boss.x) < 76 && fabsf(y - boss.y) < 30 + max(0.0f, 22 - fabsf(x - boss.x) / 3); }

void hurtPlayer() {
  if (!alive || invuln > 0) return;
  --hp;
  invuln = 1.4f;
  hurtFlash = 0.3f;
  DamageLed::flash(millis());
  GameAudio::play(GameAudio::Hurt);
  if (hp > 0) return;
  // Lost a ship.
  alive = false;
  boom(px, playerY, 2.2f);
  GameAudio::play(GameAudio::Crash);
  --lives;
  laserT = 0;
  gun = max(1, gun - 1);
  respawnT = lives > 0 ? 1.6f : 2.2f;
}

// ---- Game flow ---------------------------------------------------------------------------
void clearField() {
  for (Shot &s : shots) s.active = false;
  for (Shot &s : foeShots) s.active = false;
  for (Enemy &e : enemies) e.active = false;
  for (Missile &m : missiles) m.active = false;
  for (Missile &m : foeMissileList) m.active = false;
  for (PowerUp &p : powers) p.active = false;
}

void startSector() {
  clearField();
  boss = {};
  sectorTime = 0;
  nextWave = 2.5f;
  waveCount = 0;
  warnT = 0;
  stage = PLAY;
  stageT = 0;
  sceneryT = 1;
  GameAudio::play(GameAudio::Start);
}

void newGame() {
  px = W / 2; bank = 0; fireT = 0; invuln = 2; respawnT = 0; hurtFlash = 0;
  laserMeter = 0; laserT = 0;
  hp = maxHp; lives = startLives; gun = 1; ammo = 6;
  alive = true;
  score = 0; newBest = false;
  sectorIndex = 0; loop = 0;
  for (Boom &b : boomList) b.active = false;
  for (Scenery &s : scenery) s.active = false;
  startSector();
}

void gameOver() {
  stage = GAME_OVER;
  if (score > best) { best = score; newBest = true; saveBest(); }
  GameAudio::play(GameAudio::Lose);
}

// ---- Simulation ----------------------------------------------------------------------------
void updateStars(float dt) {
  const float speeds[3] = {14, 34, 80};
  for (Star &s : stars) {
    s.y += speeds[s.layer] * dt;
    if (s.y >= H) { s.y -= H - hudH; s.x = random(W); }
  }
}

void updateScenery(float dt) {
  for (Scenery &s : scenery) {
    if (!s.active) continue;
    s.y += s.speed * dt;
    if (s.y - s.img->h / 2 > H) s.active = false;
  }
  sceneryT -= dt;
  if (sceneryT > 0) return;
  sceneryT = frand(14, 22);
  for (Scenery &s : scenery)
    if (!s.active) {
      // Each sector favors its own sights.
      const int pick = sectorIndex == 0 ? (random(2) ? 0 : 3) : sectorIndex == 1 ? (random(2) ? 2 : 1) : (random(2) ? 0 : 1);
      s.img = sceneryImages[pick];
      s.x = frand(30, 290);
      s.y = -s.img->h / 2;
      s.speed = frand(9, 14);
      s.active = true;
      return;
    }
}

void updatePlayer(float dt, bool touching, uint16_t tx, uint16_t ty, uint8_t held) {
  invuln = max(0.0f, invuln - dt);
  hurtFlash = max(0.0f, hurtFlash - dt);
  if (!alive) {
    respawnT -= dt;
    if (respawnT <= 0) {
      if (lives <= 0) { gameOver(); return; }
      alive = true; hp = maxHp; invuln = 2.5f; px = W / 2;
      for (Shot &s : foeShots) s.active = false;
    }
    return;
  }
  // Steer with P0/P1, or follow a finger anywhere above the buttons.
  float move = (float)((held & 2) != 0) - (float)((held & 1) != 0);
  const bool onButtons = ty >= missileButton.y && (missileButton.contains(tx, ty) || laserButton.contains(tx, ty));
  if (touching && ty > hudH && !onButtons) {
    const float gap = tx - px;
    move = fabsf(gap) < 3 ? 0 : constrain(gap / 24, -1.4f, 1.4f);
  }
  px = constrain(px + move * playerSpeed * dt, 14.0f, W - 14.0f);
  bank += (constrain(move, -1.0f, 1.0f) - bank) * min(1.0f, dt * 10);
  // The guns fire by themselves.
  fireT -= dt;
  if (fireT <= 0) { fireT += fireGap; fireGuns(); }
  if (laserT > 0) laserT = max(0.0f, laserT - dt);
  laserMeter = min(100.0f, laserMeter + dt * 1.5f);
}

// Moves one enemy along its path and lets it shoot.
void updateEnemy(Enemy &e, float dt) {
  e.t += dt;
  e.flash = max(0.0f, e.flash - dt);
  const float d = difficulty();
  switch (e.path) {
    case DIVE:
      e.y += e.vy * dt;
      e.x += e.vx * dt;
      break;
    case SINE:
      e.y += e.vy * dt;
      e.x = e.a + sinf(e.t * 1.8f) * e.b;
      break;
    case SWOOP: {
      // Fly in from the side, curling down the screen.
      const float speed = sqrtf(e.vx * e.vx + e.vy * e.vy);
      float heading = atan2f(e.vx, e.vy);  // 0 is straight down.
      if (e.t > 0.4f) {
        const float turn = fabsf(e.a) * dt;
        heading = fabsf(heading) <= turn ? 0 : heading - (heading > 0 ? turn : -turn);
      }
      e.vx = sinf(heading) * speed; e.vy = cosf(heading) * speed;
      e.x += e.vx * dt; e.y += e.vy * dt;
      break;
    }
    case HOVER:
      // Come down to a height, strafe for a while, then leave.
      if (e.t < e.b) {
        if (e.y < e.a) e.y += e.vy * dt;
        if (e.charge <= 0 && e.beam <= 0) e.x += e.vx * dt;  // A gunship holds still to fire.
        if (e.x < 24 || e.x > W - 24) { e.vx = -e.vx; e.x = constrain(e.x, 24.0f, W - 24.0f); }
      } else e.y += (e.vy + (e.t - e.b) * 60) * dt;
      break;
    case DRIFT:
      e.x += e.vx * dt;
      e.y += e.vy * dt;
      break;
  }
  // Gone off the screen (side entries get a moment to come on).
  if (e.y > H + 30 || (e.t > 3 && (e.x < -40 || e.x > W + 40))) { e.active = false; return; }
  if (!alive || e.y < hudH + 4) return;
  e.fire -= dt * (1 + 0.15f * d);
  switch (e.type) {
    case DART:
      if (e.fire <= 0) { e.fire = frand(2.5f, 4.5f); if (e.y < 150) foeShot(e.x, e.y + 8, aimAt(e.x, e.y)); }
      break;
    case RAIDER:
      // Bursts of three aimed shots.
      if (e.fire <= 0) {
        foeShot(e.x - 6, e.y + 10, aimAt(e.x, e.y));
        foeShot(e.x + 6, e.y + 10, aimAt(e.x, e.y));
        e.fire = ++e.burst % 3 ? 0.18f : frand(1.6f, 2.4f);
      }
      break;
    case LANCER:
      // Holds still to charge, then fires a beam straight down.
      if (e.beam > 0) {
        e.beam -= dt;
        if (fabsf(px - e.x) < 7) hurtPlayer();
        return;
      }
      if (e.charge > 0) {
        e.charge -= dt;
        if (e.charge <= 0) { e.beam = 0.55f; GameAudio::play(GameAudio::Sword); }
        return;
      }
      if (e.fire <= 0 && e.t < e.b) { e.fire = frand(3.0f, 4.0f); e.charge = 0.9f; GameAudio::play(GameAudio::Warning); }
      break;
    case HORNET:
      if (e.fire <= 0) { e.fire = frand(3.0f, 4.0f); launchFoeMissile(e.x - 14, e.y); launchFoeMissile(e.x + 14, e.y); }
      break;
    default: break;
  }
}

// The dreadnought's attacks, in turn: fans of bullets, twin beams, a missile
// salvo, and (when badly hurt) rings of bullets.
void updateBoss(float dt) {
  if (!boss.active) return;
  boss.t += dt;
  boss.flash = max(0.0f, boss.flash - dt);
  if (boss.dying) {
    boss.deathT -= dt;
    if (random(4) == 0) boom(boss.x + frand(-70, 70), boss.y + frand(-30, 30), frand(0.8f, 1.8f));
    if (boss.deathT <= 0) {
      boss.active = false;
      for (int i = 0; i < 4; ++i) boom(boss.x + frand(-50, 50), boss.y + frand(-20, 20), 2.5f);
      stage = SECTOR_CLEAR;
      stageT = 0;
      GameAudio::play(GameAudio::Win);
    }
    return;
  }
  if (boss.entering) {
    boss.y += 34 * dt;
    if (boss.y >= 58) { boss.y = 58; boss.entering = false; }
    return;
  }
  const bool angry = boss.hp < boss.hpMax / 2;
  const float wing = 56;
  // Twin beams under the wing cannons: the boss follows the player while firing.
  if (boss.beamCharge > 0 || boss.beamFire > 0) {
    if (boss.beamCharge > 0) {
      boss.beamCharge -= dt;
      if (boss.beamCharge <= 0) { boss.beamFire = 1.8f; GameAudio::play(GameAudio::Sword); }
    } else {
      boss.beamFire -= dt;
      boss.x += constrain(px - boss.x, -1.0f, 1.0f) * (angry ? 46 : 34) * dt;
      for (int side = -1; side <= 1; side += 2) if (fabsf(px - (boss.x + side * wing)) < 8) hurtPlayer();
      if (boss.beamFire <= 0) boss.rest = 1.2f;
    }
    return;
  }
  // Drifts from side to side between attacks.
  boss.x += (W / 2 + sinf(boss.t * 0.5f) * 70 - boss.x) * min(1.0f, dt * 1.5f);
  if (boss.rest > 0) { boss.rest -= dt; return; }
  boss.stepT -= dt;
  if (boss.stepT > 0) return;
  const int attacks = angry ? 4 : 3;
  switch (boss.attack % attacks) {
    case 0: {
      // Three fans of bullets from the center turret.
      const int n = angry ? 7 : 5;
      const float aim = aimAt(boss.x, boss.y + 30);
      for (int k = 0; k < n; ++k) foeShot(boss.x, boss.y + 30, aim + (k - (n - 1) / 2.0f) * 12);
      GameAudio::play(GameAudio::Shot);
      boss.stepT = 0.6f;
      if (++boss.step >= 3) { boss.step = 0; ++boss.attack; boss.rest = 1.0f; }
      break;
    }
    case 1:
      boss.beamCharge = 1.1f;
      GameAudio::play(GameAudio::Warning);
      ++boss.attack;
      break;
    case 2:
      for (int side = -1; side <= 1; side += 2) {
        launchFoeMissile(boss.x + side * wing, boss.y + 20);
        launchFoeMissile(boss.x + side * (wing - 20), boss.y + 10);
      }
      ++boss.attack;
      boss.rest = 1.6f;
      break;
    case 3:
      // Rings of bullets in every direction.
      for (int k = 0; k < 14; ++k) foeShot(boss.x, boss.y, k * (360.0f / 14) + boss.step * 13);
      GameAudio::play(GameAudio::Shot);
      boss.stepT = 0.5f;
      if (++boss.step >= 2) { boss.step = 0; ++boss.attack; boss.rest = 1.0f; }
      break;
  }
}

void updateShots(float dt) {
  for (Shot &s : shots) {
    if (!s.active) continue;
    s.x += s.vx * dt; s.y += s.vy * dt;
    if (s.y < hudH - 6 || s.x < -6 || s.x > W + 6) { s.active = false; continue; }
    if (boss.active && onBoss(s.x, s.y)) { s.active = false; hitBoss(1); continue; }
    for (Enemy &e : enemies) {
      if (!e.active) continue;
      const float r = types[e.type].radius;
      if (fabsf(s.x - e.x) < r && fabsf(s.y - e.y) < r) { s.active = false; hitEnemy(e, 1); break; }
    }
    if (!s.active) continue;
    for (Missile &m : foeMissileList)
      if (m.active && fabsf(s.x - m.x) < 6 && fabsf(s.y - m.y) < 7) { m.active = false; s.active = false; boom(m.x, m.y, 0.5f); score += 50; break; }
  }
  for (Shot &s : foeShots) {
    if (!s.active) continue;
    s.x += s.vx * dt; s.y += s.vy * dt;
    if (s.y > H + 4 || s.y < hudH - 4 || s.x < -4 || s.x > W + 4) { s.active = false; continue; }
    if (alive && fabsf(s.x - px) < 5 && fabsf(s.y - playerY) < 7) { s.active = false; hurtPlayer(); }
  }
}

void updateMissiles(float dt) {
  for (Missile &m : missiles) {
    if (!m.active) continue;
    m.life -= dt;
    m.speed = min(260.0f, m.speed + 300 * dt);
    // Re-target when the target is gone.
    if (m.target >= 0 && !enemies[m.target].active) m.target = pickTarget(m.x, m.y);
    if (m.target == -2 && (!boss.active || boss.dying)) m.target = pickTarget(m.x, m.y);
    if (m.target >= 0) steer(m, enemies[m.target].x, enemies[m.target].y, 6, dt);
    else if (m.target == -2) steer(m, boss.x, boss.y, 6, dt);
    m.x += sinf(m.angle) * m.speed * dt;
    m.y -= cosf(m.angle) * m.speed * dt;
    if (m.life <= 0 || m.y < hudH - 8 || m.y > H + 8 || m.x < -8 || m.x > W + 8) { m.active = false; continue; }
    if (boss.active && onBoss(m.x, m.y)) { m.active = false; boom(m.x, m.y, 0.8f); hitBoss(4); continue; }
    for (Enemy &e : enemies) {
      if (!e.active) continue;
      const float r = types[e.type].radius + 2;
      if (fabsf(m.x - e.x) < r && fabsf(m.y - e.y) < r) { m.active = false; boom(m.x, m.y, 0.8f); hitEnemy(e, 4); break; }
    }
  }
  for (Missile &m : foeMissileList) {
    if (!m.active) continue;
    m.life -= dt;
    if (m.life > 1.2f && alive) steer(m, px, playerY, 1.8f, dt);
    m.x += sinf(m.angle) * m.speed * dt;
    m.y -= cosf(m.angle) * m.speed * dt;
    if (m.life <= 0 || m.y > H + 8 || m.x < -8 || m.x > W + 8) { m.active = false; continue; }
    if (alive && fabsf(m.x - px) < 7 && fabsf(m.y - playerY) < 9) { m.active = false; boom(m.x, m.y, 0.7f); hurtPlayer(); }
  }
}

// The laser burns everything in a column above the ship, bullets included.
void updateLaser(float dt) {
  if (laserT <= 0 || !alive) return;
  for (Enemy &e : enemies)
    if (e.active && e.y < playerY && fabsf(e.x - px) < laserHalf + types[e.type].radius) hitEnemy(e, laserDps * dt);
  if (boss.active && fabsf(px - boss.x) < 76) hitBoss(laserDps * dt);
  for (Shot &s : foeShots) if (s.active && s.y < playerY && fabsf(s.x - px) < laserHalf + 2) s.active = false;
  for (Missile &m : foeMissileList) if (m.active && m.y < playerY && fabsf(m.x - px) < laserHalf + 4) { m.active = false; boom(m.x, m.y, 0.5f); }
}

void updatePowers(float dt) {
  for (PowerUp &p : powers) {
    if (!p.active) continue;
    p.t += dt;
    p.y += 38 * dt;
    p.x += sinf(p.t * 3) * 20 * dt;
    if (p.y > H + 10) { p.active = false; continue; }
    if (!alive || fabsf(p.x - px) > 16 || fabsf(p.y - playerY) > 16) continue;
    p.active = false;
    GameAudio::play(GameAudio::Feed);
    switch (p.kind) {
      case P_GUN: if (gun < maxGun) ++gun; else score += 500; break;
      case P_MISSILES: ammo = min(maxAmmo, ammo + 4); break;
      case P_SHIELD: if (hp < maxHp) hp = min(maxHp, hp + 2); else score += 500; break;
      case P_LASER: laserMeter = 100; break;
    }
  }
}

// Enemies that fly into the ship damage it, and get hurt themselves.
void checkRams() {
  if (!alive) return;
  for (Enemy &e : enemies) {
    if (!e.active) continue;
    const float r = types[e.type].radius;
    if (fabsf(e.x - px) < r + 8 && fabsf(e.y - playerY) < r + 8) {
      const bool hurtable = invuln <= 0;
      hurtPlayer();
      if (hurtable) hitEnemy(e, 6);
    }
  }
}

void step(float dt, bool touching, uint16_t tx, uint16_t ty, uint8_t held) {
  stageT += dt;
  updateStars(dt);
  updateScenery(dt);
  for (Boom &b : boomList) if (b.active && (b.t += dt) >= 0.5f) b.active = false;
  if (stage == SECTOR_CLEAR) {
    updatePlayer(dt, touching, tx, ty, held);
    updatePowers(dt);
    if (stageT > 3.5f) {
      // On to the next sector; after the last, round again and harder.
      if (++sectorIndex >= sectorCount) { sectorIndex = 0; ++loop; }
      startSector();
    }
    return;
  }
  sectorTime += dt;
  updatePlayer(dt, touching, tx, ty, held);
  if (stage != PLAY) return;
  // Waves until the sector's time is up, then the boss once the sky is clear.
  if (sectorTime < sectorLength()) {
    if (sectorTime >= nextWave && activeEnemies() < 12) {
      nextWaveNow();
      nextWave = sectorTime + max(1.8f, 4.2f - 0.35f * difficulty());
    }
  } else if (!boss.active && warnT <= 0 && activeEnemies() == 0 && stage == PLAY) {
    warnT = 2.6f;
    GameAudio::play(GameAudio::Siren);
  }
  if (warnT > 0) { warnT -= dt; if (warnT <= 0) startBoss(); }
  for (Enemy &e : enemies) if (e.active) updateEnemy(e, dt);
  updateBoss(dt);
  updateShots(dt);
  updateMissiles(dt);
  updateLaser(dt);
  updatePowers(dt);
  checkRams();
}

// ---- Drawing ---------------------------------------------------------------------------------
void drawButton(const TouchButton &b, const char *label, uint16_t fill, uint16_t edge = TFT_WHITE) {
  gameFrame.fillRoundRect(b.x, b.y, b.w, b.h, 8, fill);
  gameFrame.drawRoundRect(b.x, b.y, b.w, b.h, 8, edge);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawCentreString(label, b.x + b.w / 2, b.y + b.h / 2 - 7, 2);
}

void drawSky(int sky = sectorIndex) {
  GameGfx::gradient(0, 0, W, H, skyTop[sky], skyBottom[sky]);
  const uint16_t colors[3] = {rgb(73,73,109), rgb(146,146,182), TFT_WHITE};
  for (const Star &s : stars) {
    if (s.layer == 2) gameFrame.drawFastVLine(s.x, (int)s.y, 3, colors[2]);
    else gameFrame.drawPixel(s.x, (int)s.y, colors[s.layer]);
  }
  for (const Scenery &s : scenery) if (s.active) GameGfx::drawImage(*s.img, (int)s.x, (int)s.y);
}

void drawPlayer(uint32_t now) {
  if (!alive) return;
  if (invuln > 0 && (now / 70) % 2) return;  // Blinks while safe after a hit.
  // Engine flames flicker under the nozzles.
  const int flame = 4 + (now / 40) % 3;
  for (int side = -1; side <= 1; side += 2) {
    GameGfx::glow((int)px + side * 2, playerY + 15 + flame / 2, flame, rgb(255,146,0));
    gameFrame.fillRect((int)px + side * 2 - 1, playerY + 14, 2, flame, rgb(255,255,170));
  }
  const bool banking = fabsf(bank) > 0.35f;
  GameGfx::drawImage(banking ? Art::playerBank : Art::playerLevel, (int)px, playerY, bank < 0);
}

void drawEnemies(uint32_t now) {
  for (const Enemy &e : enemies) {
    if (!e.active) continue;
    // A lancer's charge is a flickering guide line; its beam a wide red column.
    if (e.type == LANCER && e.charge > 0 && (now / 80) % 2)
      gameFrame.drawFastVLine((int)e.x, (int)e.y + 18, H - (int)e.y, rgb(255,73,73));
    if (e.type == LANCER && e.beam > 0) {
      GameGfx::screenRect((int)e.x - 8, (int)e.y + 16, 17, H, rgb(255,0,0));
      gameFrame.fillRect((int)e.x - 3, (int)e.y + 16, 7, H, rgb(255,109,109));
      gameFrame.drawFastVLine((int)e.x, (int)e.y + 16, H, TFT_WHITE);
    }
    GameGfx::drawImage(*types[e.type].img, (int)e.x, (int)e.y);
    if (e.flash > 0) GameGfx::glow((int)e.x, (int)e.y, types[e.type].radius, TFT_WHITE);
  }
}

void drawBoss(uint32_t now) {
  if (!boss.active) return;
  const int bx = (int)boss.x, by = (int)boss.y;
  for (int side = -1; side <= 1; side += 2) {
    const int x = bx + side * 56;
    if (boss.beamCharge > 0) {
      // Warning lines and glowing cannons while the beams charge.
      if ((now / 80) % 2) gameFrame.drawFastVLine(x, by + 26, H, rgb(255,73,73));
      GameGfx::glow(x, by + 26, 6 + (int)((1.1f - boss.beamCharge) * 8), rgb(255,73,73));
    }
    if (boss.beamFire > 0) {
      GameGfx::screenRect(x - 9, by + 24, 19, H, rgb(255,0,85));
      gameFrame.fillRect(x - 4, by + 24, 9, H, rgb(255,109,182));
      gameFrame.fillRect(x - 1, by + 24, 3, H, TFT_WHITE);
    }
  }
  if (boss.dying && (now / 90) % 2) return;
  GameGfx::drawImage(Art::dreadnought, bx, by);
  if (boss.flash > 0) GameGfx::glow(bx, by - 6, 14, TFT_WHITE);
}

void drawShots(uint32_t now) {
  for (const Shot &s : shots) {
    if (!s.active) continue;
    gameFrame.fillRect((int)s.x - 1, (int)s.y - 4, 3, 8, rgb(0,219,255));
    gameFrame.drawFastVLine((int)s.x, (int)s.y - 3, 6, TFT_WHITE);
  }
  for (const Missile &m : missiles) if (m.active) GameGfx::drawImage(*myMissiles[dirIndex(m.angle)], (int)m.x, (int)m.y);
  for (const Missile &m : foeMissileList) if (m.active) GameGfx::drawImage(*foeMissiles[dirIndex(m.angle)], (int)m.x, (int)m.y);
  // Foe bullets pulse so they stand out.
  const uint16_t ring = (now / 100) % 2 ? rgb(255,73,182) : rgb(255,146,0);
  for (const Shot &s : foeShots) {
    if (!s.active) continue;
    gameFrame.fillCircle((int)s.x, (int)s.y, 3, ring);
    gameFrame.fillCircle((int)s.x, (int)s.y, 1, TFT_WHITE);
  }
}

void drawLaser(uint32_t now) {
  if (laserT <= 0 || !alive) return;
  const int x = (int)px, bottom = playerY - 16, wobble = (now / 40) % 2;
  GameGfx::screenRect(x - 11, hudH, 23, bottom - hudH, rgb(219,109,255));
  gameFrame.fillRect(x - 5 - wobble, hudH, 11 + wobble * 2, bottom - hudH, rgb(182,73,255));
  gameFrame.fillRect(x - 2, hudH, 5, bottom - hudH, TFT_WHITE);
  GameGfx::glow(x, bottom, 12, rgb(255,182,255));
}

void drawEffects() {
  for (const Boom &b : boomList) {
    if (!b.active) continue;
    const int f = min(5, (int)(b.t / 0.5f * 6));
    GameGfx::drawImageScaled(*booms[f], (int)b.x, (int)b.y, b.scale);
  }
  for (const PowerUp &p : powers) if (p.active) GameGfx::drawImage(*powerImages[p.kind], (int)p.x, (int)p.y);
}

void drawHud(uint32_t now) {
  gameFrame.fillRect(0, 0, W, hudH, rgb(0,0,36));
  gameFrame.drawFastHLine(0, hudH, W, rgb(0,73,146));
  char text[24];
  snprintf(text, sizeof(text), "%07lu", (unsigned long)score);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawString(text, 4, 0, 2);
  snprintf(text, sizeof(text), "SECTOR %d%s", sectorIndex + 1, loop ? "+" : "");
  gameFrame.setTextColor(rgb(0,219,255));
  gameFrame.drawCentreString(text, 150, 4, 1);
  // Spare ships, then the shield.
  for (int i = 0; i < lives - (alive ? 1 : 0) && i < 4; ++i) GameGfx::drawImageScaled(Art::playerLevel, 206 + i * 12, 8, 0.4f);
  for (int i = 0; i < maxHp; ++i) gameFrame.fillRect(258 + i * 8, 4, 6, 8, i < hp && alive ? rgb(0,219,109) : rgb(36,54,54));
  // Pause.
  gameFrame.fillRect(pauseButton.x + 8, 3, 3, 10, TFT_WHITE);
  gameFrame.fillRect(pauseButton.x + 15, 3, 3, 10, TFT_WHITE);
  // Boss health under the bar.
  if (boss.active && !boss.entering) {
    gameFrame.fillRect(60, hudH + 3, 200, 5, rgb(54,0,36));
    gameFrame.fillRect(60, hudH + 3, (int)(200 * boss.hp / boss.hpMax), 5, rgb(255,36,109));
  }
  // Weapon buttons along the bottom.
  const TouchButton &m = missileButton, &l = laserButton;
  gameFrame.fillRoundRect(m.x, m.y, m.w, m.h, 6, ammo ? rgb(146,36,0) : rgb(54,36,36));
  gameFrame.drawRoundRect(m.x, m.y, m.w, m.h, 6, rgb(255,146,73));
  snprintf(text, sizeof(text), "MSL x%d", ammo);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawCentreString(text, m.x + m.w / 2, m.y + 6, 1);
  const bool ready = laserMeter >= 100;
  gameFrame.fillRoundRect(l.x, l.y, l.w, l.h, 6, rgb(36,0,73));
  gameFrame.fillRoundRect(l.x, l.y, (int)(l.w * laserMeter / 100), l.h, 6, ready && (now / 150) % 2 ? rgb(255,146,255) : rgb(146,36,219));
  gameFrame.drawRoundRect(l.x, l.y, l.w, l.h, 6, rgb(219,146,255));
  gameFrame.drawCentreString(laserT > 0 ? "FIRING" : ready ? "LASER!" : "LASER", l.x + l.w / 2, l.y + 6, 1);
}

void banner(const char *big, const char *small, uint16_t color) {
  gameFrame.setTextColor(color);
  gameFrame.drawCentreString(big, W / 2, 84, 4);
  if (small) { gameFrame.setTextColor(TFT_WHITE); gameFrame.drawCentreString(small, W / 2, 112, 2); }
}

void drawTitleScreen(uint32_t now) {
  drawSky(0);
  drawBackButton(backButton);
  gameFrame.setFreeFont(FSSBO12);
  drawTitle("NOVA STRIKE", 34, rgb(0,219,255), rgb(0,36,146));
  gameFrame.setFreeFont(NULL);
  const int bob = (int)(sinf(now / 300.0f) * 3);
  GameGfx::glow(160, 128 + bob, 10, rgb(255,146,0));
  GameGfx::drawImageScaled(Art::playerLevel, 160, 104 + bob, 2.0f);
  GameGfx::drawImage(Art::dart, 70, 96 + (int)(sinf(now / 400.0f) * 5));
  GameGfx::drawImage(Art::raider, 250, 92 + (int)(cosf(now / 450.0f) * 5));
  drawButton(startButton, "START", rgb(0,109,170), rgb(0,219,255));
  char text[40];
  snprintf(text, sizeof(text), "BEST %lu", (unsigned long)best);
  gameFrame.setTextColor(COLOR_GOLD);
  gameFrame.drawCentreString(text, 160, 152, 2);
  gameFrame.setTextColor(rgb(182,182,219));
  gameFrame.drawCentreString("P0/P1 MOVE  P2 MISSILES  P3 LASER", 160, 212, 1);
  gameFrame.drawCentreString("OR DRAG TO STEER - THE GUNS FIRE BY THEMSELVES", 160, 224, 1);
  UiNavigation::draw();
}

void render(uint32_t now = millis()) {
  if (stage == TITLE) { drawTitleScreen(now); gameFrame.pushSprite(0, 0); return; }
  drawSky();
  drawEffects();
  drawEnemies(now);
  drawBoss(now);
  drawLaser(now);
  drawShots(now);
  drawPlayer(now);
  if (hurtFlash > 0) {
    gameFrame.drawRect(0, hudH, W, H - hudH, rgb(255,0,0));
    gameFrame.drawRect(1, hudH + 1, W - 2, H - hudH - 2, rgb(255,0,0));
  }
  drawHud(now);
  char line[40];
  if (stage == PLAY && sectorTime < 2.5f) {
    snprintf(line, sizeof(line), "SECTOR %d", sectorIndex + 1);
    banner(line, sectorNames[sectorIndex], rgb(0,219,255));
  } else if (warnT > 0 && (now / 250) % 2) banner("WARNING", "DREADNOUGHT APPROACHING", rgb(255,36,73));
  else if (stage == SECTOR_CLEAR) banner("SECTOR CLEAR!", "GET READY FOR THE NEXT ONE", COLOR_GOLD);
  if (stage == PAUSED) {
    GameGfx::darkenRect(0, hudH, W, H - hudH);
    banner("PAUSED", nullptr, TFT_WHITE);
    drawButton(resumeButton, "RESUME", rgb(0,109,170));
    drawButton(quitButton, "QUIT", rgb(146,0,85));
  } else if (stage == GAME_OVER) {
    GameGfx::darkenRect(0, hudH, W, H - hudH);
    banner("GAME OVER", nullptr, rgb(255,73,73));
    snprintf(line, sizeof(line), "SCORE %lu", (unsigned long)score);
    gameFrame.setTextColor(TFT_WHITE);
    gameFrame.drawCentreString(line, 160, 116, 2);
    snprintf(line, sizeof(line), newBest ? "NEW BEST!" : "BEST %lu", (unsigned long)best);
    gameFrame.setTextColor(COLOR_GOLD);
    gameFrame.drawCentreString(line, 160, 138, 2);
    drawButton(againButton, "AGAIN", rgb(0,109,170));
    drawButton(menuButton, "MENU", rgb(146,0,85));
  }
  UiNavigation::draw();
  gameFrame.pushSprite(0, 0);
}

// ---- Input ---------------------------------------------------------------------------------
int navItems(const TouchButton **items) {
  int n = 0;
  if (stage == TITLE) items[n++] = &startButton;
  else if (stage == PAUSED) { items[n++] = &resumeButton; items[n++] = &quitButton; }
  else if (stage == GAME_OVER) { items[n++] = &againButton; items[n++] = &menuButton; }
  return n;
}
const TouchButton *navBack() {
  if (stage == TITLE) return &backButton;
  if (stage == PAUSED) return &resumeButton;
  if (stage == GAME_OVER) return &menuButton;
  return nullptr;  // While flying, P3 is the laser.
}

void pause(uint32_t pausedFor) { lastFrame += pausedFor; }

void update(uint32_t now, bool touching, bool tapped, uint16_t x, uint16_t y, uint8_t held, uint8_t pressed) {
  pendingPresses |= pressed;
  if (stage == TITLE) {
    if (tapped && backButton.contains(x, y)) { drawGameList(); return; }
    if (tapped && startButton.contains(x, y)) { newGame(); lastFrame = now; return; }
    if (now - lastFrame >= 40) { const float dt = min(0.05f, (now - lastFrame) / 1000.0f); lastFrame = now; updateStars(dt); render(now); }
    return;
  }
  if (stage == PAUSED) {
    if (tapped && resumeButton.contains(x, y)) { stage = PLAY; lastFrame = now; GameAudio::play(GameAudio::Click); }
    else if (tapped && quitButton.contains(x, y)) { stage = TITLE; GameAudio::play(GameAudio::Click); }
    if (tapped || now - lastFrame >= 200) { if (stage == PAUSED) lastFrame = now; render(now); }
    pendingPresses = 0;
    return;
  }
  if (stage == GAME_OVER) {
    if (tapped && againButton.contains(x, y)) { newGame(); lastFrame = now; GameAudio::play(GameAudio::Click); return; }
    if (tapped && menuButton.contains(x, y)) { stage = TITLE; GameAudio::play(GameAudio::Click); render(now); return; }
  }
  if (stage == PLAY || stage == SECTOR_CLEAR) {
    if (tapped && pauseButton.contains(x, y)) { stage = PAUSED; GameAudio::play(GameAudio::Click); render(now); return; }
    if ((held & 3) == 3 && (pendingPresses & 3)) { stage = PAUSED; pendingPresses = 0; GameAudio::play(GameAudio::Click); render(now); return; }
  }
  if (now - lastFrame < 25) return;
  const float dt = min(0.05f, (now - lastFrame) / 1000.0f);
  lastFrame = now;
  if (stage == PLAY || stage == SECTOR_CLEAR) {
    // Weapons: buttons or the on-screen pads.
    if ((pendingPresses & 4) || (tapped && missileButton.contains(x, y))) launchMissiles();
    if (((pendingPresses & 8) || (tapped && laserButton.contains(x, y))) && laserMeter >= 100 && alive && laserT <= 0) {
      laserMeter = 0; laserT = laserTime;
      GameAudio::play(GameAudio::Sword);
    }
  }
  pendingPresses = 0;
  if (stage != GAME_OVER) step(dt, touching, x, y, held);
  else { updateStars(dt); for (Boom &b : boomList) if (b.active && (b.t += dt) >= 0.5f) b.active = false; }
  render(now);
}

void setupStars() {
  for (int i = 0; i < (int)(sizeof(stars) / sizeof(stars[0])); ++i)
    stars[i] = {(int16_t)random(W), (float)random(hudH, H), (uint8_t)(i % 3)};
}
} // namespace NovaStrike

void beginNovaStrike() {
  GameAudio::stop();
  GameAudio::play(GameAudio::Click);
  gameState = NOVA_STRIKE;
  NovaStrike::loadBest();
  NovaStrike::setupStars();
  // A game in progress comes back paused.
  if (NovaStrike::stage == NovaStrike::PLAY || NovaStrike::stage == NovaStrike::SECTOR_CLEAR) NovaStrike::stage = NovaStrike::PAUSED;
  NovaStrike::lastFrame = millis();
  NovaStrike::render();
}
