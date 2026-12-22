#pragma once
#include <Preferences.h>
#include "GameAudio.h"
#include "GameGfx.h"
#include "art/TruckArt.h"
#include "art/TruckTracks.h"
#include <math.h>

// Mud Stompers: top-down monster truck racing. Each dirt track fits on one
// screen, walled in by tires, with whoop bumps, jumps, crushed cars to hop
// over and mud that slows you down. Race three CPU trucks for three laps.
//
// Buttons: P0/P1 steer left/right, P2 is the gas, and P3 is nitro while the
// gas is held (on its own it backs up). Nitro refills slowly and with every
// big jump. Or touch the screen: the truck drives toward your finger.
// P0+P1 together, or the pause icon, pauses.
//
// Terrain comes from the track's map (see tools/art/trucks.py): walls are
// solid, the berm and mud are slow, bumps and crushed cars bounce trucks up,
// and ramps launch them. Laps are counted on waypoints along the racing line.
namespace MudStompers {
using GameGfx::rgb;
using TruckTracks::waypointCount;

enum Stage { MENU, COUNTDOWN, RACE, PAUSED, RESULTS };
enum Terrain : uint8_t { SOLID, DIRT, BERM, BUMPS, RAMP, MUD, CRUSH };
enum Level { ROOKIE, PRO, LEGEND };
const char *const levelNames[3] = {"ROOKIE", "PRO", "LEGEND"};
constexpr int truckCount = 4, laps = 3, trackCount = TruckTracks::trackCount;
constexpr float stepTime = 0.01f;  // Physics runs in 10 ms steps.

const GameGfx::Image *const trackImages[trackCount] = {&TruckArt::track0, &TruckArt::track1, &TruckArt::track2};
const GameGfx::Image *const truckFrames[32] = {
  &TruckArt::truck0, &TruckArt::truck1, &TruckArt::truck2, &TruckArt::truck3, &TruckArt::truck4,
  &TruckArt::truck5, &TruckArt::truck6, &TruckArt::truck7, &TruckArt::truck8, &TruckArt::truck9,
  &TruckArt::truck10, &TruckArt::truck11, &TruckArt::truck12, &TruckArt::truck13, &TruckArt::truck14,
  &TruckArt::truck15, &TruckArt::truck16, &TruckArt::truck17, &TruckArt::truck18, &TruckArt::truck19,
  &TruckArt::truck20, &TruckArt::truck21, &TruckArt::truck22, &TruckArt::truck23, &TruckArt::truck24,
  &TruckArt::truck25, &TruckArt::truck26, &TruckArt::truck27, &TruckArt::truck28, &TruckArt::truck29,
  &TruckArt::truck30, &TruckArt::truck31};

// Truck 0 is the player's.
const char *const truckNames[truckCount] = {"YOU", "BLUE BOULDER", "SWAMP HOG", "GOLD RUSH"};
const uint16_t truckColors[truckCount] = {rgb(219,0,0), rgb(0,73,255), rgb(0,182,36), rgb(255,182,0)};
// CPU top speed, as a share of the player's, for each level.
const float cpuSkill[3][truckCount] = {{1, 0.80f, 0.84f, 0.78f}, {1, 0.91f, 0.95f, 0.89f}, {1, 0.99f, 1.03f, 0.97f}};
const float cpuLane[truckCount] = {0, -6, 6, 0};

// How each surface drives: grip (how quickly sideways sliding stops) and the
// share of top speed it allows.
struct Surface { float grip, top; };
const Surface surfaces[7] = {{8, 0.5f}, {8, 1}, {6, 0.72f}, {6, 0.9f}, {8, 1}, {2.2f, 0.5f}, {5, 0.8f}};
constexpr float topSpeed = 80, nitroSpeed = 125, gravity = 450;

struct Truck {
  float x, y, vx, vy, heading, z, vz;
  float nitro, air, skill, sinceWaypoint, reverseFor, reverseSteer, boostFor, wrongWay;
  bool airborne, fromRamp, boosting;
  int next, lap;            // The next waypoint, and how many times it has crossed the line.
  uint32_t finishedAt;      // Race time at the finish, 0 until then.
  uint8_t markTick;
};
Truck trucks[truckCount];
int order[truckCount];      // Truck indexes, leader first.

struct Input { float steer; bool gas, reverse, boost; };

// Dust, mud and nitro flames.
struct Puff { float x, y, vx, vy; uint16_t color, life; uint32_t born; uint8_t size; };
constexpr int maxPuffs = 80;
Puff puffs[maxPuffs];
int puffNext = 0;
// Tire marks pressed into the dirt during a race.
struct Mark { int16_t x, y; };
constexpr int maxMarks = 700;
Mark marks[maxMarks];
int markNext = 0, markCount = 0;

Stage stage = MENU, pausedFrom = RACE;
Level level = PRO;
int lastLight = -1;
int trackIndex = 0;
uint32_t countdownAt = 0, raceStart = 0, pausedAt = 0, lastFrame = 0, lastStep = 0, doneAt = 0;
uint32_t lapStart = 0, lastLap = 0, bestLap = 0, soundAt = 0, cpusDoneAt = 0;
uint32_t bestTime[trackCount];
uint8_t bestPlace[trackCount];
bool newRecord = false;
int finalPlace = 0;
uint32_t finalTimes[truckCount];
// Words that pop up: a banner across the middle, and a callout by the player's truck.
char bannerText[16], calloutText[12];
uint32_t bannerAt = 0, calloutAt = 0;
uint16_t bannerColor = 0, calloutColor = 0;

const TouchButton backButton = {8, 6, 60, 25};
TouchButton trackButtons[trackCount];
const TouchButton levelButton = {6, 164, 150, 30};
const TouchButton pauseButton = {288, 0, 32, 18};
const TouchButton resumeButton = {50, 140, 104, 38}, quitButton = {166, 140, 104, 38};
const TouchButton againButton = {40, 198, 112, 34}, tracksButton = {168, 198, 112, 34};

const TruckTracks::Track &track() { return TruckTracks::tracks[trackIndex]; }

Terrain terrainAt(float fx, float fy) {
  if (fx < 0 || fy < 0 || fx >= 320 || fy >= 240) return SOLID;
  const int cx = (int)fx / TruckTracks::cellSize, cy = (int)fy / TruckTracks::cellSize;
  const uint8_t b = track().map[cy * (TruckTracks::mapWidth / 2) + cx / 2];
  return (Terrain)((cx & 1) ? b >> 4 : b & 15);
}

float wrapAngle(float a) {
  while (a > PI) a -= 2 * PI;
  while (a < -PI) a += 2 * PI;
  return a;
}
float speedOf(const Truck &t) { return sqrtf(t.vx * t.vx + t.vy * t.vy); }
float distTo(const Truck &t, const int16_t *w) { return hypotf(t.x - w[0], t.y - w[1]); }

void puff(float x, float y, float vx, float vy, uint16_t color, uint16_t life, uint32_t now, uint8_t size) {
  puffs[puffNext] = {x, y, vx, vy, color, life, now, size};
  puffNext = (puffNext + 1) % maxPuffs;
}
void banner(const char *text, uint16_t color, uint32_t now) {
  snprintf(bannerText, sizeof(bannerText), "%s", text);
  bannerColor = color;
  bannerAt = now;
}
void callout(const char *text, uint16_t color, uint32_t now) {
  snprintf(calloutText, sizeof(calloutText), "%s", text);
  calloutColor = color;
  calloutAt = now;
}
// Sounds for the player's own truck, not too often.
void sound(GameAudio::Effect e, uint32_t now) {
  if (now - soundAt < 150) return;
  soundAt = now;
  GameAudio::play(e);
}

// ---- Racing -----------------------------------------------------------------------------
void startRace(int index, uint32_t now) {
  trackIndex = index;
  const TruckTracks::Track &tr = track();
  // The player starts at the back, except for rookies.
  const int slots[truckCount] = {level == ROOKIE ? 0 : 2, level == ROOKIE ? 2 : 0, 1, 3};
  for (int k = 0; k < truckCount; ++k) {
    Truck &t = trucks[k];
    t = {};
    t.x = tr.grid[slots[k]][0];
    t.y = tr.grid[slots[k]][1];
    t.heading = tr.heading;
    t.nitro = 50;
    t.skill = cpuSkill[level][k];
    order[k] = k;
  }
  memset(puffs, 0, sizeof(puffs));
  markCount = markNext = 0;
  bannerAt = calloutAt = 0;
  lastLap = bestLap = 0;
  newRecord = false;
  doneAt = cpusDoneAt = 0;
  lastLight = -1;
  stage = COUNTDOWN;
  countdownAt = now;
  GameAudio::stop();
}

void crossLine(Truck &t, int k, uint32_t now) {
  ++t.lap;
  if (k == 0 && !t.finishedAt) {
    if (t.lap >= 2) {
      lastLap = now - lapStart;
      if (!bestLap || lastLap < bestLap) bestLap = lastLap;
    }
    lapStart = now;
    if (t.lap == laps) banner("FINAL LAP!", COLOR_GOLD, now);
  }
  if (t.lap > laps && !t.finishedAt) {
    t.finishedAt = max<uint32_t>(1, now - raceStart);
    if (k == 0) { doneAt = now; GameAudio::play(GameAudio::Start); }
  }
}

// True if the straight line between two points stays off the walls.
bool clearPath(float x0, float y0, float x1, float y1) {
  for (int i = 1; i <= 4; ++i)
    if (terrainAt(x0 + (x1 - x0) * i / 5, y0 + (y1 - y0) * i / 5) == SOLID) return false;
  return true;
}

// Waypoints are passed in order; the one at index 0 is the start line. They
// only count when in sight, so a hairpin's other side can't be reached
// through the wall.
void advance(Truck &t, int k, uint32_t now) {
  const auto &w = track().waypoints;
  for (int guard = 0; guard < 2; ++guard) {
    const int n = t.next, n2 = (n + 1) % waypointCount;
    const float d1 = distTo(t, w[n]), d2 = distTo(t, w[n2]);
    const bool reach = (d1 < 26 && clearPath(t.x, t.y, w[n][0], w[n][1])) ||
                       (d2 < d1 && d2 < 40 && clearPath(t.x, t.y, w[n2][0], w[n2][1]));
    if (!reach) break;
    if (n == 0) crossLine(t, k, now);
    t.next = n2;
    t.sinceWaypoint = 0;
  }
}

float progress(const Truck &t) {
  if (t.finishedAt) return 1e6f - t.finishedAt * 0.001f;
  return t.lap * waypointCount + t.next - distTo(t, track().waypoints[t.next]) / 200;
}

void rank() {
  for (int i = 1; i < truckCount; ++i)
    for (int j = i; j > 0 && progress(trucks[order[j]]) > progress(trucks[order[j - 1]]); --j) {
      const int s = order[j]; order[j] = order[j - 1]; order[j - 1] = s;
    }
}
int placeOf(int k) { for (int i = 0; i < truckCount; ++i) if (order[i] == k) return i + 1; return truckCount; }

// The CPU drives toward a point between its next two waypoints (or straight
// at the next one when a wall is in the way), keeping to its own lane,
// lifting off for sharp turns, boosting on straights, and backing out when
// it stops getting anywhere.
Input cpuInput(Truck &t, float dt) {
  const auto &w = track().waypoints;
  const int n = t.next, n2 = (n + 1) % waypointCount;
  float dx = w[n2][0] - w[n][0], dy = w[n2][1] - w[n][1];
  const float len = max(1.0f, sqrtf(dx * dx + dy * dy));
  const int k = (int)(&t - trucks);
  float tx = (w[n][0] + w[n2][0]) * 0.5f - dy / len * cpuLane[k], ty = (w[n][1] + w[n2][1]) * 0.5f + dx / len * cpuLane[k];
  if (!clearPath(t.x, t.y, tx, ty)) { tx = w[n][0]; ty = w[n][1]; }
  const float diff = wrapAngle(atan2f(ty - t.y, tx - t.x) - t.heading);
  Input in = {constrain(diff * 2.5f, -1.0f, 1.0f), true, false, false};
  const float speed = speedOf(t);
  if (fabsf(diff) > 1.1f && speed > 45) in.gas = false;
  if (t.boostFor > 0) { t.boostFor -= dt; in.boost = true; }
  else if (t.nitro > 40 && fabsf(diff) < 0.15f && random(1000) < (level == ROOKIE ? 2 : level == PRO ? 4 : 7)) t.boostFor = 0.8f;
  if (t.sinceWaypoint > 2.5f && t.reverseFor <= 0) {
    t.reverseFor = 0.9f;
    t.reverseSteer = random(2) ? 1 : -1;
    t.sinceWaypoint = 1;
  }
  if (t.reverseFor > 0) {
    t.reverseFor -= dt;
    in = {t.reverseSteer, false, true, false};
  }
  return in;
}

Input playerInput(bool touching, uint16_t x, uint16_t y, uint8_t held) {
  const Truck &t = trucks[0];
  Input in = {(float)((held & 2) != 0) - (float)((held & 1) != 0), (held & 4) != 0, false, false};
  in.boost = (held & 8) && in.gas;
  in.reverse = (held & 8) && !in.gas;
  if (touching && !pauseButton.contains(x, y) && hypotf(x - t.x, y - t.y) > 16) {
    const float diff = wrapAngle(atan2f(y - t.y, x - t.x) - t.heading);
    in.steer = constrain(diff * 2.0f, -1.0f, 1.0f);
    in.gas = true;
  }
  return in;
}

bool blocked(const Truck &t) {
  static const int8_t ring[8][2] = {{7,0},{5,5},{0,7},{-5,5},{-7,0},{-5,-5},{0,-7},{5,-5}};
  for (const auto &o : ring) if (terrainAt(t.x + o[0], t.y + o[1]) == SOLID) return true;
  return false;
}

void addMarks(Truck &t) {
  if (++t.markTick % 3) return;
  const float ch = cosf(t.heading), sh = sinf(t.heading);
  for (int side = -1; side <= 1; side += 2) {
    marks[markNext] = {(int16_t)(t.x - ch * 7 - sh * 6 * side), (int16_t)(t.y - sh * 7 + ch * 6 * side)};
    markNext = (markNext + 1) % maxMarks;
    markCount = min(markCount + 1, maxMarks);
  }
}

void step(Truck &t, int k, const Input &in, float dt, uint32_t now) {
  const Terrain under = terrainAt(t.x, t.y);
  const Surface &sf = surfaces[under];
  // Steering: tight turns even when slow, and only a little in the air.
  float ch = cosf(t.heading), sh = sinf(t.heading);
  float vf = t.vx * ch + t.vy * sh;
  const float turn = 3.0f * constrain(0.5f + fabsf(vf) / 60, 0.5f, 1.0f) * (t.airborne ? 0.35f : 1);
  t.heading = wrapAngle(t.heading + in.steer * turn * dt * (vf < -3 ? -1 : 1));
  ch = cosf(t.heading); sh = sinf(t.heading);
  vf = t.vx * ch + t.vy * sh;
  float vr = -t.vx * sh + t.vy * ch;
  t.boosting = false;
  t.nitro = min(100.0f, t.nitro + 2.5f * dt);
  if (!t.airborne) {
    if (in.gas) vf += (vf < 0 ? 260 : 140) * dt;
    else if (in.reverse) vf = max(-32.0f, vf - (vf > 0 ? 200 : 90) * dt);
    else vf -= (vf > 0 ? 1 : -1) * min(fabsf(vf), 60 * dt);
    if (in.boost && in.gas && t.nitro > 0) { vf += 200 * dt; t.nitro = max(0.0f, t.nitro - 35 * dt); t.boosting = true; }
    const float top = (t.boosting ? nitroSpeed : topSpeed * t.skill) * sf.top;
    if (vf > top) vf = max(top, vf - 220 * dt);
    vr /= 1 + sf.grip * dt;
    // Ramps launch trucks; bumps and crushed cars bounce them.
    if (under == RAMP && vf > 25) {
      t.airborne = t.fromRamp = true;
      t.vz = min(160.0f, 50 + vf * 1.1f);
      t.air = 0;
    } else if ((under == BUMPS || under == CRUSH) && fabsf(vf) > 18) {
      t.airborne = true;
      t.fromRamp = false;
      t.vz = under == CRUSH ? 50 + fabsf(vf) * 0.5f : 26 + fabsf(vf) * 0.32f;
      t.air = 0;
      if (under == CRUSH) {
        for (int i = 0; i < 3; ++i) puff(t.x, t.y, random(-30, 31), random(-30, 31), i ? rgb(182,182,219) : COLOR_GOLD, 260, now, 1);
        if (k == 0) sound(GameAudio::Crash, now);
      }
    }
    if (fabsf(vr) > 14 || under == MUD || (in.gas && vf < 25 && vf > 2)) addMarks(t);
    // Dust behind, or mud flung up.
    const float speed = fabsf(vf);
    if (speed > 30 && random(100) < (under == MUD ? 45 : 14)) {
      const bool mud = under == MUD;
      puff(t.x - ch * 10 + random(-4, 5), t.y - sh * 10 + random(-4, 5), -ch * 15 + random(-12, 13) * (mud ? 3 : 1),
           -sh * 15 + random(-12, 13) * (mud ? 3 : 1), mud ? rgb(73,36,0) : rgb(182,146,109), mud ? 350 : 500, now, mud ? 2 : 3);
    }
  } else {
    // In the air: keep flying, and come down.
    t.air += dt;
    t.z += t.vz * dt;
    t.vz -= gravity * dt;
    if (t.z <= 0) {
      t.z = 0;
      const bool hard = t.vz < -90;
      t.vz = hard ? -t.vz * 0.22f : 0;
      t.airborne = hard;
      if (t.fromRamp) {
        for (int i = 0; i < 8; ++i) {
          const float a = i * PI / 4;
          puff(t.x + cosf(a) * 8, t.y + sinf(a) * 8, cosf(a) * 35, sinf(a) * 35, rgb(182,146,109), 450, now, 3);
        }
        if (t.air > 0.35f) {
          t.nitro = min(100.0f, t.nitro + 20);
          if (k == 0) { callout("BIG AIR!", COLOR_GOLD, now); sound(GameAudio::Pop, now); }
        }
        t.fromRamp = false;
      }
    }
  }
  if (t.boosting && random(100) < 70)
    puff(t.x - ch * 12, t.y - sh * 12, -ch * 40 + random(-10, 11), -sh * 40 + random(-10, 11), random(2) ? rgb(255,219,0) : rgb(255,109,0), 180, now, 2);
  t.vx = vf * ch - vr * sh;
  t.vy = vf * sh + vr * ch;
  t.x += t.vx * dt;
  t.y += t.vy * dt;
  // Bounce off the tire walls.
  static const int8_t ring[8][2] = {{7,0},{5,5},{0,7},{-5,5},{-7,0},{-5,-5},{0,-7},{5,-5}};
  float nx = 0, ny = 0;
  for (const auto &o : ring) if (terrainAt(t.x + o[0], t.y + o[1]) == SOLID) { nx -= o[0]; ny -= o[1]; }
  if (nx != 0 || ny != 0 || blocked(t)) {
    float len = sqrtf(nx * nx + ny * ny);
    if (len < 0.01f) { nx = -t.vx; ny = -t.vy; len = max(0.01f, sqrtf(nx * nx + ny * ny)); }
    nx /= len; ny /= len;
    for (int i = 0; i < 8 && blocked(t); ++i) { t.x += nx; t.y += ny; }
    const float vn = t.vx * nx + t.vy * ny;
    if (vn < 0) {
      t.vx = (t.vx - 1.4f * vn * nx) * 0.88f;
      t.vy = (t.vy - 1.4f * vn * ny) * 0.88f;
      if (-vn > 35) {
        for (int i = 0; i < 3; ++i) puff(t.x - nx * 7, t.y - ny * 7, nx * 30 + random(-20, 21), ny * 30 + random(-20, 21), rgb(146,146,146), 300, now, 2);
        if (k == 0) sound(GameAudio::Hit, now);
      }
    }
  }
}

// Trucks shove each other apart unless one is flying over the other.
void collide(uint32_t now) {
  for (int i = 0; i < truckCount; ++i)
    for (int j = i + 1; j < truckCount; ++j) {
      Truck &a = trucks[i], &b = trucks[j];
      if (fabsf(a.z - b.z) > 10) continue;
      float dx = b.x - a.x, dy = b.y - a.y;
      const float d = sqrtf(dx * dx + dy * dy);
      if (d >= 17 || d < 0.01f) continue;
      dx /= d; dy /= d;
      // Shove apart, but never through a wall.
      const float push = (17 - d) / 2;
      a.x -= dx * push; a.y -= dy * push;
      if (blocked(a)) { a.x += dx * push; a.y += dy * push; }
      b.x += dx * push; b.y += dy * push;
      if (blocked(b)) { b.x -= dx * push; b.y -= dy * push; }
      const float rv = (b.vx - a.vx) * dx + (b.vy - a.vy) * dy;
      if (rv < 0) {
        const float j2 = -0.75f * rv;
        a.vx -= j2 * dx; a.vy -= j2 * dy;
        b.vx += j2 * dx; b.vy += j2 * dy;
        if (i == 0 && -rv > 30) sound(GameAudio::Crash, now);
      }
    }
}

void simulate(uint32_t now, const Input &player) {
  // CPUs that are far behind the player speed up a little; far ahead, they ease off.
  const float lead = progress(trucks[0]);
  for (int k = 1; k < truckCount; ++k) {
    const float gap = progress(trucks[k]) - lead;
    trucks[k].skill = cpuSkill[level][k] + (gap < -6 ? 0.06f : gap > 8 ? (level == ROOKIE ? -0.1f : -0.05f) : 0);
  }
  int steps = 0;
  while ((int32_t)(now - lastStep) >= 10 && steps < 6) {
    lastStep += 10;
    ++steps;
    for (int k = 0; k < truckCount; ++k) {
      Truck &t = trucks[k];
      t.sinceWaypoint += stepTime;
      const Input in = k == 0 && !t.finishedAt ? player : cpuInput(t, stepTime);
      step(t, k, in, stepTime, now);
      advance(t, k, now);
    }
    collide(now);
  }
  if ((int32_t)(now - lastStep) > 60) lastStep = now;  // Don't try to catch up after a stall.
  // Wrong way: facing back along the track, or far from the next waypoint.
  Truck &p = trucks[0];
  const auto &w = track().waypoints;
  const int16_t *a = w[(p.next + waypointCount - 1) % waypointCount], *b = w[p.next];
  const float fx = cosf(p.heading), fy = sinf(p.heading);
  const bool backward = (fx * (b[0] - a[0]) + fy * (b[1] - a[1])) < -0.3f * hypotf(b[0] - a[0], b[1] - a[1]) && speedOf(p) > 10;
  p.wrongWay = (backward || distTo(p, b) > 75) && !p.finishedAt ? p.wrongWay + 0.03f : 0;
  rank();
}

void loadBest() {
  Preferences prefs;
  if (!prefs.begin("stompers", true)) return;
  char key[6];
  for (int i = 0; i < trackCount; ++i) {
    snprintf(key, sizeof(key), "t%d", i); bestTime[i] = prefs.getUInt(key, 0);
    snprintf(key, sizeof(key), "p%d", i); bestPlace[i] = prefs.getUChar(key, 0);
  }
  prefs.end();
}

void finishRace(uint32_t now) {
  stage = RESULTS;
  rank();
  finalPlace = placeOf(0);
  for (int k = 0; k < truckCount; ++k) finalTimes[k] = trucks[k].finishedAt;
  const uint32_t time = trucks[0].finishedAt;
  bool save = false;
  if (time && (!bestTime[trackIndex] || time < bestTime[trackIndex])) { bestTime[trackIndex] = time; newRecord = save = true; }
  if (!bestPlace[trackIndex] || finalPlace < bestPlace[trackIndex]) { bestPlace[trackIndex] = finalPlace; save = true; }
  if (save) {
    Preferences prefs;
    if (prefs.begin("stompers", false)) {
      char key[6];
      snprintf(key, sizeof(key), "t%d", trackIndex); prefs.putUInt(key, bestTime[trackIndex]);
      snprintf(key, sizeof(key), "p%d", trackIndex); prefs.putUChar(key, bestPlace[trackIndex]);
      prefs.end();
    }
  }
  GameAudio::stop();
  GameAudio::play(finalPlace <= 3 ? GameAudio::Win : GameAudio::Lose);
}

bool engineOn() { return gameState == MUD_STOMPERS && (stage == RACE || stage == COUNTDOWN); }
float engineSpeed() { return 4 + speedOf(trucks[0]) * 0.4f; }

// ---- Drawing ----------------------------------------------------------------------------
void drawGrass(int x = 0, int y = 0, int w = 320, int h = 240, int band = 20) {
  for (int i = 0; i * band < h; ++i)
    gameFrame.fillRect(x, y + i * band, w, min(band, h - i * band), i % 2 ? rgb(73,146,0) : rgb(36,146,0));
}

void button(const TouchButton &b, const char *label, uint16_t fill) {
  gameFrame.fillRoundRect(b.x + 2, b.y + 3, b.w, b.h, 9, TFT_BLACK);
  gameFrame.fillRoundRect(b.x, b.y, b.w, b.h, 9, fill);
  gameFrame.drawRoundRect(b.x, b.y, b.w, b.h, 9, TFT_WHITE);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawCentreString(label, b.x + b.w / 2, b.y + b.h / 2 - 7, 2);
}

void formatTime(char *out, size_t n, uint32_t ms) {
  snprintf(out, n, "%lu:%02lu.%lu", (unsigned long)(ms / 60000), (unsigned long)(ms / 1000 % 60), (unsigned long)(ms / 100 % 10));
}
const char *placeName(int p) {
  static const char *const names[5] = {"-", "1ST", "2ND", "3RD", "4TH"};
  return names[constrain(p, 0, 4)];
}
uint16_t placeColor(int p) { return p == 1 ? COLOR_GOLD : p == 2 ? rgb(219,219,255) : p == 3 ? rgb(255,146,73) : rgb(182,182,182); }

int frameFor(float heading) { return ((int)lroundf(heading * 16 / PI) % 32 + 32) % 32; }

void drawTruck(const Truck &t, int k) {
  const uint8_t *remap = GameGfx::bodyRemap(truckColors[k]);
  const float scale = 1 + t.z / 55;
  GameGfx::drawImageScaled(*truckFrames[frameFor(t.heading)], (int)(t.x - t.z * 0.2f), (int)(t.y - t.z * 0.45f), scale, false, remap);
}

void drawPuffs(uint32_t now) {
  for (const Puff &p : puffs) {
    if (!p.life) continue;
    const uint32_t age = now - p.born;
    if (age >= p.life) continue;
    const float s = age / 1000.0f;
    const int x = (int)(p.x + p.vx * s), y = (int)(p.y + p.vy * s);
    const int r = p.size + (int)(age * 3 / p.life);
    if (p.size >= 3) GameGfx::screenRect(x - r, y - r, r * 2, r * 2, p.color);  // Dust: see-through.
    else gameFrame.fillRect(x, y, p.size, p.size, p.color);
  }
}

// A trophy cup in gold, silver or bronze.
void drawTrophy(int x, int y, uint16_t c) {
  gameFrame.fillRect(x - 10, y + 14, 20, 5, rgb(109,73,36));
  gameFrame.fillRect(x - 3, y + 6, 6, 9, c);
  gameFrame.fillCircle(x, y - 2, 10, c);
  gameFrame.fillRect(x - 10, y - 12, 21, 10, c);
  gameFrame.drawCircle(x - 11, y - 4, 4, c);
  gameFrame.drawCircle(x + 11, y - 4, 4, c);
  gameFrame.fillRect(x - 6, y - 10, 2, 10, TFT_WHITE);
}

void drawRace(uint32_t now) {
  drawGrass();
  GameGfx::drawImage(*trackImages[trackIndex], 0, 0);
  for (int i = 0; i < markCount; ++i) GameGfx::darkenSpan(marks[i].x, marks[i].x + 2, marks[i].y);
  for (int k = 0; k < truckCount; ++k) {
    const Truck &t = trucks[k];
    GameGfx::darkenEllipse((int)(t.x + t.z * 0.35f + 1), (int)(t.y + t.z * 0.5f + 2), 10, 9);
  }
  drawPuffs(now);
  // Low trucks first, so flying ones pass over.
  int byHeight[truckCount] = {0, 1, 2, 3};
  for (int i = 1; i < truckCount; ++i)
    for (int j = i; j > 0 && trucks[byHeight[j]].z < trucks[byHeight[j - 1]].z; --j) {
      const int s = byHeight[j]; byHeight[j] = byHeight[j - 1]; byHeight[j - 1] = s;
    }
  for (int i = 0; i < truckCount; ++i) drawTruck(trucks[byHeight[i]], byHeight[i]);
  const Truck &p = trucks[0];
  // A pointer over the player's truck at the start.
  if (stage == COUNTDOWN || now - raceStart < 2500) {
    const int px = (int)p.x, py = (int)(p.y - 18 - (now / 120) % 3);
    gameFrame.fillTriangle(px - 5, py - 6, px + 5, py - 6, px, py, TFT_WHITE);
    gameFrame.setTextColor(TFT_WHITE);
    gameFrame.drawCentreString("YOU", px, py - 16, 1);
  }
  if (calloutAt && now - calloutAt < 900) {
    const int y = (int)p.y - 26 - (int)((now - calloutAt) / 40);
    gameFrame.setTextColor(TFT_BLACK);
    gameFrame.drawCentreString(calloutText, (int)p.x + 1, y + 1, 2);
    gameFrame.setTextColor(calloutColor);
    gameFrame.drawCentreString(calloutText, (int)p.x, y, 2);
  }
  // HUD: lap and place, nitro, and the race clock.
  char text[24];
  GameGfx::darkenRect(0, 0, 320, 17);
  GameGfx::darkenRect(0, 0, 320, 17);
  snprintf(text, sizeof(text), "LAP %d/%d", constrain(p.lap, 1, laps), laps);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawString(text, 4, 1, 2);
  const int place = placeOf(0);
  gameFrame.setTextColor(placeColor(place));
  gameFrame.drawString(placeName(place), 70, 1, 2);
  gameFrame.setTextColor(rgb(255,146,0));
  gameFrame.drawString("NITRO", 110, 5, 1);
  gameFrame.drawRect(142, 4, 72, 9, rgb(146,146,146));
  const bool full = p.nitro >= 99;
  gameFrame.fillRect(143, 5, (int)(70 * p.nitro / 100), 7, p.boosting || (full && (now / 250) % 2) ? rgb(255,219,0) : rgb(255,109,0));
  const uint32_t clock = stage == COUNTDOWN ? 0 : p.finishedAt ? p.finishedAt : now - raceStart;
  formatTime(text, sizeof(text), clock);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawRightString(text, 282, 1, 2);
  gameFrame.fillRect(pauseButton.x + 11, 3, 3, 11, TFT_WHITE);
  gameFrame.fillRect(pauseButton.x + 18, 3, 3, 11, TFT_WHITE);
  const bool racing = stage == RACE || stage == PAUSED;
  if (racing && p.wrongWay > 1 && (now / 300) % 2) {
    gameFrame.setFreeFont(FSSB12);
    drawTitle("WRONG WAY!", 100, rgb(255,73,73), TFT_BLACK);
    gameFrame.setFreeFont(NULL);
  } else if (racing && bannerAt && now - bannerAt < 1500) {
    gameFrame.setFreeFont(FSSB18);
    drawTitle(bannerText, 96, bannerColor, TFT_BLACK);
    gameFrame.setFreeFont(NULL);
  }
  if (doneAt && stage == RACE) {
    gameFrame.setFreeFont(FSSB18);
    drawTitle("FINISH!", 96, placeColor(place), TFT_BLACK);
    gameFrame.setFreeFont(NULL);
  }
  // Start lights: three red, then green.
  const int32_t sinceStart = stage == COUNTDOWN ? (int32_t)(now - countdownAt) : 3000 + (int32_t)(now - raceStart);
  if (sinceStart < 3800) {
    GameGfx::darkenRect(108, 82, 104, 36);
    GameGfx::darkenRect(108, 82, 104, 36);
    gameFrame.drawRect(108, 82, 104, 36, rgb(146,146,146));
    const int lit = sinceStart / 1000;
    for (int i = 0; i < 3; ++i) {
      const bool go = lit >= 3, on = go || i < lit;
      const uint16_t c = go ? rgb(0,255,73) : on ? rgb(255,36,0) : rgb(54,18,18);
      gameFrame.fillCircle(132 + i * 28, 100, 11, c);
      if (on) GameGfx::glow(132 + i * 28, 100, 16, c);
    }
    if (lit >= 3) {
      gameFrame.setFreeFont(FSSB18);
      drawTitle("GO!", 124, rgb(0,255,73), TFT_BLACK);
      gameFrame.setFreeFont(NULL);
    }
  }
}

void drawMenu(uint32_t now) {
  drawGrass();
  drawBackButton(backButton);
  gameFrame.setFreeFont(FSSBO12);
  drawTitle("MUD STOMPERS", 8, rgb(255,146,0), rgb(73,36,0));
  gameFrame.setFreeFont(NULL);
  char text[24];
  for (int i = 0; i < trackCount; ++i) {
    TouchButton &b = trackButtons[i];
    b = {(int16_t)(6 + i * 104), 38, 100, 120};
    const bool on = i == trackIndex;
    gameFrame.fillRoundRect(b.x, b.y, b.w, b.h, 8, on ? rgb(109,73,36) : rgb(73,36,18));
    gameFrame.drawRoundRect(b.x, b.y, b.w, b.h, 8, on ? COLOR_GOLD : rgb(182,146,109));
    drawGrass(b.x + 10, b.y + 6, 80, 60, 5);
    GameGfx::drawImageScaled(*trackImages[i], b.x + 10, b.y + 6, 0.25f);
    gameFrame.setTextColor(TFT_WHITE);
    gameFrame.drawCentreString(TruckTracks::tracks[i].name, b.x + b.w / 2, b.y + 70, 2);
    if (bestTime[i]) {
      formatTime(text, sizeof(text), bestTime[i]);
      gameFrame.setTextColor(rgb(219,219,182));
      gameFrame.drawCentreString(text, b.x + b.w / 2, b.y + 88, 2);
    }
    if (bestPlace[i]) {
      if (bestPlace[i] <= 3) drawTrophy(b.x + 14, b.y + 100, placeColor(bestPlace[i]));
      gameFrame.setTextColor(placeColor(bestPlace[i]));
      gameFrame.drawCentreString(placeName(bestPlace[i]), b.x + b.w / 2, b.y + 104, 2);
    } else {
      gameFrame.setTextColor(rgb(182,146,109));
      gameFrame.drawCentreString("NOT RACED", b.x + b.w / 2, b.y + 104, 1);
    }
  }
  snprintf(text, sizeof(text), "LEVEL: %s", levelNames[level]);
  button(levelButton, text, level == ROOKIE ? rgb(0,146,73) : level == PRO ? rgb(219,109,0) : rgb(182,0,36));
  // A truck turning on the spot.
  GameGfx::darkenEllipse(240, 182, 11, 10);
  GameGfx::drawImage(*truckFrames[(now / 90) % 32], 238, 178, false, GameGfx::bodyRemap(truckColors[0]));
  GameGfx::darkenRect(0, 200, 320, 40);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawCentreString("GREEN / YELLOW STEER    RED GAS", 160, 204, 1);
  gameFrame.drawCentreString("BLACK + RED NITRO    BLACK ALONE BACKS UP", 160, 216, 1);
  gameFrame.drawCentreString("OR TOUCH WHERE YOU WANT TO DRIVE", 160, 228, 1);
  UiNavigation::draw();
}

void drawPaused() {
  GameGfx::darkenRect(0, 0, 320, 240);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawCentreString("PAUSED", 160, 90, 4);
  button(resumeButton, "RESUME", rgb(0,109,170));
  button(quitButton, "QUIT", rgb(146,0,85));
}

void drawResults(uint32_t now) {
  drawRace(now);
  GameGfx::darkenRect(20, 8, 280, 228);
  GameGfx::darkenRect(20, 8, 280, 228);
  gameFrame.drawRoundRect(20, 8, 280, 228, 10, placeColor(finalPlace));
  gameFrame.setFreeFont(FSSB18);
  char text[32];
  snprintf(text, sizeof(text), "%s PLACE!", placeName(finalPlace));
  drawTitle(text, 14, placeColor(finalPlace), TFT_BLACK);
  gameFrame.setFreeFont(NULL);
  if (finalPlace <= 3) {
    const int bounce = (int)(3 * fabsf(sinf(now / 200.0f)));
    drawTrophy(50, 34 - bounce, placeColor(finalPlace));
    drawTrophy(270, 34 - bounce, placeColor(finalPlace));
  }
  for (int i = 0; i < truckCount; ++i) {
    const int k = order[i], y = 56 + i * 24;
    gameFrame.setTextColor(placeColor(i + 1));
    gameFrame.drawString(placeName(i + 1), 34, y + 4, 2);
    GameGfx::drawImage(*truckFrames[0], 84, y + 11, false, GameGfx::bodyRemap(truckColors[k]));
    gameFrame.setTextColor(k == 0 ? COLOR_GOLD : TFT_WHITE);
    gameFrame.drawString(truckNames[k], 104, y + 4, 2);
    if (finalTimes[k]) formatTime(text, sizeof(text), finalTimes[k]);
    else snprintf(text, sizeof(text), k == 0 ? "DID NOT FINISH" : "RACING");
    gameFrame.setTextColor(rgb(182,182,219));
    gameFrame.drawRightString(text, 286, y + 4, 2);
  }
  gameFrame.setTextColor(rgb(182,182,219));
  if (bestLap) {
    formatTime(text, sizeof(text), bestLap);
    char line[40];
    snprintf(line, sizeof(line), "YOUR BEST LAP %s", text);
    gameFrame.drawCentreString(line, 160, 156, 2);
  }
  if (newRecord) {
    gameFrame.setTextColor((now / 250) % 2 ? rgb(0,255,146) : TFT_WHITE);
    gameFrame.drawCentreString("NEW TRACK RECORD!", 160, 174, 2);
  }
  button(againButton, "RACE AGAIN", rgb(0,146,73));
  button(tracksButton, "TRACKS", rgb(109,73,36));
  UiNavigation::draw();
}

void render(uint32_t now = millis()) {
  lastFrame = now;
  if (stage == MENU) drawMenu(now);
  else if (stage == RESULTS) drawResults(now);
  else if (stage == PAUSED) { drawRace(pausedAt); drawPaused(); UiNavigation::draw(); }
  else drawRace(now);
  gameFrame.pushSprite(0, 0);
}

// ---- Input ------------------------------------------------------------------------------
int navItems(const TouchButton **items) {
  int n = 0;
  if (stage == MENU) { for (int i = 0; i < trackCount; ++i) items[n++] = &trackButtons[i]; items[n++] = &levelButton; }
  else if (stage == PAUSED) { items[n++] = &resumeButton; items[n++] = &quitButton; }
  else if (stage == RESULTS) { items[n++] = &againButton; items[n++] = &tracksButton; }
  return n;  // While racing, the buttons drive.
}
const TouchButton *navBack() {
  if (stage == MENU) return &backButton;
  if (stage == PAUSED) return &resumeButton;
  if (stage == RESULTS) return &tracksButton;
  return nullptr;
}

// After the console sleeps. A paused race needs nothing: resuming already
// leaves out the time since it was paused.
void pause(uint32_t pausedFor) {
  if (stage == RACE || stage == COUNTDOWN) {
    raceStart += pausedFor; lapStart += pausedFor; lastStep += pausedFor; countdownAt += pausedFor;
    if (doneAt) doneAt += pausedFor;
    if (cpusDoneAt) cpusDoneAt += pausedFor;
  }
}

void update(uint32_t now, bool touching, bool tapped, uint16_t x, uint16_t y, uint8_t held, uint8_t pressed) {
  switch (stage) {
    case MENU:
      if (tapped) {
        if (backButton.contains(x, y)) { stage = MENU; drawGameList(); return; }
        if (levelButton.contains(x, y)) { level = (Level)((level + 1) % 3); GameAudio::play(GameAudio::Click); }
        for (int i = 0; i < trackCount; ++i)
          if (trackButtons[i].contains(x, y)) { startRace(i, now); render(now); return; }
      }
      if (tapped || now - lastFrame >= 90) render(now);
      return;
    case COUNTDOWN:
    case RACE: {
      if ((tapped && pauseButton.contains(x, y)) || ((held & 3) == 3 && (pressed & 3))) {
        pausedAt = now; pausedFrom = stage; stage = PAUSED; GameAudio::stop(); GameAudio::play(GameAudio::Click); render(now); return;
      }
      if (stage == COUNTDOWN) {
        const uint32_t since = now - countdownAt;
        const int light = since / 1000;
        if (light != lastLight) { lastLight = light; if (light < 3) GameAudio::note(440, 150); }
        if (since >= 3000) {
          stage = RACE; raceStart = lapStart = lastStep = now;
          GameAudio::note(880, 400);
        }
      } else {
        simulate(now, playerInput(touching, x, y, held));
        if (doneAt && now - doneAt > 2500) { finishRace(now); render(now); return; }
        // If the player is left far behind, the race ends 20 s after the last CPU finishes.
        if (!cpusDoneAt && trucks[1].finishedAt && trucks[2].finishedAt && trucks[3].finishedAt) cpusDoneAt = now;
        if (!doneAt && cpusDoneAt && now - cpusDoneAt > 20000) { finishRace(now); render(now); return; }
      }
      if (now - lastFrame >= 25) render(now);
      return;
    }
    case PAUSED:
      if (tapped && resumeButton.contains(x, y)) {
        const uint32_t d = now - pausedAt;
        raceStart += d; lapStart += d; lastStep += d; countdownAt += d;
        if (doneAt) doneAt += d;
        if (cpusDoneAt) cpusDoneAt += d;
        stage = pausedFrom;
      } else if (tapped && quitButton.contains(x, y)) { stage = MENU; GameAudio::stop(); }
      if (tapped || now - lastFrame >= 200) render(now);
      return;
    case RESULTS:
      // The other trucks keep lapping behind the results.
      simulate(now, Input{0, false, false, false});
      if (tapped && againButton.contains(x, y)) { startRace(trackIndex, now); render(now); return; }
      if (tapped && tracksButton.contains(x, y)) { stage = MENU; GameAudio::play(GameAudio::Click); render(now); return; }
      if (tapped || now - lastFrame >= 40) render(now);
      return;
  }
}
} // namespace MudStompers

void beginMudStompers() {
  GameAudio::stop();
  GameAudio::play(GameAudio::Click);
  gameState = MUD_STOMPERS;
  MudStompers::loadBest();
  // A race left mid-way waits paused.
  if (MudStompers::stage == MudStompers::RACE || MudStompers::stage == MudStompers::COUNTDOWN) {
    MudStompers::pausedFrom = MudStompers::stage;
    MudStompers::stage = MudStompers::PAUSED;
    MudStompers::pausedAt = millis();
  }
  MudStompers::render();
}
