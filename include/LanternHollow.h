#pragma once
#include <stdarg.h>
// Lantern Hollow: a cooperative monster-hunting board game. One to four
// heroes, each played by a person (passing the console around) or the
// computer, work together to save a little town from its monsters.
//
// Each hero turn has 4 actions: move, pick up items, work on a monster's
// puzzle, finish off a monster, or use the hero's own power. After every hero
// turn night falls: items and villagers appear and monsters prowl toward the
// nearest villager or hero. Walking villagers home calms the town; losing them
// or getting knocked out raises FEAR. Beat every monster to win. Lose if FEAR
// fills up or the nights run out.
//
// Monsters and how to beat them:
//   Gloom Moth        - light the 3 beacons with OIL, then BANISH it.
//   Bog Troll         - fix the BRIDGE with 3 PLANKS, then LURE it.
//   Clockwork Knight  - bring 4 GEARS to the CLOCK tower, then REWIND it.
namespace LanternHollow {
using GameGfx::rgb;

enum Seat : uint8_t { HUMAN, CPU, OFF };
enum Mode { SETUP, HELP, TURN, CHOOSE, NIGHT, OVER };
enum ItemType { OIL, PLANK, GEAR };
enum HeroType { LAMPLIGHTER, TINKERER, RUNNER, HEALER };
enum MonsterType { MOTH, TROLL, KNIGHT };
enum Action { ACT_MOVE, ACT_PICKUP, ACT_WORK, ACT_FINISH, ACT_SPECIAL, ACT_END };

constexpr int nodeCount = 15, heroCount = 4, monsterCount = 3, maxVillagers = 4;
constexpr int actionsPerTurn = 4, maxHearts = 4, maxBoardItems = 14;
constexpr int SQUARE = 0, CLOCK = 1, CHAPEL = 2, MANOR = 3, WOODS = 4, INN = 5, MILL = 7,
              GRAVE = 8, BRIDGE = 11, BOG = 12;

struct Node { const char *name; int16_t x, y; };
const Node nodes[nodeCount] = {
  {"SQUARE",110,128}, {"CLOCK",110,50}, {"CHAPEL",56,56}, {"MANOR",172,52}, {"WOODS",22,100},
  {"INN",66,112}, {"BAKERY",150,104}, {"MILL",192,110}, {"GRAVE",24,166}, {"SCHOOL",70,170},
  {"MARKET",146,168}, {"BRIDGE",192,170}, {"BOG",30,220}, {"FARM",104,222}, {"DOCK",174,222},
};
const uint8_t edges[][2] = {
  {0,1},{0,5},{0,6},{0,9},{0,10},{1,2},{1,3},{2,4},{2,5},{3,6},{3,7},{4,5},{4,8},{6,7},
  {7,11},{8,9},{8,12},{9,13},{10,11},{10,13},{11,14},{12,13},{13,14},
};
const uint8_t beaconNodes[3] = {CHAPEL, MILL, GRAVE};

const char *const heroNames[heroCount] = {"LAMPLIGHTER", "TINKERER", "RUNNER", "HEALER"};
const char *const heroPowers[heroCount] = {"LAMPS STOP MONSTERS", "CARRIES 6, SCAVENGES", "MOVES 2, WARNS FOLK", "HEALS, BRINGS FOLK BACK"};
const uint16_t heroColors[heroCount] = {rgb(255,219,0), rgb(255,109,0), rgb(0,219,255), rgb(255,109,170)};
const char *const monsterNames[monsterCount] = {"GLOOM MOTH", "BOG TROLL", "CLOCKWORK KNIGHT"};
const char *const shortNames[monsterCount] = {"MOTH", "TROLL", "KNIGHT"};
const uint8_t monsterStart[monsterCount] = {WOODS, BOG, MANOR};
const uint8_t monsterMoves[monsterCount] = {2, 1, 1};
const uint8_t monsterPower[monsterCount] = {1, 2, 1};
const char *const itemNames[3] = {"OIL", "PLANK", "GEAR"};
const uint16_t villagerColors[maxVillagers] = {TFT_WHITE, rgb(146,255,170), rgb(219,182,255), rgb(255,219,170)};
const char *const levelNames[3] = {"EASY", "MEDIUM", "HARD"};
const uint8_t fearLimits[3] = {8, 7, 6}, nightCounts[3] = {32, 30, 26};

const TouchButton setupBack = {8, 6, 60, 25};
const TouchButton seatButtons[heroCount] = {{30,40,260,28},{30,71,260,28},{30,102,260,28},{30,133,260,28}};
const TouchButton levelButton = {30, 166, 260, 26};
const TouchButton helpButton = {30, 202, 124, 30};
const TouchButton startButton = {166, 202, 124, 30};
const TouchButton exitButton = {2, 2, 40, 20};
const TouchButton actionButtons[6] = {{224,72,94,20},{224,94,94,20},{224,116,94,20},{224,138,94,20},{224,160,94,20},{224,182,94,20}};
const TouchButton monsterChips[monsterCount] = {{124,2,44,20},{170,2,44,20},{216,2,44,20}};
const TouchButton againButton = {48, 150, 106, 32};
const TouchButton menuButton = {166, 150, 106, 32};
TouchButton nodeButtons[nodeCount];

struct Hero { uint8_t at, hearts; uint8_t items[3]; };
struct Monster { uint8_t at; bool inGame, defeated; };
struct Villager { uint8_t at, home; bool active; };

Seat seats[heroCount] = {HUMAN, OFF, OFF, CPU};
int level = 1;
Mode mode = SETUP;
Hero heroes[heroCount];
Monster monsters[monsterCount];
Villager villagers[maxVillagers];
uint8_t itemsAt[nodeCount][3];
uint8_t beaconLit = 0;   // Bit per beacon.
int bridgePlanks = 0, clockGears = 0;
int lamps[2] = {-1, -1};
int fear = 0, fearLimit = 7, nightsLeft = 30, lostVillagers = 0;
int turnHero = 0, actionsLeft = actionsPerTurn;
bool broughtBack = false, won = false;
const char *overReason = "";
char toast[52] = "";
uint16_t toastColor = TFT_WHITE;
uint32_t toastUntil = 0, lastFrame = 0, nextAt = 0;

// Night: an intro, then each acting monster moves step by step and attacks.
int nightStage = 0, actors[2], actorCount = 0, actorIdx = 0, stepsLeft = 0;

uint8_t nbr[nodeCount][6], nbrCount[nodeCount], dist[nodeCount][nodeCount];
bool graphReady = false;

void buildGraph() {
  if (graphReady) return;
  graphReady = true;
  for (auto &e : edges) {
    nbr[e[0]][nbrCount[e[0]]++] = e[1];
    nbr[e[1]][nbrCount[e[1]]++] = e[0];
  }
  for (int s = 0; s < nodeCount; ++s) {
    for (int t = 0; t < nodeCount; ++t) dist[s][t] = 255;
    uint8_t queue[nodeCount];
    int head = 0, tail = 0;
    dist[s][s] = 0; queue[tail++] = s;
    while (head < tail) {
      const int a = queue[head++];
      for (int k = 0; k < nbrCount[a]; ++k) {
        const int b = nbr[a][k];
        if (dist[s][b] == 255) { dist[s][b] = dist[s][a] + 1; queue[tail++] = b; }
      }
    }
  }
  for (int i = 0; i < nodeCount; ++i) nodeButtons[i] = {(int16_t)(nodes[i].x - 11), (int16_t)(nodes[i].y - 11), 22, 22};
}

void say(uint16_t color, const char *format, ...) {
  va_list args;
  va_start(args, format);
  vsnprintf(toast, sizeof(toast), format, args);
  va_end(args);
  toastColor = color;
  toastUntil = millis() + 2200;
}

// ---- Board state helpers ------------------------------------------------------------------
inline bool active(int h) { return seats[h] != OFF; }
inline bool lit(int n) { return lamps[0] == n || lamps[1] == n; }
inline bool monsterLive(int m) { return monsters[m].inGame && !monsters[m].defeated; }
int carried(const Hero &h) { return h.items[0] + h.items[1] + h.items[2]; }
int capacity(int h) { return h == TINKERER ? 6 : 3; }
int beaconsLeft() { return 3 - __builtin_popcount(beaconLit); }
bool puzzleDone(int m) {
  return m == MOTH ? beaconLit == 7 : m == TROLL ? bridgePlanks >= 3 : clockGears >= 4;
}
// How many more of an item the monsters still need.
int stillNeeded(int type) {
  if (type == OIL) return monsterLive(MOTH) ? beaconsLeft() : 0;
  if (type == PLANK) return monsterLive(TROLL) ? 3 - bridgePlanks : 0;
  return monsterLive(KNIGHT) ? 4 - clockGears : 0;
}
int monsterAt(int n) {
  for (int m = 0; m < monsterCount; ++m) if (monsterLive(m) && monsters[m].at == n) return m;
  return -1;
}
bool heroAt(int n) {
  for (int h = 0; h < heroCount; ++h) if (active(h) && heroes[h].at == n) return true;
  return false;
}
bool villagerAt(int n) {
  for (auto &v : villagers) if (v.active && v.at == n) return true;
  return false;
}
int boardItems() {
  int n = 0;
  for (auto &it : itemsAt) n += it[0] + it[1] + it[2];
  return n;
}

// First step from "from" toward the nearest goal node; monsters can't walk
// into lit nodes. Returns -1 if no goal is reachable.
int stepToward(int from, const bool *goal, bool avoidLit) {
  int8_t first[nodeCount];
  bool seen[nodeCount] = {};
  uint8_t queue[nodeCount];
  int head = 0, tail = 0;
  seen[from] = true; queue[tail++] = from; first[from] = -1;
  while (head < tail) {
    const int a = queue[head++];
    if (goal[a] && a != from) return first[a];
    for (int k = 0; k < nbrCount[a]; ++k) {
      const int b = nbr[a][k];
      if (seen[b] || (avoidLit && lit(b))) continue;
      seen[b] = true;
      first[b] = a == from ? b : first[a];
      queue[tail++] = b;
    }
  }
  return -1;
}

int randomNode(bool avoidMonsters) {
  for (int tries = 0; tries < 40; ++tries) {
    const int n = random(nodeCount);
    if (!avoidMonsters || monsterAt(n) < 0) return n;
  }
  return SQUARE;
}

void placeItem() {
  if (boardItems() >= maxBoardItems) return;
  int options[3], count = 0;
  for (int t = 0; t < 3; ++t) if (stillNeeded(t) > 0) options[count++] = t;
  const int type = count ? options[random(count)] : random(3);
  ++itemsAt[randomNode(true)][type];
}

void spawnVillager() {
  for (auto &v : villagers) {
    if (v.active) continue;
    v.at = randomNode(true);
    do v.home = random(nodeCount); while (dist[v.at][v.home] < 2);
    v.active = true;
    return;
  }
}

void addFear(int amount) { fear = min(fearLimit, fear + amount); }

// ---- Pictures ------------------------------------------------------------------------------
void drawHero(int type, int x, int y, int s = 1) {
  const uint16_t c = heroColors[type];
  gameFrame.fillTriangle(x, y - 2 * s, x - 4 * s, y + 4 * s, x + 4 * s, y + 4 * s, TFT_BLACK);
  gameFrame.fillTriangle(x, y - 1 * s, x - 3 * s, y + 3 * s, x + 3 * s, y + 3 * s, c);
  gameFrame.fillCircle(x, y - 3 * s, 2 * s + 1, TFT_BLACK);
  gameFrame.fillCircle(x, y - 3 * s, 2 * s, c);
  if (s > 1) {
    // Each hero's tool: lamp, wrench, shoe wing, heart.
    if (type == LAMPLIGHTER) { gameFrame.fillCircle(x + 6 * s, y, 2 * s, rgb(255,255,170)); GameGfx::glow(x + 6 * s, y, 4 * s, rgb(255,219,0)); }
    else if (type == TINKERER) gameFrame.drawWideLine(x + 4 * s, y + 3 * s, x + 7 * s, y - 2 * s, 2, rgb(182,182,170));
    else if (type == RUNNER) gameFrame.fillTriangle(x - 5 * s, y + 2 * s, x - 9 * s, y, x - 7 * s, y + 4 * s, TFT_WHITE);
    else { gameFrame.fillCircle(x + 5 * s, y - 1 * s, s + 1, rgb(255,36,85)); gameFrame.fillCircle(x + 7 * s, y - 1 * s, s + 1, rgb(255,36,85));
           gameFrame.fillTriangle(x + 4 * s - 1, y, x + 8 * s + 1, y, x + 6 * s, y + 3 * s, rgb(255,36,85)); }
  }
}

void drawMonster(int type, int x, int y, uint32_t now) {
  if (type == MOTH) {
    const int flap = (now / 150) % 2 ? 2 : 0;
    const uint16_t wing = rgb(146,73,219), edge = rgb(73,0,146);
    for (int d = -1; d <= 1; d += 2) {
      gameFrame.fillTriangle(x, y - 1, x + d * 11, y - 8 + flap, x + d * 9, y + 4 - flap, edge);
      gameFrame.fillTriangle(x, y - 1, x + d * 9, y - 6 + flap, x + d * 7, y + 3 - flap, wing);
      gameFrame.fillCircle(x + d * 6, y - 2, 1, rgb(255,219,0));
      gameFrame.drawLine(x, y - 5, x + d * 3, y - 10, edge);
    }
    gameFrame.fillEllipse(x, y, 2, 6, rgb(36,0,73));
    gameFrame.drawPixel(x - 1, y - 4, rgb(255,255,0));
    gameFrame.drawPixel(x + 1, y - 4, rgb(255,255,0));
  } else if (type == TROLL) {
    const uint16_t skin = rgb(73,146,36);
    gameFrame.fillTriangle(x - 8, y - 6, x - 4, y - 5, x - 6, y - 1, skin);
    gameFrame.fillTriangle(x + 8, y - 6, x + 4, y - 5, x + 6, y - 1, skin);
    gameFrame.fillCircle(x, y, 8, rgb(0,73,0));
    gameFrame.fillCircle(x, y, 7, skin);
    gameFrame.fillEllipse(x, y + 3, 4, 3, rgb(146,182,73));
    gameFrame.fillCircle(x - 3, y - 3, 2, TFT_WHITE);
    gameFrame.fillCircle(x + 3, y - 3, 2, TFT_WHITE);
    gameFrame.drawPixel(x - 3, y - 3, TFT_BLACK);
    gameFrame.drawPixel(x + 3, y - 3, TFT_BLACK);
    gameFrame.fillTriangle(x - 4, y + 2, x - 2, y + 2, x - 3, y - 1, TFT_WHITE);
    gameFrame.fillTriangle(x + 2, y + 2, x + 4, y + 2, x + 3, y - 1, TFT_WHITE);
  } else {
    const uint16_t armor = rgb(146,146,170);
    gameFrame.fillTriangle(x - 2, y - 8, x + 4, y - 12, x + 2, y - 6, rgb(219,36,0));  // Plume.
    gameFrame.fillRoundRect(x - 7, y - 8, 14, 16, 4, rgb(73,73,85));
    gameFrame.fillRoundRect(x - 6, y - 7, 12, 14, 3, armor);
    gameFrame.fillRect(x - 4, y - 3, 8, 2, (now / 300) % 2 ? rgb(255,146,0) : rgb(255,219,0));
    gameFrame.drawFastVLine(x, y + 1, 5, rgb(73,73,85));
    gameFrame.drawCircle(x + 9, y + 5, 3, rgb(182,146,73));  // Wind-up key.
    gameFrame.drawPixel(x + 7, y + 4, rgb(182,146,73));
  }
}

void drawItem(int type, int x, int y) {
  if (type == OIL) {
    gameFrame.fillTriangle(x - 2, y, x + 2, y, x, y - 4, rgb(255,219,0));
    gameFrame.fillCircle(x, y + 1, 2, rgb(255,219,0));
  } else if (type == PLANK) {
    gameFrame.fillRect(x - 3, y - 1, 7, 3, rgb(182,109,36));
    gameFrame.drawFastHLine(x - 3, y + 2, 7, rgb(109,36,0));
  } else {
    gameFrame.fillCircle(x, y, 3, rgb(182,182,170));
    gameFrame.drawPixel(x, y - 4, rgb(182,182,170)); gameFrame.drawPixel(x, y + 4, rgb(182,182,170));
    gameFrame.drawPixel(x - 4, y, rgb(182,182,170)); gameFrame.drawPixel(x + 4, y, rgb(182,182,170));
    gameFrame.drawPixel(x, y, rgb(73,73,85));
  }
}

void drawVillager(int i, int x, int y) {
  gameFrame.fillRect(x - 2, y, 5, 5, TFT_BLACK);
  gameFrame.fillRect(x - 1, y + 1, 3, 4, villagerColors[i]);
  gameFrame.fillCircle(x, y - 2, 2, rgb(255,219,170));
}

void drawHouse(int i, int x, int y) {
  gameFrame.fillTriangle(x - 4, y, x + 4, y, x, y - 4, villagerColors[i]);
  gameFrame.fillRect(x - 3, y, 7, 4, villagerColors[i]);
  gameFrame.drawPixel(x, y + 2, TFT_BLACK);
}

void drawButton(const TouchButton &b, const char *label, uint16_t fill, bool enabled = true) {
  if (!enabled) fill = rgb(36,36,73);
  gameFrame.fillRoundRect(b.x, b.y, b.w, b.h, 7, fill);
  gameFrame.drawRoundRect(b.x, b.y, b.w, b.h, 7, enabled ? TFT_WHITE : rgb(73,73,109));
  gameFrame.setTextColor(enabled ? TFT_WHITE : rgb(109,109,146));
  gameFrame.drawCentreString(label, b.x + b.w / 2, b.y + b.h / 2 - 7, 2);
}

// ---- Actions -----------------------------------------------------------------------------------
Hero &me() { return heroes[turnHero]; }

bool canMoveTo(int n) {
  const int d = dist[me().at][n];
  return d >= 1 && d <= (turnHero == RUNNER ? 2 : 1);
}

int finishable() {
  const int at = me().at;
  if (monsterLive(MOTH) && puzzleDone(MOTH) && monsters[MOTH].at == at) return MOTH;
  if (monsterLive(TROLL) && puzzleDone(TROLL) && monsters[TROLL].at == at) return TROLL;
  if (monsterLive(KNIGHT) && puzzleDone(KNIGHT) && at == CLOCK) return KNIGHT;
  return -1;
}

int beaconIndex(int n) {
  for (int i = 0; i < 3; ++i) if (beaconNodes[i] == n) return i;
  return -1;
}

// Which puzzle work is possible here: 0 none, else the item type + 1.
int workHere() {
  const Hero &h = me();
  const int b = beaconIndex(h.at);
  if (b >= 0 && h.items[OIL] && monsterLive(MOTH) && !(beaconLit & (1 << b))) return OIL + 1;
  if (h.at == BRIDGE && h.items[PLANK] && stillNeeded(PLANK)) return PLANK + 1;
  if (h.at == CLOCK && h.items[GEAR] && stillNeeded(GEAR)) return GEAR + 1;
  return 0;
}

bool canPickUp() {
  if (carried(me()) >= capacity(turnHero)) return false;
  const uint8_t *it = itemsAt[me().at];
  return it[0] + it[1] + it[2] > 0;
}

bool anyHurtHere() {
  for (int h = 0; h < heroCount; ++h)
    if (active(h) && heroes[h].at == me().at && heroes[h].hearts < maxHearts) return true;
  return false;
}

int scavengeCount() {
  int n = 0;
  for (int k = 0; k < nbrCount[me().at]; ++k) {
    const uint8_t *it = itemsAt[nbr[me().at][k]];
    n += it[0] + it[1] + it[2];
  }
  const uint8_t *it = itemsAt[me().at];
  return n + it[0] + it[1] + it[2];
}

int warnCount() {
  int n = 0;
  for (auto &v : villagers) if (v.active && dist[me().at][v.at] <= 2) ++n;
  return n;
}

bool specialReady() {
  switch (turnHero) {
    case LAMPLIGHTER: return !lit(me().at);
    case TINKERER: return carried(me()) < capacity(TINKERER) && scavengeCount() > 0;
    case RUNNER: return warnCount() > 0;
    default: return anyHurtHere() || (lostVillagers > 0 && !broughtBack);
  }
}

const char *workLabel() {
  const int w = workHere();
  return w == OIL + 1 ? "LIGHT BEACON" : w == PLANK + 1 ? "FIX BRIDGE" : w == GEAR + 1 ? "ADD GEARS" : "WORK";
}
const char *finishLabel() {
  const int m = finishable();
  return m == MOTH ? "BANISH MOTH" : m == TROLL ? "LURE TROLL" : m == KNIGHT ? "REWIND CLOCK" : "DEFEAT";
}
const char *specialLabel() {
  switch (turnHero) {
    case LAMPLIGHTER: return "LIGHT LAMP";
    case TINKERER: return "SCAVENGE";
    case RUNNER: return "WARN FOLK";
    default: return anyHurtHere() || !lostVillagers ? "HEAL" : "BRING BACK";
  }
}

bool actionEnabled(int a) {
  if (mode != TURN || actionsLeft <= 0) return false;
  switch (a) {
    case ACT_MOVE: return true;
    case ACT_PICKUP: return canPickUp();
    case ACT_WORK: return workHere() != 0;
    case ACT_FINISH: return finishable() >= 0;
    case ACT_SPECIAL: return specialReady();
    default: return true;
  }
}

void checkVictory() {
  for (int m = 0; m < monsterCount; ++m) if (monsterLive(m)) return;
  won = true;
  mode = OVER;
  overReason = "Every monster is gone!";
  GameAudio::play(GameAudio::Win);
}

void lose(const char *reason) {
  won = false;
  mode = OVER;
  overReason = reason;
  GameAudio::play(GameAudio::Lose);
}

// Picks up items at one node, the most needed first.
void takeFrom(int n) {
  Hero &h = me();
  for (int pass = 0; pass < 2; ++pass)
    for (int t = 0; t < 3; ++t)
      while (itemsAt[n][t] && carried(h) < capacity(turnHero) && (pass || h.items[t] < stillNeeded(t))) {
        --itemsAt[n][t]; ++h.items[t];
      }
}

bool rescueCheck(Villager &v) {
  if (!v.active || v.at != v.home) return false;
  v.active = false;
  fear = max(0, fear - 1);
  say(COLOR_MINT, "A VILLAGER IS HOME SAFE! FEAR -1");
  GameAudio::play(GameAudio::Happy);
  return true;
}

void startNight(uint32_t now);

void spend(uint32_t now) {
  if (--actionsLeft <= 0 && mode == TURN) startNight(now + 900);
}

void doMove(int n, uint32_t now) {
  const int from = me().at;
  me().at = n;
  // Up to two villagers walk along with the hero.
  int escorted = 0;
  for (auto &v : villagers)
    if (v.active && v.at == from && escorted < 2) { v.at = n; ++escorted; rescueCheck(v); }
  GameAudio::play(GameAudio::Click);
  mode = TURN;
  spend(now);
}

void doAction(int a, uint32_t now) {
  if (!actionEnabled(a)) return;
  Hero &h = me();
  switch (a) {
    case ACT_MOVE: mode = CHOOSE; GameAudio::play(GameAudio::Click); return;
    case ACT_PICKUP: takeFrom(h.at); say(TFT_WHITE, "PICKED UP ITEMS"); GameAudio::play(GameAudio::Pop); break;
    case ACT_WORK: {
      const int type = workHere() - 1;
      if (type == OIL) {
        beaconLit |= 1 << beaconIndex(h.at);
        --h.items[OIL];
        say(rgb(255,219,0), puzzleDone(MOTH) ? "ALL BEACONS LIT! NOW BANISH THE MOTH" : "BEACON LIT!");
      } else if (type == PLANK) {
        const int use = min<int>(h.items[PLANK], 3 - bridgePlanks);
        bridgePlanks += use; h.items[PLANK] -= use;
        say(rgb(255,182,109), puzzleDone(TROLL) ? "BRIDGE FIXED! NOW LURE THE TROLL" : "BRIDGE %d/3 PLANKS", bridgePlanks);
      } else {
        const int use = min<int>(h.items[GEAR], 4 - clockGears);
        clockGears += use; h.items[GEAR] -= use;
        say(rgb(182,182,219), puzzleDone(KNIGHT) ? "CLOCK READY! REWIND IT NOW" : "CLOCK %d/4 GEARS", clockGears);
      }
      GameAudio::play(GameAudio::Happy);
      break;
    }
    case ACT_FINISH: {
      const int m = finishable();
      monsters[m].defeated = true;
      say(COLOR_MINT, m == MOTH ? "THE MOTH FLIES INTO THE LIGHT!" : m == TROLL ? "THE TROLL FELL OFF THE BRIDGE!"
                                : "THE KNIGHT WINDS DOWN AND STOPS!");
      GameAudio::play(GameAudio::Win);
      checkVictory();
      if (mode == OVER) return;
      break;
    }
    case ACT_SPECIAL:
      if (turnHero == LAMPLIGHTER) {
        if (lamps[0] >= 0) lamps[1] = lamps[0];
        lamps[0] = h.at;
        say(rgb(255,219,0), "LAMP LIT AT THE %s", nodes[h.at].name);
      } else if (turnHero == TINKERER) {
        takeFrom(h.at);
        for (int k = 0; k < nbrCount[h.at]; ++k) takeFrom(nbr[h.at][k]);
        say(TFT_WHITE, "SCAVENGED NEARBY ITEMS");
      } else if (turnHero == RUNNER) {
        bool home = false;
        for (auto &v : villagers) {
          if (!v.active || dist[h.at][v.at] > 2) continue;
          bool goal[nodeCount] = {};
          goal[v.home] = true;
          const int step = stepToward(v.at, goal, false);
          if (step >= 0) v.at = step;
          home |= rescueCheck(v);
        }
        if (!home) say(TFT_WHITE, "VILLAGERS HURRY HOME");
      } else if (anyHurtHere()) {
        for (int k = 0; k < heroCount; ++k) if (active(k) && heroes[k].at == h.at) heroes[k].hearts = maxHearts;
        say(rgb(255,109,170), "HEROES HERE ARE HEALED");
      } else {
        --lostVillagers; broughtBack = true;
        fear = max(0, fear - 1);
        say(rgb(255,109,170), "A LOST VILLAGER CAME BACK! FEAR -1");
      }
      GameAudio::play(GameAudio::Happy);
      break;
    case ACT_END:
      actionsLeft = 0;
      GameAudio::play(GameAudio::Click);
      startNight(now + 300);
      return;
  }
  spend(now);
}

// ---- Turns and nights ---------------------------------------------------------------------
void startTurn(uint32_t now) {
  mode = TURN;
  actionsLeft = actionsPerTurn;
  broughtBack = false;
  nextAt = now + 900;
  say(heroColors[turnHero], seats[turnHero] == CPU ? "%s (COMPUTER) IS UP" : "%s'S TURN", heroNames[turnHero]);
}

void startNight(uint32_t now) {
  mode = NIGHT;
  nightStage = 0;
  nextAt = now;
}

void beginNightCard(uint32_t now) {
  --nightsLeft;
  placeItem(); placeItem();
  if (level == 0) placeItem();
  const bool newcomer = random(100) < 60;
  if (newcomer) spawnVillager();
  say(rgb(182,182,255), newcomer ? "NIGHT: NEW ITEMS AND A VILLAGER" : "NIGHT FALLS... NEW ITEMS APPEAR");
  GameAudio::play(GameAudio::Sleep);
  int live[monsterCount], count = 0;
  for (int m = 0; m < monsterCount; ++m) if (monsterLive(m)) live[count++] = m;
  actorCount = min(count, level == 2 ? 2 : level == 1 ? 1 + (int)random(2) : 1);
  for (int i = 0; i < actorCount; ++i) {
    const int k = i + random(count - i);
    const int t = live[i]; live[i] = live[k]; live[k] = t;
    actors[i] = live[i];
  }
  actorIdx = 0;
  stepsLeft = actorCount ? monsterMoves[actors[0]] + (level == 2) : 0;
  nightStage = 1;
  nextAt = now + 1300;
}

bool targetAt(int n) { return !lit(n) && (villagerAt(n) || heroAt(n)); }

void monsterAttack(int m) {
  Monster &mo = monsters[m];
  if (lit(mo.at)) return;
  for (auto &v : villagers)
    if (v.active && v.at == mo.at) {
      v.active = false;
      ++lostVillagers;
      addFear(1);
      say(COLOR_PINK, "%s SCARED A VILLAGER! FEAR +1", shortNames[m]);
      GameAudio::play(GameAudio::Hurt);
      return;
    }
  for (int h = 0; h < heroCount; ++h) {
    if (!active(h) || heroes[h].at != mo.at) continue;
    Hero &hero = heroes[h];
    hero.hearts = max(0, hero.hearts - monsterPower[m]);
    DamageLed::flash(millis());
    if (hero.hearts == 0) {
      hero.at = INN;
      hero.hearts = maxHearts;
      addFear(1);
      say(COLOR_PINK, "%s RAN TO THE INN! FEAR +1", heroNames[h]);
      GameAudio::play(GameAudio::Crash);
    } else {
      say(COLOR_PINK, "THE %s SPOOKED THE %s!", shortNames[m], heroNames[h]);
      GameAudio::play(GameAudio::Hurt);
    }
    return;
  }
}

void nextHero(uint32_t now) {
  do turnHero = (turnHero + 1) % heroCount; while (!active(turnHero));
  startTurn(now);
}

void updateNight(uint32_t now) {
  if ((int32_t)(now - nextAt) < 0) return;
  if (nightStage == 0) { beginNightCard(now); return; }
  if (nightStage == 1) {
    if (actorIdx >= actorCount) {
      if (fear >= fearLimit) { lose("Fear filled the whole town."); return; }
      if (nightsLeft <= 0) { lose("The nights ran out."); return; }
      nextHero(now);
      return;
    }
    const int m = actors[actorIdx];
    Monster &mo = monsters[m];
    if (stepsLeft > 0 && !targetAt(mo.at)) {
      bool goal[nodeCount];
      for (int n = 0; n < nodeCount; ++n) goal[n] = targetAt(n);
      int step = stepToward(mo.at, goal, true);
      if (step < 0) {
        // Nobody reachable: wander to any unlit neighbor.
        const int k = nbr[mo.at][random(nbrCount[mo.at])];
        step = lit(k) ? -1 : k;
      }
      if (step >= 0 && monsterAt(step) < 0) { mo.at = step; GameAudio::play(GameAudio::Pop); }
      --stepsLeft;
      nextAt = now + 450;
      return;
    }
    monsterAttack(m);
    if (fear >= fearLimit) { nextAt = now + 1200; actorIdx = actorCount; return; }
    ++actorIdx;
    stepsLeft = actorIdx < actorCount ? monsterMoves[actors[actorIdx]] + (level == 2) : 0;
    nextAt = now + (targetAt(mo.at) ? 1400 : 500);
  }
}

void startGame(uint32_t now) {
  buildGraph();
  memset(itemsAt, 0, sizeof(itemsAt));
  for (int h = 0; h < heroCount; ++h) heroes[h] = {SQUARE, maxHearts, {0, 0, 0}};
  for (int m = 0; m < monsterCount; ++m) monsters[m] = {monsterStart[m], level > 0 || m != KNIGHT, false};
  for (auto &v : villagers) v.active = false;
  beaconLit = 0; bridgePlanks = clockGears = 0;
  lamps[0] = lamps[1] = -1;
  fear = 0; lostVillagers = 0;
  fearLimit = fearLimits[level];
  nightsLeft = nightCounts[level];
  for (int i = 0; i < 6; ++i) placeItem();
  spawnVillager(); spawnVillager();
  turnHero = 0;
  while (!active(turnHero)) ++turnHero;
  GameAudio::play(GameAudio::Start);
  startTurn(now);
}

// ---- Computer heroes -----------------------------------------------------------------------
// Scores every useful place to go and heads for the best one.
int cpuGoal() {
  const Hero &h = me();
  int best = -1;
  float bestScore = 0;
  auto consider = [&](int n, float priority) {
    float score = priority - 1.5f * dist[h.at][n];
    if (monsterAt(n) >= 0 && finishable() < 0) score -= 2;
    if (best < 0 || score > bestScore) { best = n; bestScore = score; }
  };
  for (int m = 0; m < monsterCount; ++m)
    if (monsterLive(m) && puzzleDone(m)) consider(m == KNIGHT ? CLOCK : monsters[m].at, 12);
  if (h.items[OIL] && stillNeeded(OIL))
    for (int b = 0; b < 3; ++b) if (!(beaconLit & (1 << b))) consider(beaconNodes[b], 9);
  if (h.items[PLANK] && stillNeeded(PLANK)) consider(BRIDGE, 8 + h.items[PLANK]);
  if (h.items[GEAR] && stillNeeded(GEAR)) consider(CLOCK, 8 + h.items[GEAR]);
  for (auto &v : villagers) {
    if (!v.active) continue;
    if (v.at == h.at) consider(v.home, 10);
    else consider(v.at, 6);
  }
  if (carried(h) < capacity(turnHero))
    for (int n = 0; n < nodeCount; ++n)
      for (int t = 0; t < 3; ++t)
        if (itemsAt[n][t] && h.items[t] < stillNeeded(t)) { consider(n, 7); break; }
  return best;
}

bool usefulPickupHere() {
  if (carried(me()) >= capacity(turnHero)) return false;
  for (int t = 0; t < 3; ++t) if (itemsAt[me().at][t] && me().items[t] < stillNeeded(t)) return true;
  return false;
}

bool monsterNear(int n, int range) {
  for (int m = 0; m < monsterCount; ++m) if (monsterLive(m) && dist[monsters[m].at][n] <= range) return true;
  return false;
}

void cpuAct(uint32_t now) {
  const Hero &h = me();
  if (actionEnabled(ACT_FINISH)) { doAction(ACT_FINISH, now); return; }
  if (actionEnabled(ACT_WORK)) { doAction(ACT_WORK, now); return; }
  if (turnHero == HEALER && actionEnabled(ACT_SPECIAL) &&
      (anyHurtHere() ? h.hearts <= 2 || monsterNear(h.at, 1) : fear >= fearLimit - 3)) { doAction(ACT_SPECIAL, now); return; }
  if (turnHero == LAMPLIGHTER && actionEnabled(ACT_SPECIAL) && monsterNear(h.at, 2) &&
      (villagerAt(h.at) || h.hearts <= 2)) { doAction(ACT_SPECIAL, now); return; }
  if (usefulPickupHere()) {
    doAction(turnHero == TINKERER && scavengeCount() > 1 ? ACT_SPECIAL : ACT_PICKUP, now);
    return;
  }
  if (turnHero == RUNNER && actionEnabled(ACT_SPECIAL)) {
    int away = 0;
    for (auto &v : villagers) if (v.active && v.at != h.at && dist[h.at][v.at] <= 2) ++away;
    if (away >= 1) { doAction(ACT_SPECIAL, now); return; }
  }
  const int goal = cpuGoal();
  if (goal >= 0 && goal != h.at) {
    int bestNode = -1;
    for (int n = 0; n < nodeCount; ++n)
      if (canMoveTo(n) && (bestNode < 0 || dist[n][goal] < dist[bestNode][goal])) bestNode = n;
    if (bestNode >= 0) { doMove(bestNode, now); return; }
  }
  doAction(ACT_END, now);
}

// ---- Screens -------------------------------------------------------------------------------
void drawSetup() {
  bands(0, 0, 320, 240, rgb(36,0,85), rgb(0,0,36), 8);
  drawBackButton(setupBack);
  gameFrame.setFreeFont(FSSBO12);
  drawTitle("LANTERN HOLLOW", 12, rgb(255,219,0), rgb(146,73,0));
  gameFrame.setFreeFont(NULL);
  const char *const seatLabels[3] = {"PLAYER", "COMPUTER", "OFF"};
  for (int h = 0; h < heroCount; ++h) {
    const TouchButton &b = seatButtons[h];
    const bool on = active(h);
    gameFrame.fillRoundRect(b.x, b.y, b.w, b.h, 8, on ? rgb(36,36,109) : rgb(36,36,36));
    gameFrame.drawRoundRect(b.x, b.y, b.w, b.h, 8, on ? heroColors[h] : rgb(73,73,73));
    drawHero(h, b.x + 14, b.y + 15, 2);
    gameFrame.setTextColor(on ? TFT_WHITE : rgb(146,146,146));
    gameFrame.drawString(heroNames[h], b.x + 32, b.y + 2, 2);
    gameFrame.setTextColor(on ? rgb(182,182,219) : rgb(109,109,109));
    gameFrame.drawString(heroPowers[h], b.x + 32, b.y + 18, 1);
    gameFrame.setTextColor(seats[h] == HUMAN ? COLOR_MINT : seats[h] == CPU ? rgb(255,182,0) : rgb(146,146,146));
    gameFrame.drawRightString(seatLabels[seats[h]], b.x + b.w - 8, b.y + 7, 2);
  }
  char label[24];
  snprintf(label, sizeof(label), "LEVEL: %s", levelNames[level]);
  drawButton(levelButton, label, level == 0 ? rgb(0,146,85) : level == 1 ? rgb(219,109,0) : rgb(182,0,0));
  int count = 0;
  for (int h = 0; h < heroCount; ++h) count += active(h);
  drawButton(helpButton, "HOW TO PLAY", COLOR_PURPLE);
  drawButton(startButton, count ? "START" : "PICK A HERO", rgb(0,146,0), count > 0);
  UiNavigation::draw();
}

void drawHelp() {
  bands(0, 0, 320, 240, rgb(36,0,85), rgb(0,0,36), 8);
  drawBackButton(setupBack);
  gameFrame.setTextColor(rgb(255,219,0));
  gameFrame.drawCentreString("HOW TO PLAY", 170, 8, 4);
  const char *const lines[] = {
    "Heroes work as a team. Each turn: 4 actions.",
    "After every turn night falls: monsters prowl",
    "and new items and villagers appear.",
    "Walk villagers to their house: FEAR goes down.",
    "Lamps keep monsters out of a place.",
    "GLOOM MOTH: light 3 beacons with OIL,",
    "   then BANISH it where it is.",
    "BOG TROLL: fix the BRIDGE with 3 PLANKS,",
    "   then LURE it where it is.",
    "CLOCKWORK KNIGHT: 4 GEARS to the CLOCK,",
    "   then REWIND the clock (not on Easy).",
    "Lose if FEAR fills up or nights run out.",
  };
  for (int i = 0; i < 12; ++i) {
    gameFrame.setTextColor(i >= 5 && i <= 10 ? rgb(219,182,255) : TFT_WHITE);
    gameFrame.drawString(lines[i], 10, 38 + i * 16, 2);
  }
  UiNavigation::draw();
}

void drawStatusBar(uint32_t now) {
  gameFrame.fillRect(0, 0, 320, 24, rgb(0,0,36));
  gameFrame.fillRoundRect(exitButton.x, exitButton.y, exitButton.w, exitButton.h, 6, rgb(146,0,85));
  gameFrame.drawRoundRect(exitButton.x, exitButton.y, exitButton.w, exitButton.h, 6, TFT_WHITE);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawCentreString("EXIT", exitButton.x + exitButton.w / 2, exitButton.y + 3, 2);
  // Fear meter.
  gameFrame.setTextColor(COLOR_PINK);
  gameFrame.drawString("FEAR", 46, 2, 1);
  for (int i = 0; i < fearLimit; ++i)
    gameFrame.fillRect(46 + i * 10, 12, 8, 8, i < fear ? rgb(255,36,85) : rgb(73,36,73));
  // Monster progress chips: puzzle progress, READY when it can be beaten.
  for (int m = 0; m < monsterCount; ++m) {
    if (!monsters[m].inGame) continue;
    const TouchButton &b = monsterChips[m];
    gameFrame.fillRoundRect(b.x, b.y, b.w, b.h, 5, rgb(36,0,73));
    if (monsters[m].defeated) {
      gameFrame.setTextColor(COLOR_MINT);
      gameFrame.drawCentreString("BEAT!", b.x + b.w / 2, b.y + 6, 1);
      continue;
    }
    drawMonster(m, b.x + 11, b.y + 11, now);
    char text[8];
    if (puzzleDone(m)) snprintf(text, sizeof(text), "GO!");
    else if (m == MOTH) snprintf(text, sizeof(text), "%d/3", 3 - beaconsLeft());
    else if (m == TROLL) snprintf(text, sizeof(text), "%d/3", bridgePlanks);
    else snprintf(text, sizeof(text), "%d/4", clockGears);
    gameFrame.setTextColor(puzzleDone(m) ? rgb(255,219,0) : TFT_WHITE);
    gameFrame.drawString(text, b.x + 24, b.y + 7, 1);
  }
  char nights[12];
  snprintf(nights, sizeof(nights), "%d", nightsLeft);
  gameFrame.setTextColor(rgb(182,182,255));
  gameFrame.drawString("NIGHTS", 270, 2, 1);
  gameFrame.drawCentreString(nights, 288, 10, 2);
}

void drawMap(uint32_t now) {
  bands(0, 24, 222, 216, rgb(0,36,85), rgb(0,73,36), 6);
  gameFrame.fillCircle(146, 33, 6, rgb(255,255,170));       // Moon.
  gameFrame.fillCircle(149, 31, 5, rgb(0,36,85));
  for (auto &e : edges) {
    const Node &a = nodes[e[0]], &b = nodes[e[1]];
    gameFrame.drawWideLine(a.x, a.y, b.x, b.y, 3, rgb(146,109,73));
  }
  const bool choosing = mode == CHOOSE;
  for (int n = 0; n < nodeCount; ++n) {
    const Node &nd = nodes[n];
    if (lit(n)) { GameGfx::glow(nd.x, nd.y, 18, rgb(255,219,0)); gameFrame.drawCircle(nd.x, nd.y, 12, rgb(255,219,0)); }
    gameFrame.fillCircle(nd.x, nd.y, 9, rgb(36,36,73));
    gameFrame.fillCircle(nd.x, nd.y, 8, n == INN ? rgb(109,36,73) : rgb(73,73,146));
    if (choosing && canMoveTo(n)) {
      const uint16_t c = (now / 250) % 2 ? COLOR_MINT : TFT_WHITE;
      gameFrame.drawCircle(nd.x, nd.y, 11, c);
      gameFrame.drawCircle(nd.x, nd.y, 12, c);
    }
    gameFrame.setTextColor(rgb(219,219,170));
    gameFrame.drawCentreString(nd.name, nd.x, nd.y + 10, 1);
    // Puzzle spots: beacons, the bridge and the clock show their progress.
    const int b = beaconIndex(n);
    if (b >= 0 && monsterLive(MOTH)) {
      const bool on = beaconLit & (1 << b);
      gameFrame.fillRect(nd.x + 9, nd.y - 2, 2, 9, rgb(109,73,36));
      if (on) GameGfx::glow(nd.x + 10, nd.y - 4, 6, rgb(255,182,0));
      gameFrame.fillCircle(nd.x + 10, nd.y - 4, 2, on ? rgb(255,219,0) : rgb(73,73,73));
    }
    if ((n == BRIDGE && monsterLive(TROLL)) || (n == CLOCK && monsterLive(KNIGHT))) {
      char text[6];
      snprintf(text, sizeof(text), n == BRIDGE ? "%d/3" : "%d/4", n == BRIDGE ? bridgePlanks : clockGears);
      gameFrame.setTextColor(n == BRIDGE ? rgb(255,182,109) : rgb(182,182,219));
      gameFrame.drawString(text, nd.x + 11, nd.y - 3, 1);
    }
    // Items lie above the spot.
    int ix = nd.x - 9;
    for (int t = 0; t < 3; ++t)
      for (int k = 0; k < itemsAt[n][t] && ix < nd.x + 12; ++k, ix += 6) drawItem(t, ix, nd.y - 14);
  }
  // Villagers' houses, then villagers to the right of where they stand.
  for (int i = 0; i < maxVillagers; ++i)
    if (villagers[i].active) drawHouse(i, nodes[villagers[i].home].x + 13, nodes[villagers[i].home].y - 11);
  int perNode[nodeCount] = {};
  for (int i = 0; i < maxVillagers; ++i) {
    if (!villagers[i].active) continue;
    const Node &nd = nodes[villagers[i].at];
    drawVillager(i, nd.x + 12 + 5 * perNode[villagers[i].at]++, nd.y - 1);
  }
  for (int m = 0; m < monsterCount; ++m)
    if (monsterLive(m)) drawMonster(m, nodes[monsters[m].at].x, nodes[monsters[m].at].y, now);
  int heroSlots[nodeCount] = {};
  for (int h = 0; h < heroCount; ++h) {
    if (!active(h)) continue;
    const Node &nd = nodes[heroes[h].at];
    const int slot = heroSlots[heroes[h].at]++;
    const int bob = h == turnHero && mode != NIGHT && (now / 250) % 2 ? 1 : 0;
    drawHero(h, nd.x - 16 + (slot % 2) * 7, nd.y - 4 + (slot / 2) * 8 - bob);
  }
}

void drawPanel() {
  gameFrame.fillRect(222, 24, 98, 216, rgb(36,36,73));
  gameFrame.drawFastVLine(222, 24, 216, rgb(109,109,182));
  const Hero &h = me();
  drawHero(turnHero, 234, 38, 2);
  gameFrame.setTextColor(heroColors[turnHero]);
  gameFrame.drawString(heroNames[turnHero], 250, 28, 1);
  if (seats[turnHero] == CPU) { gameFrame.setTextColor(rgb(255,182,0)); gameFrame.drawString("COMPUTER", 250, 38, 1); }
  for (int i = 0; i < maxHearts; ++i) gameFrame.fillRect(250 + i * 8, 49, 6, 6, i < h.hearts ? rgb(255,36,85) : rgb(73,36,73));
  for (int i = 0; i < actionsPerTurn; ++i) gameFrame.fillCircle(290 + i * 7, 52, 2, i < actionsLeft ? COLOR_MINT : rgb(36,73,73));
  // Items carried.
  int x = 230;
  for (int t = 0; t < 3; ++t)
    for (int k = 0; k < h.items[t]; ++k, x += 9) drawItem(t, x, 64);
  if (x == 230) { gameFrame.setTextColor(rgb(109,109,146)); gameFrame.drawString("NO ITEMS", 228, 61, 1); }
  const char *labels[6] = {mode == CHOOSE ? "CANCEL" : "MOVE", "PICK UP", workLabel(), finishLabel(), specialLabel(), "END TURN"};
  const uint16_t fills[6] = {rgb(0,109,170), rgb(0,146,85), rgb(182,109,0), rgb(182,0,36), heroColors[turnHero], rgb(109,0,109)};
  const bool human = seats[turnHero] == HUMAN;
  for (int a = 0; a < 6; ++a) {
    const bool enabled = human && (actionEnabled(a) || (a == ACT_MOVE && mode == CHOOSE));
    drawButton(actionButtons[a], labels[a], a == ACT_SPECIAL ? GameGfx::darker(fills[a]) : fills[a], enabled);
  }
  // What's here: villager destination hints.
  int line = 0;
  for (int i = 0; i < maxVillagers && line < 3; ++i) {
    if (!villagers[i].active || villagers[i].at != h.at) continue;
    char text[24];
    snprintf(text, sizeof(text), "TAKE HOME:%s", nodes[villagers[i].home].name);
    gameFrame.setTextColor(villagerColors[i]);
    gameFrame.drawString(text, 226, 206 + line++ * 10, 1);
  }
  if (!line && mode == CHOOSE) {
    gameFrame.setTextColor(COLOR_MINT);
    gameFrame.drawString("TAP A GLOWING", 228, 206, 1);
    gameFrame.drawString("PLACE TO GO", 228, 216, 1);
  }
}

void drawOver() {
  GameGfx::darkenRect(0, 24, 320, 216);
  gameFrame.fillRoundRect(28, 70, 264, 124, 12, rgb(0,0,36));
  gameFrame.drawRoundRect(28, 70, 264, 124, 12, won ? rgb(255,219,0) : COLOR_PINK);
  gameFrame.setTextColor(won ? rgb(255,219,0) : COLOR_PINK);
  gameFrame.drawCentreString(won ? "THE HOLLOW IS SAFE!" : "THE MONSTERS WIN", 160, 84, 4);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawCentreString(overReason, 160, 116, 2);
  drawButton(againButton, "PLAY AGAIN", rgb(0,146,0));
  drawButton(menuButton, "GAME LIST", COLOR_PURPLE);
}

void render(uint32_t now = millis()) {
  lastFrame = now;
  if (mode == SETUP) drawSetup();
  else if (mode == HELP) drawHelp();
  else {
    drawMap(now);
    drawPanel();
    drawStatusBar(now);
    if ((int32_t)(toastUntil - now) > 0 && toast[0]) {
      const int w = min(216, gameFrame.textWidth(toast, 1) + 16);
      gameFrame.fillRoundRect(111 - w / 2, 26, w, 14, 6, rgb(0,0,36));
      gameFrame.drawRoundRect(111 - w / 2, 26, w, 14, 6, toastColor);
      gameFrame.setTextColor(toastColor);
      gameFrame.drawCentreString(toast, 111, 29, 1);
    }
    if (mode == OVER) drawOver();
    UiNavigation::draw();
  }
  gameFrame.pushSprite(0, 0);
}

// ---- Input ---------------------------------------------------------------------------------
int navItems(const TouchButton **items) {
  int n = 0;
  switch (mode) {
    case SETUP:
      for (int h = 0; h < heroCount; ++h) items[n++] = &seatButtons[h];
      items[n++] = &levelButton; items[n++] = &helpButton; items[n++] = &startButton;
      return n;
    case TURN:
      if (seats[turnHero] != HUMAN) return 0;
      for (int a = 0; a < 6; ++a) items[n++] = &actionButtons[a];
      return n;
    case CHOOSE:
      for (int k = 0; k < nodeCount && n < 7; ++k) if (canMoveTo(k)) items[n++] = &nodeButtons[k];
      return n;
    case OVER: items[n++] = &againButton; items[n++] = &menuButton; return n;
    default: return 0;
  }
}
const TouchButton *backButton() {
  return mode == SETUP || mode == HELP ? &setupBack : mode == CHOOSE ? &actionButtons[ACT_MOVE] : &exitButton;
}

void update(uint32_t now, bool tapped, uint16_t x, uint16_t y) {
  if (mode == SETUP) {
    if (tapped) {
      if (setupBack.contains(x, y)) { drawGameList(); return; }
      for (int h = 0; h < heroCount; ++h)
        if (seatButtons[h].contains(x, y)) { seats[h] = (Seat)((seats[h] + 1) % 3); GameAudio::play(GameAudio::Click); }
      if (levelButton.contains(x, y)) { level = (level + 1) % 3; GameAudio::play(GameAudio::Click); }
      if (helpButton.contains(x, y)) { mode = HELP; GameAudio::play(GameAudio::Click); }
      int count = 0;
      for (int h = 0; h < heroCount; ++h) count += active(h);
      if (startButton.contains(x, y) && count) startGame(now);
    }
    if (tapped || now - lastFrame >= 150) render(now);
    return;
  }
  if (mode == HELP) {
    if (tapped && setupBack.contains(x, y)) { mode = SETUP; GameAudio::play(GameAudio::Click); }
    if (tapped || now - lastFrame >= 150) render(now);
    return;
  }
  if (tapped && exitButton.contains(x, y)) { drawGameList(); return; }
  // Tapping a monster in the top bar explains how to beat it.
  for (int m = 0; m < monsterCount; ++m)
    if (tapped && monsters[m].inGame && monsterChips[m].contains(x, y))
      say(rgb(219,182,255), m == MOTH ? "MOTH: OIL 3 BEACONS, THEN BANISH IT"
                          : m == TROLL ? "TROLL: 3 PLANKS TO BRIDGE, THEN LURE"
                                       : "KNIGHT: 4 GEARS TO CLOCK, REWIND IT");

  switch (mode) {
    case TURN:
      if (seats[turnHero] == CPU) {
        if ((int32_t)(now - nextAt) >= 0) { cpuAct(now); nextAt = now + 800; }
      } else if (tapped) {
        for (int a = 0; a < 6; ++a) if (actionButtons[a].contains(x, y)) { doAction(a, now); break; }
      }
      break;
    case CHOOSE:
      if (tapped) {
        if (actionButtons[ACT_MOVE].contains(x, y)) { mode = TURN; break; }
        for (int n = 0; n < nodeCount; ++n)
          if (canMoveTo(n) && nodeButtons[n].contains(x, y)) { doMove(n, now); break; }
      }
      break;
    case NIGHT: updateNight(now); break;
    case OVER:
      if (tapped && againButton.contains(x, y)) startGame(now);
      else if (tapped && menuButton.contains(x, y)) { drawGameList(); return; }
      break;
    default: break;
  }
  if (tapped || now - lastFrame >= 60) render(now);
}
} // namespace LanternHollow

void beginLanternHollow() {
  GameAudio::stop();
  GameAudio::play(GameAudio::Click);
  gameState = LANTERN_HOLLOW;
  LanternHollow::buildGraph();
  // A finished game goes back to choosing heroes; one in progress resumes.
  if (LanternHollow::mode == LanternHollow::OVER || LanternHollow::mode == LanternHollow::HELP)
    LanternHollow::mode = LanternHollow::SETUP;
  LanternHollow::nextAt = millis() + 600;
  LanternHollow::render();
}
