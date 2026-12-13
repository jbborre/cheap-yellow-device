#pragma once
#include "GameAudio.h"
#include "DamageLed.h"
#include "GameGfx.h"
#include "art/BlackKnightArt.h"
#include "NetLink.h"
#include <math.h>

// Secret side-scrolling brawler, unlocked by holding all four buttons on the
// home screen. Enemies attack in waves that lock the screen until cleared,
// then a boss waits at the end. Everyone fights on one walking plane.
// Level 1: pirates and Davy Jones on a shipwreck.
// Level 2: crowbar thugs and Brock on a run-down city street.
// Landing hits fills a super meter; pressing P2 and P3 together then fires
// the hero's own super move.
// CO-OP: two consoles fight side by side, each with its own hero. The host
// runs the fight; enemies go after the nearest hero, a knocked-down hero gets
// back up when the wave is cleared, and the team loses only if both are down.
// HARD MODE (co-op only) toughens the shipwreck: pirates hit 1 harder, every
// wave has one more of them, and Iron Hook joins the last wave and comes back
// for the Davy Jones fight. Every 3 seconds he marks two red spots, then his
// chained hooks smash down there for 2 damage.
namespace BlackKnight {
using GameGfx::rgb;
enum Stage { SELECT, ACTIVE, VICTORY, DEFEAT, LOBBY };
enum Hero { KNIGHT, ECLIPSE, SPADE };
struct HeroStats {
  const char *name; int health; float speed, punchReach, kickReach, punchCooldown, kickCooldown;
};
const HeroStats heroes[3] = {
  {"BLACK KNIGHT", 12, 72, 40, 40, 0.34f, 0.50f}, // Sword swings reach farther.
  {"ECLIPSE",      10, 86, 30, 40, 0.26f, 0.44f},
  {"SPADE",         8, 100, 28, 44, 0.20f, 0.36f}, // Fastest karate.
};
// Supers: the Black Knight sends a sword shockwave along the floor, Eclipse
// blacks out the sun and stuns everyone nearby, and Spade dashes through
// enemies with a flurry of kicks.
const char *const superNames[3] = {"DARK CLEAVE", "TOTAL ECLIPSE", "ACE FLURRY"};
constexpr float superNeed = 6;        // Landed hits to fill the meter.
constexpr float comboWindow = 0.07f;  // P2 and P3 count as together within this.
const TouchButton heroCards[3] = {{5,38,100,198},{110,38,100,198},{215,38,100,198}};
const TouchButton exitButton = {5, 4, 52, 26};
const TouchButton retryButton = {40, 158, 112, 38};
const TouchButton menuButton = {168, 158, 112, 38};

constexpr int floorY = 206;           // Feet of everyone on the deck.
constexpr float levelEnd = 1800;
constexpr float arenaStart = levelEnd - 320;
constexpr int waveCount = 4;
const float waveAt[waveCount] = {260, 620, 980, 1340};
const int waveSize[waveCount] = {3, 4, 5, 6};
constexpr int maxEnemies = 6, maxAlive = 3, maxSparks = 4;
constexpr float superWindup = 1.5f, superRadius = 52;
// Brock flashes red, then charges across the street until he hits a wall
// or runs a little past where the player stood.
constexpr float brockFlash = 1.2f, brockDashSpeed = 260, brockOvershoot = 60;
constexpr int levelCount = 2;
// Iron Hook, the hard-mode mini boss.
constexpr int hookMaxHp = 8;
constexpr float hookEvery = 3.0f, hookWarn = 1.3f, hookSpotRadius = 24, hookSlamTime = 0.4f;


Stage stage = SELECT;
int hero = KNIGHT;   // This console's pick; -1 while choosing in co-op.
int level = 0;
bool hard = false;   // Hard mode, chosen on the co-op hero screen.
int bossMaxHp() { return level ? 12 : 10; }
bool hardShip() { return hard && level == 0; }
uint32_t lastFrame = 0;
float camera = 0, shake = 0, banner = 0, goTimer = 0, endTimer = 0;
int kos = 0;
// Button presses last one loop; hold them until the next 30 fps game step.
uint8_t pendingPresses = 0;

constexpr int maxPlayers = 2;
struct Player {
  float x; int facing, hp; float immunity, attackAnim, cooldown, walk; int attackKind; bool moving;
  int hero;
  float superMeter, superTime, superX, superBanner, bufferTime;
  int superDir;
  uint8_t attackBuffer;                     // P2/P3 presses waiting to see if both come.
  bool superHit[maxEnemies], superHitBoss, superHitHook;  // Each super hits a foe once.
} players[maxPlayers];
int playerCount = 1, localIndex = 0;

// Co-op on two consoles: the host runs the fight. The other console sends its
// buttons and draws the snapshots the host sends back.
bool coop = false, coopClient = false;
int partnerHero = -1;                   // The other console's pick, once known.
uint8_t remoteHeld = 0, remotePressed = 0, remoteCounts[2] = {0, 0};
uint8_t inputCounts[2] = {0, 0};        // P2 and P3 presses so far, on the client.
uint32_t lastInputSent = 0;

struct Enemy {
  float x, vx; int hp; uint8_t type; float windup, rest, stun, flash, dying, walk; int facing; bool active, moving;
} enemies[maxEnemies];

struct Boss {
  float x, startX, lift; int hp, facing; float windup, rest, stun, flash, superTimer, charge, superX, slamFx, dying, walk, dash, daze;
  bool active, moving;
} boss;

struct Hook {
  float x, walk, flash, stun, dying, timer, warn, slamFx, spot[2]; int hp, facing; bool active, moving;
} hook;
bool bossDown = false;  // The boss is beaten; Iron Hook may still be standing.

int wave = 0, spawned = 0;
bool waveActive = false;
float spawnTimer = 0;

struct Spark { float x, y, t; } sparks[maxSparks];

// Sounds play here and, in co-op, ride along in the next snapshot.
uint8_t soundQueue[3];
int soundCount = 0;
void sfx(GameAudio::Effect e) {
  GameAudio::play(e);
  if (coop && !coopClient && soundCount < 3) soundQueue[soundCount++] = e;
}

bool alive(const Player &p) { return p.hp > 0; }
// The standing hero closest to x, or null when everyone is down.
Player *nearest(float x) {
  Player *best = nullptr;
  for (int i = 0; i < playerCount; ++i) {
    Player &p = players[i];
    if (alive(p) && (!best || fabsf(p.x - x) < fabsf(best->x - x))) best = &p;
  }
  return best;
}


// ---- Drawing ----------------------------------------------------------------
// Fighters and scenery are pre-rendered images from include/art/BlackKnightArt.h
// (made by tools/art). Every frame faces right and is flipped to face left.
using GameGfx::Image;
namespace Art = BlackKnightArt;
enum Pose { IDLE, PUNCH, KICK, WINDUP, HURT, RAISE, DASH };
struct Frames { const Image *idle, *walk1, *walk2, *punch, *kick, *windup, *raise, *hurt, *dash; };
const Frames heroFrames[3] = {
  {&Art::knightIdle, &Art::knightWalk1, &Art::knightWalk2, &Art::knightPunch, &Art::knightKick},
  {&Art::eclipseIdle, &Art::eclipseWalk1, &Art::eclipseWalk2, &Art::eclipsePunch, &Art::eclipseKick},
  {&Art::spadeIdle, &Art::spadeWalk1, &Art::spadeWalk2, &Art::spadePunch, &Art::spadeKick},
};
const Frames pirateFrames = {&Art::pirateIdle, &Art::pirateWalk1, &Art::pirateWalk2, nullptr, nullptr, &Art::pirateWindup, nullptr, &Art::pirateHurt};
const Frames bruteFrames = {&Art::bruteIdle, &Art::bruteWalk1, &Art::bruteWalk2, nullptr, nullptr, &Art::bruteWindup, nullptr, &Art::bruteHurt};
const Frames captainFrames = {&Art::captainIdle, &Art::captainWalk1, &Art::captainWalk2, nullptr, nullptr, &Art::captainWindup, &Art::captainRaise, &Art::captainHurt};
const Frames thugFrames = {&Art::thugIdle, &Art::thugWalk1, &Art::thugWalk2, nullptr, nullptr, &Art::thugWindup, nullptr, &Art::thugHurt};
const Frames bigThugFrames = {&Art::bigThugIdle, &Art::bigThugWalk1, &Art::bigThugWalk2, nullptr, nullptr, &Art::bigThugWindup, nullptr, &Art::bigThugHurt};
const Frames brockFrames = {&Art::brockIdle, &Art::brockWalk1, &Art::brockWalk2, nullptr, nullptr, &Art::brockWindup, nullptr, &Art::brockHurt, &Art::brockDash};
const Frames hookFrames = {&Art::hookIdle, &Art::hookWalk1, &Art::hookWalk2, nullptr, nullptr, nullptr, &Art::hookRaise, &Art::hookHurt};

// An action pose if the character has one, otherwise standing or a walk step.
const Image &frameFor(const Frames &f, Pose pose, float walk, bool moving) {
  const Image *const action[] = {nullptr, f.punch, f.kick, f.windup, f.hurt, f.raise, f.dash};
  if (action[pose]) return *action[pose];
  if (!moving) return *f.idle;
  switch (((int)(walk / (PI / 2))) & 3) {  // Step, pass, other step, pass.
    case 0: return *f.walk1;
    case 2: return *f.walk2;
    default: return *f.idle;
  }
}

void drawFigure(const Image &img, int x, int foot, int d, float s = 1.0f) {
  if (s == 1.0f) GameGfx::drawImage(img, x, foot, d < 0);
  else GameGfx::drawImageScaled(img, x, foot, s, d < 0);
}

void shadow(int x, int f, float s) { GameGfx::darkenEllipse(x, f + 1, (int)(14 * s), max(2, (int)(3 * s))); }

void starDot(int x, int y, uint16_t c) {
  gameFrame.drawFastHLine(x - 2, y, 5, c);
  gameFrame.drawFastVLine(x, y - 2, 5, c);
}

void hitFlash(int x, int f, float s) {
  GameGfx::screenRect(x - (int)(13 * s), f - (int)(58 * s), (int)(26 * s), (int)(58 * s), TFT_WHITE);
}

void drawHero(int which, int x, int f, int d, float walk, Pose pose, float s = 1.0f, bool moving = false) {
  shadow(x, f, s);
  drawFigure(frameFor(heroFrames[which], pose, walk, moving), x, f, d, s);
}

void drawEnemy(const Enemy &e, int x) {
  const bool big = e.type == 1;
  const float s = big ? (level ? 1.3f : 1.25f) : 1.0f;
  const Frames &f = level ? (big ? bigThugFrames : thugFrames) : (big ? bruteFrames : pirateFrames);
  const Pose pose = e.dying > 0 || e.stun > 0 ? HURT : e.windup > 0 ? WINDUP : IDLE;
  shadow(x, floorY, s);
  drawFigure(frameFor(f, pose, e.walk, e.moving), x, floorY, e.facing);
  if (e.flash > 0) hitFlash(x, floorY, s);
}

// Davy Jones, the ghost captain.
void drawBoss(int x) {
  const float s = 1.55f;
  const Pose pose = boss.dying > 0 ? HURT : boss.charge > 0 ? RAISE : boss.windup > 0 ? WINDUP : IDLE;
  const int lift = (int)boss.lift;
  shadow(x, floorY, s * max(0.4f, 1 - lift / 120.0f));
  drawFigure(frameFor(captainFrames, pose, boss.walk, boss.moving), x, floorY - lift, boss.facing);
  if (boss.flash > 0) hitFlash(x, floorY - lift, s);
}

// Iron Hook raises his hook while his red spots are showing.
void drawHookBoss(int x, uint32_t now) {
  const float s = 1.4f;
  const Pose pose = hook.dying > 0 || hook.stun > 0 ? HURT : hook.warn > 0 ? RAISE : IDLE;
  shadow(x, floorY, s);
  drawFigure(frameFor(hookFrames, pose, hook.walk, hook.moving), x, floorY, hook.facing);
  if (hook.warn > 0 && (now / 120) % 2) GameGfx::glow(x + hook.facing * 8, floorY - 92, 14, rgb(255,0,0));
  if (hook.flash > 0) hitFlash(x, floorY, s);
}

// A big steel J hook hanging from a chain, its bottom at (x, y).
void drawDropHook(int x, int y) {
  const uint16_t steel = rgb(182,182,219), dark = rgb(109,109,146);
  for (int cy = y - 34; cy > 32; cy -= 6) gameFrame.drawEllipse(x + 8, cy, 2, 3, dark);  // Chain.
  gameFrame.fillRect(x + 6, y - 30, 5, 22, steel);                                       // Shank.
  for (int a = 0; a <= 180; a += 10) {                                                     // The curve.
    const float r = a * PI / 180;
    gameFrame.fillCircle(x + (int)(8 * cosf(r)), y - 8 + (int)(8 * sinf(r)), 2, a > 60 && a < 120 ? TFT_WHITE : steel);
  }
  gameFrame.fillTriangle(x - 12, y - 6, x - 4, y - 6, x - 8, y - 17, steel);              // Point.
}

void drawBrock(int x, uint32_t now) {
  const float s = 1.55f;
  const int d = boss.facing;
  const bool dashing = boss.dash > 0;
  if (dashing) {
    // Speed lines and kicked-up dust behind the charge.
    for (int i = 0; i < 4; ++i)
      gameFrame.drawFastHLine(x - d * (int)((24 + i * 5) * s) - (d > 0 ? (int)(16 * s) : 0), floorY - (int)((14 + i * 11) * s), (int)(16 * s), rgb(219,219,219));
    for (int i = 0; i < 3; ++i)
      gameFrame.fillCircle(x - d * (int)((14 + i * 9) * s), floorY - (int)((2 + i) * s), (int)((4 - i) * s), rgb(146,146,146));
  }
  const Pose pose = boss.dying > 0 ? HURT : dashing ? DASH : boss.charge > 0 || boss.windup > 0 ? WINDUP : IDLE;
  shadow(x, floorY, s);
  drawFigure(frameFor(brockFrames, pose, boss.walk, boss.moving), x, floorY, d);
  // Stars circling his head after he slams into a wall.
  if (boss.daze > 0) {
    const int hx = x + d * (int)(2 * s), hy = floorY - (int)(52 * s);
    for (int i = 0; i < 3; ++i) {
      const float a = now / 150.0f + i * 2.09f;
      starDot(hx + (int)(cosf(a) * 11 * s), hy - (int)(12 * s) + (int)(sinf(a) * 3 * s), rgb(255,255,0));
    }
  }
  // The tell for his charge: he flashes red.
  if (boss.charge > 0 && (now / 100) % 2) {
    GameGfx::glow(x, floorY - (int)(30 * s), (int)(40 * s), rgb(255,0,0));
    GameGfx::screenRect(x - (int)(14 * s), floorY - (int)(60 * s), (int)(28 * s), (int)(60 * s), rgb(255,0,0));
  }
  if (boss.flash > 0) hitFlash(x, floorY, s);
}

// ---- Shipwreck backdrop ----------------------------------------------------
void drawShip(int cam, uint32_t now) {
  GameGfx::drawImage(Art::shipSky, -(int)(cam * 80 / levelEnd), 32);
  // Moonlit wave glints drifting over the sea.
  for (int y = 134; y < 156; y += 6)
    for (int x = -((cam / 3 + (int)(now / 40)) % 32); x < 320; x += 32)
      gameFrame.drawFastHLine(x + (y % 12), y, 6, rgb(73,109,170));
  const int masts[] = {150, 700, 1200};
  for (int m : masts) if (m - cam > -80 && m - cam < 420) GameGfx::drawImage(Art::shipMast, m - cam, 166);
  GameGfx::drawStrip(Art::shipRailing, 148, cam);
  GameGfx::drawStrip(Art::shipDeck, 166, cam);
  const int holes[] = {420, 910, 1270};
  for (int h : holes) if (h - cam > -40 && h - cam < 360) GameGfx::drawImage(Art::shipHole, h - cam, 184);
  // Props sit behind the fighting line.
  const int barrels[] = {320, 560, 1050, 1420}, cannons[] = {480, 860}, crates[] = {760, 1150};
  for (int b : barrels) if (b - cam > -20 && b - cam < 340) GameGfx::drawImage(Art::shipBarrel, b - cam, 186);
  for (int c : cannons) if (c - cam > -30 && c - cam < 350) GameGfx::drawImage(Art::shipCannon, c - cam, 186);
  for (int c : crates) if (c - cam > -20 && c - cam < 340) GameGfx::drawImage(Art::shipCrate, c - cam, 186);
  // Captain's quarters: ship's wheel and lanterns at the stern.
  if (cam > arenaStart - 340) {
    GameGfx::drawImage(Art::shipWheel, 1700 - cam, 176);
    const int lamps[] = {1520, 1780};
    for (int l : lamps) {
      GameGfx::glow(l - cam, 110, 16, rgb(255,182,0));
      GameGfx::drawImage(Art::shipLantern, l - cam, 168);
    }
  }
}

// ---- Run-down city backdrop ---------------------------------------------------
constexpr int streetTop = 166;
const Image *const cityBuildings[] = {
  &Art::cityBuilding0, &Art::cityBuilding1, &Art::cityBuilding2, &Art::cityBuilding3, &Art::cityBuilding4, &Art::cityBuilding5,
  &Art::cityBuilding1, &Art::cityBuilding0, &Art::cityBuilding3, &Art::cityBuilding2, &Art::cityBuilding4, &Art::cityBuildingBrock,
};

void drawCity(int cam, uint32_t now) {
  GameGfx::drawImage(Art::citySky, -(int)(cam * 80 / levelEnd), 32);
  // Buildings stand side by side with narrow alleys between them; Brock's is last.
  int bx = -40;
  for (const Image *b : cityBuildings) {
    const int w = b->w - 6;
    if (bx + w - cam > -10 && bx - cam < 330) GameGfx::drawImage(*b, bx - cam, streetTop);
    bx += w + 10;
  }
  GameGfx::drawStrip(Art::cityStreet, streetTop, cam);
  const int potholes[] = {380, 820, 1260};
  for (int p : potholes) if (p - cam > -30 && p - cam < 350) GameGfx::drawImage(Art::cityPothole, p - cam, 214);
  // Props sit on the sidewalk behind the fighting line.
  const int lamps[] = {240, 690, 1140, 1520};
  for (int i = 0; i < 4; ++i) {
    const int x = lamps[i] - cam;
    if (x < -40 || x > 360) continue;
    if (i % 2) { GameGfx::drawImage(Art::cityLampBroken, x, streetTop + 8); continue; }
    const bool on = (now / 60 + lamps[i]) % 23 > 3;  // Buzzing, flickering bulb.
    if (on) GameGfx::glow(x + 15, 94, 22, rgb(255,219,109));
    GameGfx::drawImage(on ? Art::cityLampOn : Art::cityLampOff, x, streetTop + 8);
  }
  const int cans[] = {330, 780, 1240}, barrels[] = {520, 1000, 1560, 1760};
  for (int c : cans) if (c - cam > -30 && c - cam < 350) GameGfx::drawImage(Art::cityTrashCan, c - cam, streetTop + 12);
  const Image *const flames[3] = {&Art::cityFireBarrel0, &Art::cityFireBarrel1, &Art::cityFireBarrel2};
  for (int b : barrels) {
    const int x = b - cam;
    if (x < -40 || x > 360) continue;
    GameGfx::glow(x, streetTop - 18, 26, rgb(255,146,0));
    GameGfx::drawImage(*flames[(now / 110 + b) % 3], x, streetTop + 12);
  }
}

// ---- Screens --------------------------------------------------------------
const TouchButton coopButton = {232, 4, 84, 24};
const TouchButton hardButton = {232, 4, 84, 24};  // Same spot, once in co-op.

void header(const char *title) {
  GameGfx::gradient(0, 0, 320, 32, rgb(36,0,0), rgb(0,0,0));
  gameFrame.drawFastHLine(0, 31, 320, rgb(146,0,0));
  gameFrame.fillRoundRect(exitButton.x, exitButton.y, exitButton.w, exitButton.h - 3, 5, rgb(73,0,0));
  gameFrame.drawRoundRect(exitButton.x, exitButton.y, exitButton.w, exitButton.h - 3, 5, TFT_WHITE);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawString("BACK", 13, 8, 2);
  if (title) {
    gameFrame.setTextColor(rgb(255,36,0));
    gameFrame.drawCentreString(title, coop ? 144 : 150, 8, 2);
  }
}

void statBar(int x, int y, const char *label, float value, float most, uint16_t color, int w) {
  gameFrame.setTextColor(rgb(182,182,170));
  gameFrame.drawString(label, x, y, 1);
  gameFrame.drawRect(x, y + 10, w, 7, rgb(109,73,73));
  gameFrame.fillRect(x + 1, y + 11, (int)((w - 2) * value / most), 5, color);
}

void renderSelect() {
  GameGfx::gradient(0, 32, 320, 208, rgb(36,0,0), rgb(0,0,0));
  header(coop ? "CO-OP: PICK A HERO" : "BLACK KNIGHT");
  if (!coop) {
    // Two consoles fight side by side.
    gameFrame.fillRoundRect(coopButton.x, coopButton.y, coopButton.w, coopButton.h, 6, rgb(109,0,109));
    gameFrame.drawRoundRect(coopButton.x, coopButton.y, coopButton.w, coopButton.h, 6, TFT_WHITE);
    gameFrame.setTextColor(TFT_WHITE);
    gameFrame.drawCentreString("CO-OP", coopButton.x + coopButton.w / 2, coopButton.y + 4, 2);
  } else {
    // Either player can switch hard mode on or off before the fight.
    const TouchButton &b = hardButton;
    gameFrame.fillRoundRect(b.x, b.y, b.w, b.h, 6, hard ? rgb(219,0,0) : rgb(54,18,18));
    gameFrame.drawRoundRect(b.x, b.y, b.w, b.h, 6, hard ? rgb(255,219,0) : rgb(146,109,109));
    gameFrame.drawRect(b.x + 5, b.y + 7, 10, 10, TFT_WHITE);
    if (hard) gameFrame.fillRect(b.x + 7, b.y + 9, 6, 6, rgb(255,219,0));
    gameFrame.setTextColor(hard ? TFT_WHITE : rgb(182,146,146));
    gameFrame.drawCentreString("HARD MODE", b.x + 49, b.y + 4, 2);
  }
  for (int i = 0; i < 3; ++i) {
    const TouchButton &b = heroCards[i];
    const HeroStats &h = heroes[i];
    const int cx = b.x + b.w / 2;
    const bool mine = coop && hero == i, partners = coop && partnerHero == i;
    gameFrame.fillRoundRect(b.x, b.y, b.w, b.h, 10, rgb(36,0,36));
    gameFrame.drawRoundRect(b.x, b.y, b.w, b.h, 10, mine ? rgb(255,219,0) : partners ? rgb(0,219,255) : rgb(146,0,0));
    if (mine) gameFrame.drawRoundRect(b.x + 1, b.y + 1, b.w - 2, b.h - 2, 9, rgb(255,219,0));
    GameGfx::glow(cx, b.y + 52, 34, rgb(109,0,36));
    drawHero(i, cx, b.y + 88, 1, 0, IDLE, 1.15f);
    gameFrame.setTextColor(TFT_WHITE);
    gameFrame.drawCentreString(h.name, cx, b.y + 96, 2);
    statBar(b.x + 8, b.y + 115, "HEALTH", h.health, 12, rgb(255,36,85), b.w - 16);
    statBar(b.x + 8, b.y + 132, "SPEED", h.speed, 100, rgb(0,219,255), b.w - 16);
    statBar(b.x + 8, b.y + 149, "REACH", h.punchReach, 40, rgb(255,182,0), b.w - 16);
    gameFrame.setTextColor(rgb(219,109,255));
    gameFrame.drawCentreString(superNames[i], cx, b.y + 172, 1);
    gameFrame.setTextColor(mine ? rgb(255,219,0) : partners ? rgb(0,219,255) : rgb(255,219,85));
    gameFrame.drawCentreString(mine ? (partnerHero < 0 ? "WAITING FOR PARTNER" : "YOU") : partners ? "PARTNER" : "TAP TO FIGHT", cx, b.y + 186, 1);
  }
  if (coop && NetLink::lost()) NetLink::drawLost();
  UiNavigation::draw();
  gameFrame.pushSprite(0, 0);
}

void drawHearts(const Player &p, int x, int y, int w, int h, int gap) {
  for (int i = 0; i < heroes[p.hero].health; ++i)
    gameFrame.fillRect(x + i * gap, y, w, h, i < p.hp ? rgb(255,36,85) : rgb(73,36,36));
}

void drawMeter(const Player &p, int x, int y, int w, int h) {
  // It flashes once the super is ready.
  const bool ready = p.superMeter >= superNeed;
  gameFrame.fillRect(x, y, w, h, rgb(36,0,73));
  gameFrame.fillRect(x, y, (int)(w * p.superMeter / superNeed), h,
                     ready ? ((millis() / 150) % 2 ? rgb(255,219,0) : TFT_WHITE) : rgb(182,73,255));
}

void hud() {
  header(nullptr);
  const Player &me = players[localIndex];
  char label[32];
  snprintf(label, sizeof(label), coop ? "%s (YOU)" : "%s", heroes[me.hero].name);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawString(label, 64, 4, 1);
  drawHearts(me, 64, 15, 7, 9, 9);
  drawMeter(me, 64, 26, 106, 4);
  if (boss.active) {
    gameFrame.setTextColor(level ? rgb(255,109,109) : rgb(146,255,255));
    gameFrame.drawRightString(level ? "BROCK" : "DAVY JONES", 314, 4, 1);
    const int x0 = 316 - bossMaxHp() * 9;
    for (int i = 0; i < bossMaxHp(); ++i)
      gameFrame.fillRect(x0 + i * 9, 15, 7, 9, i < boss.hp ? (level ? rgb(255,73,36) : rgb(73,219,146)) : (level ? rgb(73,36,36) : rgb(36,73,73)));
  } else {
    char text[24];
    snprintf(text, sizeof(text), "KOs %d", kos);
    gameFrame.setTextColor(rgb(255,219,85));
    gameFrame.drawRightString(level ? "CITY STREETS" : hard ? "SHIPWRECK - HARD" : "SHIPWRECK", 314, 4, 1);
    gameFrame.drawRightString(text, 314, 16, 1);
  }
  // Iron Hook's health, under the header.
  if (hook.active) {
    GameGfx::darkenRect(198, 33, 122, 12);
    gameFrame.setTextColor(rgb(182,182,255));
    gameFrame.drawString("IRON HOOK", 202, 35, 1);
    for (int i = 0; i < hookMaxHp; ++i)
      gameFrame.fillRect(258 + i * 7, 35, 5, 8, i < hook.hp ? rgb(182,182,255) : rgb(36,36,73));
  }
  // The partner's status runs along the bottom.
  if (playerCount > 1) {
    const Player &pal = players[1 - localIndex];
    GameGfx::darkenRect(0, 226, 320, 14);
    snprintf(label, sizeof(label), alive(pal) ? "PARTNER: %s" : "%s IS DOWN!", heroes[pal.hero].name);
    gameFrame.setTextColor(alive(pal) ? rgb(0,219,255) : rgb(255,73,85));
    gameFrame.drawString(label, 4, 229, 1);
    drawHearts(pal, 130, 229, 6, 6, 7);
    drawMeter(pal, 222, 230, 92, 4);
  }
}

// A spade suit, used for Spade's super.
void spadeMark(int x, int y, int r, uint16_t c) {
  gameFrame.fillCircle(x - r / 2, y, r / 2 + 1, c);
  gameFrame.fillCircle(x + r / 2, y, r / 2 + 1, c);
  gameFrame.fillTriangle(x - r, y - 1, x + r, y - 1, x, y - r - r / 2, c);
  gameFrame.fillTriangle(x, y, x - r / 2, y + r + 1, x + r / 2, y + r + 1, c);
}

// Super effects drawn behind the hero.
void drawSuperBehind(const Player &p, int cam, uint32_t now) {
  if (p.superTime <= 0) return;
  const int px = (int)p.x - cam;
  if (p.hero == ECLIPSE) {
    // A black sun with a blazing corona above the hero, and a shadow ring
    // racing out along the floor.
    const int sy = 76;
    GameGfx::glow(px, sy, 34, rgb(255,219,0));
    gameFrame.drawCircle(px, sy, 19, rgb(255,255,170));
    gameFrame.fillCircle(px, sy, 17, TFT_BLACK);
    const int r = (int)((1.0f - p.superTime) * 260) + 12;
    gameFrame.drawEllipse(px, floorY, r, r / 6 + 2, rgb(219,109,255));
    gameFrame.drawEllipse(px, floorY, r + 2, r / 6 + 3, rgb(255,219,0));
  } else if (p.hero == SPADE) {
    // Speed lines and fading spades trailing the dash.
    for (int i = 0; i < 5; ++i)
      gameFrame.drawFastHLine(px - p.superDir * (20 + i * 9) - (p.superDir > 0 ? 24 : 0), floorY - 10 - i * 9, 24, rgb(219,219,219));
    for (int i = 1; i <= 3; ++i)
      spadeMark(px - p.superDir * i * 18, floorY - 30 - (int)(sinf(now / 60.0f + i) * 6), 7 - i, i == 1 ? rgb(255,36,85) : rgb(146,0,36));
  }
}

// Super effects drawn over everyone.
void drawSuperFront(const Player &p, int cam, uint32_t now) {
  if (p.superTime <= 0 || p.hero != KNIGHT) return;
  // Dark Cleave: a tall crescent of purple sword energy sliding along the deck.
  const int x = (int)p.superX - cam, y = floorY - 30;
  GameGfx::glow(x, y, 34, rgb(146,0,255));
  for (int k = 0; k < 4; ++k)
    gameFrame.drawEllipse(x - p.superDir * k * 3, y, 9 - k * 2, 32 - k * 3,
                          k == 0 ? TFT_WHITE : k == 1 ? rgb(219,146,255) : rgb(146,36,255));
  for (int i = 0; i < 4; ++i)
    gameFrame.fillRect(x - p.superDir * (14 + i * 10), floorY - 4 - (int)((now / 30 + i * 7) % 12), 3, 3, rgb(182,109,255));
}

void renderLevel(uint32_t now) {
  const int cam = (int)camera + (shake > 0 ? random(-4, 5) : 0);
  if (level) drawCity(cam, now);
  else drawShip(cam, now);
  // Red target circle for the boss's sword slam.
  if (!level && boss.active && boss.charge > 0) {
    const int cx = (int)boss.superX - cam;
    GameGfx::darkenEllipse(cx, floorY, (int)superRadius, 11);
    const bool pulse = (now / 120) % 2;
    gameFrame.drawEllipse(cx, floorY, (int)superRadius, 11, rgb(255,0,0));
    gameFrame.drawEllipse(cx, floorY, (int)superRadius - 1, 10, pulse ? rgb(255,73,0) : rgb(255,0,0));
    gameFrame.drawEllipse(cx, floorY, (int)(superRadius * (1 - boss.charge / superWindup)), 5, rgb(255,73,85));
  }
  // Iron Hook's two red spots, then his hooks smashing down onto them.
  if (hook.active && hook.warn > 0)
    for (float spot : hook.spot) {
      const int cx = (int)spot - cam, r = (int)hookSpotRadius;
      GameGfx::darkenEllipse(cx, floorY, r, 8);
      gameFrame.fillEllipse(cx, floorY, r - 4, 5, (now / 120) % 2 ? rgb(219,0,0) : rgb(146,0,0));
      gameFrame.drawEllipse(cx, floorY, r, 8, rgb(255,36,36));
      gameFrame.drawEllipse(cx, floorY, (int)(r * hook.warn / hookWarn) + 2, 3, rgb(255,182,182));
      if (hook.warn < 0.25f) drawDropHook(cx, floorY - (int)(hook.warn / 0.25f * 170));  // Falling...
    }
  if (hook.slamFx > 0)
    for (float spot : hook.spot) {
      const int cx = (int)spot - cam;
      drawDropHook(cx, floorY);  // ...and smashed into the deck.
      const int r = (int)((hookSlamTime - hook.slamFx) * 90) + 8;
      gameFrame.drawEllipse(cx, floorY, r, r / 5 + 2, rgb(255,182,0));
    }
  if (boss.slamFx > 0) {
    const int cx = (int)boss.superX - cam, r = (int)((0.5f - boss.slamFx) * 180) + 10;
    gameFrame.drawEllipse(cx, floorY, r, r / 5 + 2, rgb(255,182,0));
    gameFrame.drawEllipse(cx, floorY, r + 3, r / 5 + 3, TFT_WHITE);
    for (int i = 0; i < 6; ++i)
      gameFrame.fillRect(cx - 40 + i * 16, floorY - 10 - (int)(boss.slamFx * 60 * ((i % 3) + 1)), 4, 4, rgb(182,146,73));
  }
  // Total Eclipse: the street goes dark while the fighters stay lit.
  for (int i = 0; i < playerCount; ++i)
    if (players[i].hero == ECLIPSE && players[i].superTime > 0) { GameGfx::darkenRect(0, 32, 320, 208); break; }
  if (boss.active && (boss.dying <= 0 || (now / 80) % 2)) {
    if (level) drawBrock((int)boss.x - cam, now);
    else drawBoss((int)boss.x - cam);
  }
  if (hook.active && (hook.dying <= 0 || (now / 80) % 2)) drawHookBoss((int)hook.x - cam, now);
  for (const Enemy &e : enemies)
    if (e.active && (e.dying <= 0 || (now / 60) % 2)) {
      drawEnemy(e, (int)e.x - cam);
    }
  for (int i = 0; i < playerCount; ++i) drawSuperBehind(players[i], cam, now);
  for (int i = 0; i < playerCount; ++i) {
    const Player &p = players[i];
    const int px = (int)p.x - cam;
    if (!alive(p)) {
      // Knocked down: a dimmed hero until the wave is cleared.
      if ((now / 200) % 2) drawHero(p.hero, px, floorY, p.facing, 0, IDLE);
      GameGfx::darkenRect(px - 16, floorY - 60, 32, 60);
      gameFrame.setTextColor(rgb(255,73,85));
      gameFrame.drawCentreString("DOWN", px, floorY - 74, 1);
      continue;
    }
    if (p.immunity <= 0 || p.superTime > 0 || (now / 70) % 2) {
      const Pose pose = p.attackAnim > 0 ? (p.attackKind ? KICK : PUNCH) : IDLE;
      drawHero(p.hero, px, floorY, p.facing, p.walk, pose, 1.0f, p.moving);
    }
    // In co-op a little marker shows which hero is yours.
    if (coop && i == localIndex) gameFrame.fillTriangle(px - 4, floorY - 72, px + 4, floorY - 72, px, floorY - 66, rgb(255,219,0));
  }
  for (int i = 0; i < playerCount; ++i) drawSuperFront(players[i], cam, now);
  for (const Spark &s : sparks) {
    if (s.t <= 0) continue;
    const int x = (int)s.x - cam, y = (int)s.y, r = 4 + (int)((0.15f - s.t) * 60);
    for (int i = 0; i < 8; ++i)
      gameFrame.drawLine(x, y, x + (int)(r * cosf(i * PI / 4)), y + (int)(r * sinf(i * PI / 4)), i % 2 ? TFT_WHITE : rgb(255,219,0));
  }
  hud();
  const Player &me = players[localIndex];
  if (banner > 0) {
    gameFrame.fillRoundRect(30, 40, 260, 24, 8, rgb(0,0,0));
    gameFrame.drawRoundRect(30, 40, 260, 24, 8, rgb(146,0,0));
    gameFrame.setTextColor(TFT_WHITE);
    const char *text = boss.active ? (level ? "BROCK STEPS OUT OF THE ALLEY!" : hook.active ? "DAVY JONES AND IRON HOOK!" : "DAVY JONES RISES FROM THE DEEP!")
                     : hook.active ? "IRON HOOK! DODGE THE RED SPOTS!"
                     : level ? "LEVEL 2: CITY STREETS" : hard ? "HARD MODE! PIRATES HIT HARDER" : "P0/P1 MOVE  P2 PUNCH  P3 KICK";
    gameFrame.drawCentreString(text, 160, 46, 2);
  } else if (me.superBanner > 0) {
    gameFrame.fillRoundRect(30, 40, 260, 24, 8, rgb(36,0,73));
    gameFrame.drawRoundRect(30, 40, 260, 24, 8, rgb(219,109,255));
    gameFrame.setTextColor(rgb(255,219,0));
    char text[40];
    if (me.superTime > 0) snprintf(text, sizeof(text), "%s!", superNames[me.hero]);
    else snprintf(text, sizeof(text), "SUPER READY: P2 + P3 TOGETHER");
    gameFrame.drawCentreString(text, 160, 46, 2);
  } else if (!waveActive && !boss.active && goTimer > 0 && (now / 250) % 2) {
    gameFrame.setTextColor(rgb(255,219,0));
    gameFrame.drawString("GO >", 262, 44, 4);
  }
  if (stage == VICTORY || stage == DEFEAT) {
    GameGfx::darkenRect(0, 32, 320, 208);
    gameFrame.fillRoundRect(26, 62, 268, 146, 12, rgb(36,0,0));
    gameFrame.drawRoundRect(26, 62, 268, 146, 12, rgb(255,36,0));
    gameFrame.setTextColor(stage == VICTORY ? rgb(255,219,0) : rgb(255,73,85));
    gameFrame.drawCentreString(stage == VICTORY ? (level ? "CITY CLEARED!" : hard ? "HARD MODE CLEARED!" : "SHIPWRECK CLEARED!") : "KNOCKED OUT", 160, 76, 4);
    char line[48];
    if (playerCount > 1) snprintf(line, sizeof(line), "TEAM  -  %d %s KO'd", kos, level ? "thugs" : "pirates");
    else snprintf(line, sizeof(line), "%s  -  %d %s KO'd", heroes[me.hero].name, kos, level ? "thugs" : "pirates");
    gameFrame.setTextColor(TFT_WHITE);
    gameFrame.drawCentreString(line, 160, 112, 2);
    if (stage == VICTORY)
      gameFrame.drawCentreString(level ? "Brock runs off. The city is safe!" : "Davy Jones is sent back to the deep.", 160, 132, 2);
    const TouchButton *buttons[2] = {&retryButton, &menuButton};
    const bool next = stage == VICTORY && level + 1 < levelCount;
    const char *labels[2] = {next ? "NEXT LEVEL" : "FIGHT AGAIN", "HOME"};
    for (int i = 0; i < 2; ++i) {
      const TouchButton &b = *buttons[i];
      gameFrame.fillRoundRect(b.x, b.y, b.w, b.h, 8, i ? rgb(73,0,73) : rgb(146,0,0));
      gameFrame.drawRoundRect(b.x, b.y, b.w, b.h, 8, TFT_WHITE);
      gameFrame.setTextColor(TFT_WHITE);
      gameFrame.drawCentreString(labels[i], b.x + b.w / 2, b.y + 11, 2);
    }
  }
  if (coop && NetLink::lost()) NetLink::drawLost();
  UiNavigation::draw();
  gameFrame.pushSprite(0, 0);
}

void render() {
  if (stage == LOBBY) {
    NetLink::drawLobby("BLACK KNIGHT CO-OP", millis());
    UiNavigation::draw();
    gameFrame.pushSprite(0, 0);
  } else if (stage == SELECT) renderSelect();
  else renderLevel(millis());
}

// ---- Gameplay -------------------------------------------------------------
void spark(float x, float y) {
  for (Spark &s : sparks) if (s.t <= 0) { s = {x, y, 0.15f}; return; }
}

void hurtPlayer(Player &p, int amount, float from) {
  if (p.immunity > 0 || stage != ACTIVE || !alive(p)) return;
  p.hp = max(0, p.hp - amount);
  p.immunity = 1.0f;
  p.x += (p.x < from ? -14 : 14);
  if (&p == &players[localIndex]) DamageLed::flash(millis());
  sfx(GameAudio::Hurt);
  if (!nearest(p.x)) { stage = DEFEAT; sfx(GameAudio::Lose); }
}

void resetPlayer(Player &p, int which, float x) {
  memset(&p, 0, sizeof(p));
  p.x = x; p.facing = 1;
  p.hero = which;
  p.hp = heroes[which].health;
}

// partner: the second hero in co-op, or -1 alone.
void startFight(int chosen, int partner, int lvl) {
  GameAudio::stop();
  sfx(GameAudio::Start);
  level = lvl;
  stage = ACTIVE;
  playerCount = partner >= 0 ? 2 : 1;
  resetPlayer(players[0], chosen, 60);
  if (partner >= 0) resetPlayer(players[1], partner, 36);
  for (Enemy &e : enemies) e.active = false;
  for (Spark &s : sparks) s.t = 0;
  boss = {};
  boss.hp = bossMaxHp(); boss.facing = -1;
  hook = {};
  bossDown = false;
  camera = shake = goTimer = endTimer = 0;
  banner = 3.5f; kos = 0;
  wave = spawned = 0; waveActive = false; spawnTimer = 0;
  lastFrame = millis();
  pendingPresses = 0;
  remoteHeld = remotePressed = 0;
}

// Hard mode adds a pirate to every wave.
int waveTotal(int w) { return waveSize[w] + (hardShip() ? 1 : 0); }

void spawnHook(float x) {
  hook = {};
  hook.x = x; hook.hp = hookMaxHp; hook.facing = -1;
  hook.timer = 2.0f;  // A moment to see him before the first spots.
  hook.active = true;
  banner = 2.5f;
  sfx(GameAudio::Warning);
}

void hitHook(bool kick, int facing) {
  if (!hook.active || hook.dying > 0) return;
  hook.hp--;
  hook.flash = 0.15f;
  hook.stun = 0.25f;
  hook.x += facing * (kick ? 8 : 4);
  spark(hook.x - facing * 8, floorY - (kick ? 36 : 56));
  if (hook.hp <= 0) { hook.dying = 1.2f; hook.warn = 0; ++kos; sfx(GameAudio::Crash); }
}

void spawnEnemy() {
  for (Enemy &e : enemies) {
    if (e.active) continue;
    const bool brute = wave >= 2 && spawned % 3 == 2;
    const float x = spawned % 2 ? camera - 18 : camera + 338;
    const Player *target = nearest(x);
    e = {x, 0, brute ? 6 : 3, (uint8_t)(brute ? 1 : 0), 0, 0, 0, 0, 0, 0, target && x < target->x ? 1 : -1, true};
    ++spawned;
    return;
  }
}

void hitEnemy(Enemy &e, bool kick, int facing) {
  e.hp--;
  e.flash = 0.15f; e.windup = 0;
  e.stun = kick ? 0.5f : 0.3f;
  e.vx = facing * (kick ? 220.0f : 90.0f) / (e.type ? 1.6f : 1.0f);
  spark(e.x - facing * 6, floorY - (kick ? 28 : 40));
  if (e.hp <= 0) { e.dying = 0.6f; e.vx = facing * 200.0f; ++kos; sfx(GameAudio::Pop); }
}

void hitBoss(bool kick, int facing) {
  if (boss.hp <= 0) return;
  boss.hp--;
  boss.flash = 0.15f;
  if (boss.charge <= 0 && boss.dash <= 0) { boss.stun = 0.2f; boss.windup = 0; }
  spark(boss.x - facing * 10, floorY - boss.lift - (kick ? 40 : 62));
  if (boss.hp <= 0) { boss.dying = 1.5f; boss.charge = boss.dash = boss.daze = 0; boss.lift = 0; sfx(GameAudio::Crash); }
}

void attack(Player &p, bool kick) {
  const HeroStats &h = heroes[p.hero];
  p.attackKind = kick;
  p.attackAnim = 0.18f;
  p.cooldown = kick ? h.kickCooldown : h.punchCooldown;
  const float reach = kick ? h.kickReach : h.punchReach;
  bool landed = false;
  // Brawler hits connect with every enemy in reach, not just the nearest.
  for (Enemy &e : enemies) {
    if (!e.active || e.dying > 0) continue;
    const float dx = (e.x - p.x) * p.facing;
    if (dx > -6 && dx < reach + (e.type ? 4 : 0)) { hitEnemy(e, kick, p.facing); landed = true; }
  }
  if (boss.active && boss.dying <= 0 && boss.lift < 20) {
    const float dx = (boss.x - p.x) * p.facing;
    if (dx > -8 && dx < reach + 14) { hitBoss(kick, p.facing); landed = true; }
  }
  if (hook.active && hook.dying <= 0) {
    const float dx = (hook.x - p.x) * p.facing;
    if (dx > -8 && dx < reach + 10) { hitHook(kick, p.facing); landed = true; }
  }
  if (landed) {
    sfx(GameAudio::Hit);
    if (p.superMeter < superNeed && ++p.superMeter >= superNeed) p.superBanner = 2.0f;
  }
  else sfx(p.hero == KNIGHT && !kick ? GameAudio::Sword : GameAudio::Click);
}

// Super hits land once per foe and deal extra damage.
void superStrikeEnemy(Player &p, int i, int damage) {
  Enemy &e = enemies[i];
  if (p.superHit[i] || !e.active || e.dying > 0) return;
  p.superHit[i] = true;
  for (int k = 0; k < damage && e.dying <= 0; ++k) hitEnemy(e, true, p.superDir);
}

void superStrikeBoss(Player &p, int damage) {
  if (p.superHitBoss || !boss.active || boss.dying > 0) return;
  p.superHitBoss = true;
  for (int k = 0; k < damage; ++k) hitBoss(true, p.superDir);
}

void superStrikeHook(Player &p, int damage) {
  if (p.superHitHook || !hook.active || hook.dying > 0) return;
  p.superHitHook = true;
  for (int k = 0; k < damage; ++k) hitHook(true, p.superDir);
}

void startSuper(Player &p) {
  p.superMeter = 0;
  p.superDir = p.facing;
  p.superX = p.x;
  p.superHitBoss = p.superHitHook = false;
  for (bool &h : p.superHit) h = false;
  p.superBanner = 1.2f;
  p.attackKind = p.hero != KNIGHT;
  if (p.hero == KNIGHT) {
    p.superTime = 0.75f;
    p.attackAnim = 0.3f;
    p.cooldown = 0.35f;
    sfx(GameAudio::Sword);
  } else if (p.hero == ECLIPSE) {
    // Everyone near is hurt and left stunned in the dark.
    p.superTime = 1.0f;
    p.attackAnim = 0.3f;
    p.cooldown = 0.4f;
    p.immunity = max(p.immunity, 1.0f);
    shake = 0.3f;
    for (int i = 0; i < maxEnemies; ++i) {
      Enemy &e = enemies[i];
      if (!e.active || e.dying > 0 || fabsf(e.x - p.x) > 170) continue;
      superStrikeEnemy(p, i, 1);
      if (e.dying <= 0) { e.stun = 2.5f; e.windup = 0; }
    }
    if (boss.active && fabsf(boss.x - p.x) < 170) superStrikeBoss(p, 2);
    if (hook.active && fabsf(hook.x - p.x) < 170) { superStrikeHook(p, 1); hook.stun = 2.0f; }
    sfx(GameAudio::Crash);
  } else {
    // Spade dashes forward, invincible, kicking everything on the way.
    p.superTime = 0.45f;
    p.attackAnim = 0.45f;
    p.cooldown = 0.5f;
    p.immunity = max(p.immunity, 0.6f);
    sfx(GameAudio::Shot);
  }
}

void updateSuper(Player &p, float dt, float minX, float maxX) {
  if (p.superTime <= 0) return;
  p.superTime = max(0.0f, p.superTime - dt);
  if (p.hero == KNIGHT) {
    p.superX += p.superDir * 380 * dt;
    for (int i = 0; i < maxEnemies; ++i)
      if (fabsf(enemies[i].x - p.superX) < 20) superStrikeEnemy(p, i, 2);
    if (boss.lift < 30 && fabsf(boss.x - p.superX) < 26) superStrikeBoss(p, 2);
    if (fabsf(hook.x - p.superX) < 24) superStrikeHook(p, 2);
    if (p.superX < camera - 40 || p.superX > camera + 360) p.superTime = 0;
  } else if (p.hero == SPADE) {
    p.facing = p.superDir;
    p.x = constrain(p.x + p.superDir * 340 * dt, minX, maxX);
    p.walk += dt * 30;
    for (int i = 0; i < maxEnemies; ++i)
      if (fabsf(enemies[i].x - p.x) < 26) superStrikeEnemy(p, i, 2);
    if (boss.lift < 20 && fabsf(boss.x - p.x) < 32) superStrikeBoss(p, 2);
    if (fabsf(hook.x - p.x) < 30) superStrikeHook(p, 2);
  }
}

void updateEnemies(float dt) {
  for (Enemy &e : enemies) {
    if (!e.active) continue;
    e.moving = false;
    e.flash = max(0.0f, e.flash - dt);
    e.x += e.vx * dt;
    e.vx -= e.vx * min(1.0f, dt * 6);
    if (e.dying > 0) {
      e.dying -= dt;
      if (e.dying <= 0) e.active = false;
      continue;
    }
    if (e.stun > 0) { e.stun -= dt; continue; }
    Player *target = nearest(e.x);
    if (!target) continue;
    const float dist = target->x - e.x;
    e.facing = dist >= 0 ? 1 : -1;
    const float reach = e.type ? 32 : 36;
    if (e.windup > 0) {
      e.windup -= dt;
      if (e.windup <= 0) {
        if (fabsf(dist) < reach) hurtPlayer(*target, (e.type ? 2 : 1) + (hardShip() ? 1 : 0), e.x);
        e.rest = e.type ? 0.9f : 0.7f;
      }
      continue;
    }
    if (e.rest > 0) { e.rest -= dt; continue; }
    if (fabsf(dist) > 28) {
      e.x += e.facing * (e.type ? 34 : 48) * dt;
      e.walk += dt * 10;
      e.moving = true;
    } else e.windup = e.type ? 0.8f : 0.55f;
  }
  // Keep pirates from stacking on one spot.
  for (int i = 0; i < maxEnemies; ++i)
    for (int k = i + 1; k < maxEnemies; ++k) {
      Enemy &a = enemies[i], &b = enemies[k];
      if (!a.active || !b.active || a.dying > 0 || b.dying > 0) continue;
      const float gap = b.x - a.x;
      if (fabsf(gap) < 16) { const float push = (16 - fabsf(gap)) / 2 * (gap >= 0 ? 1 : -1); a.x -= push; b.x += push; }
    }
}

// Hurts every standing hero within range of x.
void hurtNear(float x, float range, int amount, float from) {
  for (int i = 0; i < playerCount; ++i)
    if (alive(players[i]) && fabsf(players[i].x - x) < range) hurtPlayer(players[i], amount, from);
}

// Iron Hook: every few seconds he marks two red spots, one under the nearest
// hero, then smashes his hooks down onto them. Being on a spot costs 2 health.
void pickHookSpots(float lo, float hi) {
  Player *t = nearest(hook.x);
  const float a = t ? t->x : hook.x;
  float b = a;
  for (int i = 0; i < playerCount; ++i)
    if (&players[i] != t && alive(players[i]) && fabsf(players[i].x - a) > hookSpotRadius * 2) b = players[i].x;
  if (b == a) b = a + (random(2) ? 1 : -1) * random(60, 110);  // Alone: the second lands nearby.
  b = constrain(b, lo, hi);
  if (fabsf(b - a) < hookSpotRadius * 2) b = a + (a - lo > hi - a ? -1 : 1) * hookSpotRadius * 2.5f;
  hook.spot[0] = constrain(a, lo, hi);
  hook.spot[1] = constrain(b, lo, hi);
}

void updateHook(float dt, float lo, float hi) {
  if (!hook.active) return;
  hook.moving = false;
  hook.flash = max(0.0f, hook.flash - dt);
  hook.slamFx = max(0.0f, hook.slamFx - dt);
  if (hook.dying > 0) {
    hook.dying -= dt;
    if (hook.dying <= 0) hook.active = false;
    return;
  }
  hook.timer -= dt;
  if (hook.warn > 0) {
    hook.warn -= dt;
    if (hook.warn <= 0) {
      hook.slamFx = hookSlamTime; shake = 0.25f;
      sfx(GameAudio::Crash);
      for (int i = 0; i < playerCount; ++i) {
        Player &p = players[i];
        for (float spot : hook.spot)
          if (alive(p) && fabsf(p.x - spot) < hookSpotRadius) { hurtPlayer(p, 2, spot); break; }
      }
    }
  } else if (hook.timer <= 0) {
    hook.timer = hookEvery;
    hook.warn = hookWarn;
    pickHookSpots(lo, hi);
    sfx(GameAudio::Warning);
  }
  if (hook.stun > 0) { hook.stun -= dt; return; }
  Player *target = nearest(hook.x);
  if (!target || hook.warn > 0) return;  // He stands still with his hook raised.
  const float dist = target->x - hook.x;
  hook.facing = dist >= 0 ? 1 : -1;
  if (fabsf(dist) > 40) { hook.x += hook.facing * 32 * dt; hook.walk += dt * 8; hook.moving = true; }
  hook.x = constrain(hook.x, lo, hi);
}

// Brock: heavy punches, and a charge he warns about by flashing red.
void updateBrock(float dt) {
  boss.daze = max(0.0f, boss.daze - dt);
  if (boss.charge > 0) {
    // Flashing red, locked facing the spot the player was in.
    boss.charge -= dt;
    if (boss.charge <= 0) { boss.dash = 3; sfx(GameAudio::Sword); }
    return;
  }
  if (boss.dash > 0) {
    boss.dash -= dt;
    boss.x += boss.facing * brockDashSpeed * dt;
    boss.walk += dt * 18;
    hurtNear(boss.x, 24, 2, boss.x - boss.facing * 50);
    const float lo = arenaStart + 24, hi = levelEnd - 24;
    const bool wall = boss.x <= lo || boss.x >= hi;
    if (wall || (boss.x - boss.superX) * boss.facing >= 0 || boss.dash <= 0) {
      boss.x = constrain(boss.x, lo, hi);
      boss.dash = 0;
      // Crashing into a wall leaves him seeing stars: a chance to hit back.
      boss.rest = wall ? 2.0f : 0.9f;
      boss.daze = wall ? 2.0f : 0;
      if (wall) { shake = 0.3f; sfx(GameAudio::Crash); }
    }
    return;
  }
  Player *target = nearest(boss.x);
  if (!target) return;
  const float dist = target->x - boss.x;
  boss.facing = dist >= 0 ? 1 : -1;
  boss.superTimer -= dt;
  if (boss.stun > 0) { boss.stun -= dt; return; }
  if (boss.superTimer <= 0 && boss.windup <= 0 && boss.rest <= 0) {
    boss.charge = brockFlash; boss.superTimer = 6.5f;
    boss.superX = target->x + boss.facing * brockOvershoot;
    sfx(GameAudio::Warning);
    return;
  }
  if (boss.windup > 0) {
    boss.windup -= dt;
    if (boss.windup <= 0) {
      if (fabsf(dist) < 50) hurtPlayer(*target, 1, boss.x);
      boss.rest = 0.6f;
    }
    return;
  }
  if (boss.rest > 0) { boss.rest -= dt; return; }
  if (fabsf(dist) > 40) { boss.x += boss.facing * 36 * dt; boss.walk += dt * 7; boss.moving = true; }
  else boss.windup = 0.6f;
}

void updateBoss(float dt) {
  boss.moving = false;
  boss.flash = max(0.0f, boss.flash - dt);
  boss.slamFx = max(0.0f, boss.slamFx - dt);
  if (boss.dying > 0) {
    boss.dying -= dt;
    if (boss.dying <= 0) { boss.active = false; bossDown = true; }
    return;
  }
  if (level) { updateBrock(dt); return; }
  if (boss.charge > 0) {
    // Crouch, then leap in an arc onto the red circle and slam the sword down.
    boss.charge -= dt;
    const float p = 1 - max(0.0f, boss.charge) / superWindup;
    if (p > 0.33f) {
      const float t = (p - 0.33f) / 0.67f;
      boss.x = boss.startX + (boss.superX - boss.startX) * t;
      boss.lift = sinf(t * PI) * 80;
    }
    if (boss.charge <= 0) {
      boss.lift = 0; boss.x = boss.superX;
      boss.slamFx = 0.5f; shake = 0.35f;
      sfx(GameAudio::Crash);
      hurtNear(boss.superX, superRadius, 2, boss.superX);
      boss.rest = 0.9f;
    }
    return;
  }
  Player *target = nearest(boss.x);
  if (!target) return;
  const float dist = target->x - boss.x;
  boss.facing = dist >= 0 ? 1 : -1;
  boss.superTimer -= dt;
  if (boss.stun > 0) { boss.stun -= dt; return; }
  if (boss.superTimer <= 0 && boss.windup <= 0) {
    boss.charge = superWindup; boss.superTimer = 7;
    boss.superX = constrain(target->x, arenaStart + 30, levelEnd - 30);
    boss.startX = boss.x;
    sfx(GameAudio::Warning);
    return;
  }
  if (boss.windup > 0) {
    boss.windup -= dt;
    if (boss.windup <= 0) {
      if (fabsf(dist) < 54) hurtPlayer(*target, 1, boss.x);
      boss.rest = 0.7f;
    }
    return;
  }
  if (boss.rest > 0) { boss.rest -= dt; return; }
  if (fabsf(dist) > 44) { boss.x += boss.facing * 30 * dt; boss.walk += dt * 7; boss.moving = true; }
  else boss.windup = 0.75f;
}

// One hero's buttons for this step.
void controlPlayer(Player &p, float dt, uint8_t held, uint8_t pressed, float minX, float maxX) {
  p.immunity = max(0.0f, p.immunity - dt);
  p.attackAnim = max(0.0f, p.attackAnim - dt);
  p.cooldown = max(0.0f, p.cooldown - dt);
  p.superBanner = max(0.0f, p.superBanner - dt);
  if (!alive(p)) { p.moving = false; p.superTime = 0; return; }
  const int move = (int)((held & 2) != 0) - (int)((held & 1) != 0);
  p.moving = move != 0;
  if (move) { p.facing = move; p.walk += dt * 12; }
  if (p.attackAnim <= 0) p.x += move * heroes[p.hero].speed * dt;
  p.x = constrain(p.x, minX, maxX);
  // An attack press waits a moment for its partner: P2 and P3 together fire
  // the super once the meter is full, otherwise it's a normal punch or kick.
  if (pressed & 12) {
    if (!p.attackBuffer) p.bufferTime = comboWindow;
    p.attackBuffer |= pressed & 12;
  }
  if (p.attackBuffer) {
    p.bufferTime -= dt;
    const bool both = (p.attackBuffer & 12) == 12 || (held & 12) == 12;
    if (both && p.superMeter >= superNeed && p.superTime <= 0) { startSuper(p); p.attackBuffer = 0; }
    else if (both || p.bufferTime <= 0) {
      if (p.cooldown <= 0 && p.superTime <= 0) attack(p, !(p.attackBuffer & 4));
      p.attackBuffer = 0;
    }
  }
  updateSuper(p, dt, minX, maxX);
}

// held/pressed: one button set per hero.
void step(float dt, const uint8_t *held, const uint8_t *pressed) {
  if (stage != ACTIVE) {
    // Let the defeated boss finish falling and sparks fade behind the panel.
    for (Spark &s : sparks) s.t = max(0.0f, s.t - dt);
    return;
  }
  banner = max(0.0f, banner - dt);
  goTimer = max(0.0f, goTimer - dt);
  shake = max(0.0f, shake - dt);
  for (Spark &s : sparks) s.t = max(0.0f, s.t - dt);

  // Heroes stay on screen; a team also can't wander apart past its edges.
  const bool locked = waveActive || boss.active || bossDown || playerCount > 1;
  const float minX = locked ? camera + 12 : 12;
  const float maxX = waveActive || playerCount > 1 ? min(levelEnd - 20, camera + 308) : levelEnd - 20;
  for (int i = 0; i < playerCount; ++i) controlPlayer(players[i], dt, held[i], pressed[i], minX, maxX);

  float lo = levelEnd, hi = 0;
  for (int i = 0; i < playerCount; ++i)
    if (alive(players[i])) { lo = min(lo, players[i].x); hi = max(hi, players[i].x); }

  // Waves lock the camera until every pirate in them is down.
  if (!waveActive && !boss.active && !bossDown && wave < waveCount && hi >= waveAt[wave]) {
    waveActive = true; spawned = 0; spawnTimer = 0.3f;
    // Hard mode: Iron Hook crashes the last wave.
    if (hardShip() && wave == waveCount - 1) spawnHook(camera + 300);
  }
  if (waveActive) {
    int aliveCount = 0;
    for (const Enemy &e : enemies) if (e.active) ++aliveCount;
    spawnTimer -= dt;
    if (spawned < waveTotal(wave) && aliveCount < maxAlive && spawnTimer <= 0) { spawnEnemy(); spawnTimer = 0.9f; }
    if (spawned >= waveTotal(wave) && aliveCount == 0 && !hook.active) {
      waveActive = false; ++wave; goTimer = 2.5f;
      // A knocked-down partner gets back up once the wave is cleared.
      for (int i = 0; i < playerCount; ++i)
        if (!alive(players[i])) { players[i].hp = 3; players[i].immunity = 1.5f; players[i].x = (lo + hi) / 2; }
    }
  } else if (!boss.active && !bossDown && hi > 0) {
    const float want = playerCount > 1 ? (lo + hi) / 2 - 150 : hi - 130;
    camera = constrain(constrain(want, hi - 300, lo - 20), 0.0f, arenaStart);
  }
  if (!boss.active && !bossDown && wave >= waveCount && hi >= arenaStart + 40) {
    boss.active = true; boss.x = levelEnd - 60; boss.superTimer = 4; boss.hp = bossMaxHp();
    // Hard mode: Iron Hook is back for the Davy Jones fight.
    if (hardShip()) spawnHook(levelEnd - 130);
    banner = 2.5f;
    sfx(GameAudio::Warning);
  }
  if (boss.active || bossDown) camera += (arenaStart - camera) * min(1.0f, dt * 4);
  if (boss.active) updateBoss(dt);
  updateHook(dt, camera + 20, min(levelEnd - 20, camera + 300));
  updateEnemies(dt);
  // The level is won once the boss and Iron Hook are both beaten.
  if (bossDown && !hook.active && stage == ACTIVE) { stage = VICTORY; sfx(GameAudio::Win); }
}

// ---- Co-op link ---------------------------------------------------------------
// Messages: 'H' hero pick, 'S' start (heroes, level), 'R' ask the host to
// play on, 'I' buttons (client to host), 'W' world snapshot (host to client).
struct __attribute__((packed)) SnapPlayer {
  int16_t x; int8_t facing; uint8_t hp, hero, immunity, attackAnim, flags, walk, meter, superTime, superBanner;
  int16_t superX; int8_t superDir;
};
struct __attribute__((packed)) SnapEnemy { int16_t x; uint8_t flags, walk, hp; };
struct __attribute__((packed)) Snapshot {
  uint8_t kind, stage, level, kos, banner, goTimer, shake, flags, sounds[3], playerCount;
  int16_t camera;
  SnapPlayer players[maxPlayers];
  SnapEnemy enemies[maxEnemies];
  int16_t bossX, bossSuperX; uint8_t bossLift, bossHp, bossWalk, bossFlags, bossCharge, bossSlam;
  int16_t sparkX[maxSparks]; uint8_t sparkY[maxSparks], sparkT[maxSparks];
  int16_t hookX, hookSpot[2]; uint8_t hookHp, hookWalk, hookFlags, hookWarn, hookSlam;
};

uint8_t pack100(float v) { return (uint8_t)constrain((int)(v * 100), 0, 255); }
uint8_t packWalk(float w) { return (uint8_t)((int)(fmodf(w, 2 * PI) * 40) & 0xFF); }

void sendSnapshot() {
  Snapshot s = {};
  s.kind = 'W'; s.stage = stage; s.level = level; s.kos = min(kos, 255);
  s.banner = pack100(banner / 4); s.goTimer = pack100(goTimer / 4); s.shake = pack100(shake);
  s.flags = (waveActive ? 1 : 0) | (boss.active ? 2 : 0) | (hard ? 4 : 0);
  for (int i = 0; i < 3; ++i) s.sounds[i] = i < soundCount ? soundQueue[i] : 255;
  soundCount = 0;
  s.playerCount = playerCount;
  s.camera = (int16_t)camera;
  for (int i = 0; i < playerCount; ++i) {
    const Player &p = players[i];
    SnapPlayer &o = s.players[i];
    o.x = (int16_t)p.x; o.facing = p.facing; o.hp = p.hp; o.hero = p.hero;
    o.immunity = pack100(p.immunity / 2); o.attackAnim = pack100(p.attackAnim);
    o.flags = (p.attackKind ? 1 : 0) | (p.moving ? 2 : 0);
    o.walk = packWalk(p.walk); o.meter = (uint8_t)p.superMeter;
    o.superTime = pack100(p.superTime); o.superBanner = pack100(p.superBanner / 2);
    o.superX = (int16_t)p.superX; o.superDir = p.superDir;
  }
  for (int i = 0; i < maxEnemies; ++i) {
    const Enemy &e = enemies[i];
    SnapEnemy &o = s.enemies[i];
    o.x = (int16_t)e.x; o.walk = packWalk(e.walk); o.hp = e.hp;
    o.flags = (e.active ? 1 : 0) | (e.type ? 2 : 0) | (e.moving ? 4 : 0) | (e.facing > 0 ? 8 : 0) |
              (e.dying > 0 ? 16 : 0) | (e.stun > 0 ? 32 : 0) | (e.windup > 0 ? 64 : 0) | (e.flash > 0 ? 128 : 0);
  }
  s.bossX = (int16_t)boss.x; s.bossSuperX = (int16_t)boss.superX;
  s.bossLift = (uint8_t)boss.lift; s.bossHp = boss.hp; s.bossWalk = packWalk(boss.walk);
  s.bossFlags = (boss.dying > 0 ? 1 : 0) | (boss.windup > 0 ? 2 : 0) | (boss.dash > 0 ? 4 : 0) | (boss.flash > 0 ? 8 : 0) |
                (boss.moving ? 16 : 0) | (boss.daze > 0 ? 32 : 0) | (boss.facing > 0 ? 64 : 0);
  s.bossCharge = pack100(boss.charge); s.bossSlam = pack100(boss.slamFx);
  for (int i = 0; i < maxSparks; ++i) {
    s.sparkX[i] = (int16_t)sparks[i].x; s.sparkY[i] = (uint8_t)sparks[i].y; s.sparkT[i] = pack100(sparks[i].t);
  }
  s.hookX = (int16_t)hook.x; s.hookSpot[0] = (int16_t)hook.spot[0]; s.hookSpot[1] = (int16_t)hook.spot[1];
  s.hookHp = hook.hp; s.hookWalk = packWalk(hook.walk);
  s.hookFlags = (hook.active ? 1 : 0) | (hook.dying > 0 ? 2 : 0) | (hook.stun > 0 ? 4 : 0) | (hook.flash > 0 ? 8 : 0) |
                (hook.moving ? 16 : 0) | (hook.facing > 0 ? 32 : 0);
  s.hookWarn = pack100(hook.warn); s.hookSlam = pack100(hook.slamFx);
  NetLink::sendFast(&s, sizeof(s));
}

void applySnapshot(const Snapshot &s) {
  stage = (Stage)s.stage; level = s.level; kos = s.kos;
  banner = s.banner * 4 / 100.0f; goTimer = s.goTimer * 4 / 100.0f; shake = s.shake / 100.0f;
  waveActive = s.flags & 1; boss.active = s.flags & 2; hard = s.flags & 4;
  for (uint8_t sound : s.sounds) if (sound != 255) GameAudio::play((GameAudio::Effect)sound);
  playerCount = constrain((int)s.playerCount, 1, maxPlayers);
  camera = s.camera;
  for (int i = 0; i < playerCount; ++i) {
    const SnapPlayer &o = s.players[i];
    Player &p = players[i];
    if (i == localIndex && o.hp < p.hp) DamageLed::flash(millis());
    p.x = o.x; p.facing = o.facing; p.hp = o.hp; p.hero = o.hero % 3;
    p.immunity = o.immunity * 2 / 100.0f; p.attackAnim = o.attackAnim / 100.0f;
    p.attackKind = o.flags & 1; p.moving = o.flags & 2;
    p.walk = o.walk / 40.0f; p.superMeter = o.meter;
    p.superTime = o.superTime / 100.0f; p.superBanner = o.superBanner * 2 / 100.0f;
    p.superX = o.superX; p.superDir = o.superDir;
  }
  for (int i = 0; i < maxEnemies; ++i) {
    const SnapEnemy &o = s.enemies[i];
    Enemy &e = enemies[i];
    e.x = o.x; e.walk = o.walk / 40.0f; e.hp = o.hp;
    e.active = o.flags & 1; e.type = (o.flags & 2) ? 1 : 0; e.moving = o.flags & 4; e.facing = (o.flags & 8) ? 1 : -1;
    e.dying = (o.flags & 16) ? 0.3f : 0; e.stun = (o.flags & 32) ? 0.1f : 0;
    e.windup = (o.flags & 64) ? 0.1f : 0; e.flash = (o.flags & 128) ? 0.1f : 0;
  }
  boss.x = s.bossX; boss.superX = s.bossSuperX; boss.lift = s.bossLift; boss.hp = s.bossHp; boss.walk = s.bossWalk / 40.0f;
  boss.dying = (s.bossFlags & 1) ? 0.5f : 0; boss.windup = (s.bossFlags & 2) ? 0.1f : 0;
  boss.dash = (s.bossFlags & 4) ? 0.1f : 0; boss.flash = (s.bossFlags & 8) ? 0.1f : 0;
  boss.moving = s.bossFlags & 16; boss.daze = (s.bossFlags & 32) ? 0.1f : 0; boss.facing = (s.bossFlags & 64) ? 1 : -1;
  boss.charge = s.bossCharge / 100.0f; boss.slamFx = s.bossSlam / 100.0f;
  for (int i = 0; i < maxSparks; ++i) { sparks[i].x = s.sparkX[i]; sparks[i].y = s.sparkY[i]; sparks[i].t = s.sparkT[i] / 100.0f; }
  hook.x = s.hookX; hook.spot[0] = s.hookSpot[0]; hook.spot[1] = s.hookSpot[1];
  hook.hp = s.hookHp; hook.walk = s.hookWalk / 40.0f;
  hook.active = s.hookFlags & 1; hook.dying = (s.hookFlags & 2) ? 0.5f : 0; hook.stun = (s.hookFlags & 4) ? 0.1f : 0;
  hook.flash = (s.hookFlags & 8) ? 0.1f : 0; hook.moving = s.hookFlags & 16; hook.facing = (s.hookFlags & 32) ? 1 : -1;
  hook.warn = s.hookWarn / 100.0f; hook.slamFx = s.hookSlam / 100.0f;
}

void leaveCoop() {
  NetLink::close();
  coop = coopClient = false;
  localIndex = 0;
  playerCount = 1;
  partnerHero = -1;
  hard = false;
  if (hero < 0) hero = KNIGHT;
  stage = SELECT;
}

// The host starts (or restarts) the fight and tells the other console.
void hostStart(int lvl) {
  startFight(hero, partnerHero, lvl);
  const uint8_t msg[5] = {'S', (uint8_t)hero, (uint8_t)partnerHero, (uint8_t)lvl, (uint8_t)hard};
  NetLink::send(msg, 5);
}

// Win: on to the next level, or back to the first after the last one.
// Lose: try the same level again.
int nextLevel() { return stage == DEFEAT ? level : (level + 1) % levelCount; }

void pollCoop(uint32_t now) {
  NetLink::poll(now);
  NetLink::Message m;
  while (NetLink::receive(m)) {
    if (!m.len) continue;
    const uint8_t kind = m.data[0];
    if (kind == 'H' && m.len >= 2) {
      partnerHero = m.data[1] % 3;
      if (!coopClient && hero >= 0 && stage == SELECT) hostStart(0);
    } else if (kind == 'S' && m.len >= 4 && coopClient) {
      hard = m.len >= 5 && m.data[4];
      startFight(m.data[1] % 3, m.data[2] % 3, m.data[3] % levelCount);
    } else if (kind == 'D' && m.len >= 2 && stage == SELECT) {
      hard = m.data[1];  // The partner switched hard mode.
    } else if (kind == 'R' && !coopClient && (stage == VICTORY || stage == DEFEAT)) {
      hostStart(nextLevel());
    } else if (kind == 'I' && m.len >= 4 && !coopClient) {
      remoteHeld = m.data[1];
      // Press counts survive lost packets: any change is a fresh press.
      if (m.data[2] != remoteCounts[0]) remotePressed |= 4;
      if (m.data[3] != remoteCounts[1]) remotePressed |= 8;
      remoteCounts[0] = m.data[2]; remoteCounts[1] = m.data[3];
    } else if (kind == 'W' && coopClient && m.len >= (int)sizeof(Snapshot)) {
      Snapshot s;
      memcpy(&s, m.data, sizeof(s));
      if (stage != SELECT) applySnapshot(s);
    }
  }
}

int navItems(const TouchButton **items) {
  int n = 0;
  if (stage == LOBBY) return NetLink::navItems(items);
  if (coop && NetLink::lost()) { items[0] = &NetLink::okButton; return 1; }
  if (stage == SELECT) {
    for (int i = 0; i < 3; ++i) items[n++] = &heroCards[i];
    items[n++] = coop ? &hardButton : &coopButton;
  } else if (stage != ACTIVE) { items[n++] = &retryButton; items[n++] = &menuButton; }
  return n;
}
const TouchButton *navBack() {
  if (stage == LOBBY) return NetLink::back();
  if (coop && NetLink::lost()) return &NetLink::okButton;
  if (stage == SELECT) return &exitButton;
  return stage == ACTIVE ? nullptr : &menuButton;
}
int navContext() { return stage == LOBBY ? 8 + NetLink::navContext() % 4 : (int)stage + (coop ? 4 : 0); }
} // namespace BlackKnight

void beginBlackKnight() {
  GameAudio::stop();
  GameAudio::play(GameAudio::Win);
  gameState = BLACK_KNIGHT;
  if (BlackKnight::coop || BlackKnight::stage == BlackKnight::LOBBY) BlackKnight::leaveCoop();
  BlackKnight::stage = BlackKnight::SELECT;
  BlackKnight::render();
}

void updateBlackKnight(uint32_t now, bool tapped, uint16_t x, uint16_t y, uint8_t held, uint8_t pressed) {
  using namespace BlackKnight;
  if (stage == LOBBY) {
    switch (NetLink::lobbyUpdate(now, tapped, x, y)) {
      case NetLink::CANCELLED: stage = SELECT; break;
      case NetLink::JOINED:
        coop = true;
        coopClient = !NetLink::isHost;
        localIndex = coopClient ? 1 : 0;
        hero = partnerHero = -1;
        stage = SELECT;
        break;
      default: break;
    }
    if (tapped || now - lastFrame >= 100) { lastFrame = now; render(); }
    return;
  }
  if (coop) {
    pollCoop(now);
    if (NetLink::lost()) {
      if (tapped && NetLink::okButton.contains(x, y)) { leaveCoop(); GameAudio::play(GameAudio::Click); render(); }
      else if (now - lastFrame >= 200) { lastFrame = now; render(); }
      return;
    }
  }
  if (tapped && exitButton.contains(x, y)) {
    if (coop) leaveCoop();
    drawHomeMenu();
    return;
  }
  if (stage == SELECT) {
    if (tapped && !coop && coopButton.contains(x, y)) {
      NetLink::begin("BK1");
      stage = LOBBY;
      GameAudio::play(GameAudio::Click);
      render();
      return;
    }
    if (tapped && coop && hardButton.contains(x, y)) {
      hard = !hard;
      const uint8_t msg[2] = {'D', (uint8_t)hard};
      NetLink::send(msg, 2);
      GameAudio::play(hard ? GameAudio::Warning : GameAudio::Click);
      render();
      return;
    }
    for (int i = 0; i < 3; ++i)
      if (tapped && heroCards[i].contains(x, y)) {
        if (!coop) { hero = i; hard = false; startFight(i, -1, 0); return; }
        if (hero >= 0) break;  // Already picked; waiting for the partner.
        hero = i;
        const uint8_t msg[2] = {'H', (uint8_t)i};
        NetLink::send(msg, 2);
        GameAudio::play(GameAudio::Click);
        if (!coopClient && partnerHero >= 0) hostStart(0);
      }
    if (coop && (tapped || now - lastFrame >= 100)) { lastFrame = now; render(); }
    return;
  }
  if (stage == VICTORY || stage == DEFEAT) {
    if (tapped && retryButton.contains(x, y)) {
      if (coopClient) { const uint8_t msg = 'R'; NetLink::send(&msg, 1); GameAudio::play(GameAudio::Click); }
      else if (coop) hostStart(nextLevel());
      else startFight(hero, -1, nextLevel());
      return;
    }
    if (tapped && menuButton.contains(x, y)) {
      if (coop) leaveCoop();
      drawHomeMenu();
      return;
    }
  }
  pendingPresses |= pressed;
  if (now - lastFrame < 33) return;
  const float dt = min(0.05f, (now - lastFrame) / 1000.0f);
  lastFrame = now;
  if (coopClient) {
    // Send this console's buttons; the host's snapshot drives what we draw.
    if (pendingPresses & 4) ++inputCounts[0];
    if (pendingPresses & 8) ++inputCounts[1];
    pendingPresses = 0;
    const uint8_t msg[4] = {'I', held, inputCounts[0], inputCounts[1]};
    NetLink::sendFast(msg, 4);
    render();
    return;
  }
  const uint8_t heldBoth[2] = {held, remoteHeld}, pressedBoth[2] = {pendingPresses, remotePressed};
  step(dt, heldBoth, pressedBoth);
  pendingPresses = 0;
  remotePressed = 0;
  if (coop) sendSnapshot();
  render();
}
