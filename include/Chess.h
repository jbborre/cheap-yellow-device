#pragma once
#include "NetLink.h"
// Chess against the computer. The player has white at the bottom and picks the
// computer's strength first. Full rules except under-promotion (pawns always
// become queens) and threefold repetition: castling, en passant, check,
// checkmate, stalemate, the fifty-move rule and bare-material draws.
//
// Touch: tap a piece, then tap where it should go.
// Buttons: P0/P1 move the gold box between your pieces (then between that
// piece's moves), P2 picks, P3 cancels the pick or leaves the game. Leaving
// keeps a game against the computer, so coming back to Chess resumes it.
//
// Two consoles: the host plays white and the joiner black, each seeing their
// own pieces at the bottom. Moves travel as "from, to" squares.
namespace Chess {
using GameGfx::rgb;

enum Stage { SELECT, PLAYING, LOBBY };
enum Level { EASY, MEDIUM, HARD };
enum Result { ONGOING, WIN, LOSS, STALEMATE, FIFTY_MOVES, NO_MATERIAL, TOO_LONG };
Stage stage = SELECT;
int level = MEDIUM;
Result result = ONGOING;
uint32_t lastFrame = 0;

const TouchButton exitButton = {8, 6, 60, 25};
const TouchButton levelCards[3] = {{70,70,180,38},{70,112,180,38},{70,154,180,38}};
const TouchButton consolesButton = {70, 198, 180, 34};
// On two consoles: which color this console plays (1 white, -1 black).
bool netGame = false;
int myColor = 1;
const TouchButton undoButton = {240, 148, 76, 26};
const TouchButton newButton = {240, 178, 76, 26};
const TouchButton leaveButton = {240, 208, 76, 26};
const TouchButton *const panelButtons[3] = {&undoButton, &newButton, &leaveButton};
const char *const levelNames[3] = {"EASY", "MEDIUM", "HARD"};
const uint16_t levelColors[3] = {rgb(0,146,85), rgb(219,109,0), rgb(182,0,0)};
constexpr int boardX = 4, boardY = 8, cell = 28;

// ---- Rules -------------------------------------------------------------------
// Squares are 0..63 with a1 = 0, h1 = 7 and a8 = 56. White pieces are
// positive and black pieces negative; side is +1 for white and -1 for black.
enum Piece : int8_t { NO_PIECE, PAWN, KNIGHT, BISHOP, ROOK, QUEEN, KING };
constexpr uint8_t CAPTURE = 1, EN_PASSANT = 2, CASTLE = 4, DOUBLE_PUSH = 8;
constexpr uint8_t NO_SQUARE = 64;
struct Move { uint8_t from, to, promo, flags; };
struct Undo { Move move; int8_t captured; uint8_t castling, ep, halfmove; };

int8_t board[64];
int side = 1;
uint8_t castling = 15;          // 1 white short, 2 white long, 4 black short, 8 black long.
uint8_t ep = NO_SQUARE;         // Square a pawn may capture en passant onto.
uint8_t halfmove = 0;           // Moves since the last capture or pawn move.
uint8_t kingSq[2] = {4, 60};    // White, black.

// Played moves sit at the bottom of the history and the search stacks its
// trial moves above them, so the game is limited to leave room for the search.
constexpr int historyMax = 480, gameMaxPlies = historyMax - 64;
Undo history[historyMax];
int ply = 0;

const int8_t steps[8][2] = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
const int8_t jumps[8][2] = {{1,2},{2,1},{2,-1},{1,-2},{-1,-2},{-2,-1},{-2,1},{-1,2}};

inline int kingIndex(int color) { return color > 0 ? 0 : 1; }
inline bool onBoard(int r, int f) { return r >= 0 && r < 8 && f >= 0 && f < 8; }

// True when a piece of color "by" attacks the square.
bool attacked(int sq, int by) {
  const int r = sq >> 3, f = sq & 7;
  const int pr = r - by;  // A white pawn attacks from the rank below.
  if (pr >= 0 && pr < 8) {
    if (f > 0 && board[pr * 8 + f - 1] == by * PAWN) return true;
    if (f < 7 && board[pr * 8 + f + 1] == by * PAWN) return true;
  }
  for (const auto &j : jumps)
    if (onBoard(r + j[0], f + j[1]) && board[(r + j[0]) * 8 + f + j[1]] == by * KNIGHT) return true;
  for (int d = 0; d < 8; ++d) {
    const int slider = d < 4 ? ROOK : BISHOP;
    int rr = r + steps[d][0], ff = f + steps[d][1];
    for (int dist = 1; onBoard(rr, ff); ++dist, rr += steps[d][0], ff += steps[d][1]) {
      const int p = board[rr * 8 + ff] * by;
      if (!p) continue;
      if (p == slider || p == QUEEN || (dist == 1 && p == KING)) return true;
      break;
    }
  }
  return false;
}

inline bool inCheck(int color) { return attacked(kingSq[kingIndex(color)], -color); }

// Moving from or onto a king or rook home square ends those castling rights.
inline uint8_t castleMask(int sq) {
  switch (sq) {
    case 0: return 15 & ~2;
    case 4: return 15 & ~3;
    case 7: return 15 & ~1;
    case 56: return 15 & ~8;
    case 60: return 15 & ~12;
    case 63: return 15 & ~4;
    default: return 15;
  }
}

// Pseudo-legal moves for the side to move; captures and promotions only when
// capturesOnly is set. Returns the count written to out.
int generate(Move *out, bool capturesOnly) {
  int n = 0;
  const int us = side;
  auto add = [&](int from, int to, uint8_t flags, uint8_t promo) {
    out[n++] = {(uint8_t)from, (uint8_t)to, promo, flags};
  };
  for (int s = 0; s < 64; ++s) {
    const int p = board[s] * us;
    if (p <= 0) continue;
    const int r = s >> 3, f = s & 7;
    if (p == PAWN) {
      const int nr = r + us, lastRank = us > 0 ? 7 : 0, startRank = us > 0 ? 1 : 6;
      const int fwd = nr * 8 + f;
      if (board[fwd] == NO_PIECE) {
        if (nr == lastRank) add(s, fwd, 0, QUEEN);
        else if (!capturesOnly) {
          add(s, fwd, 0, 0);
          if (r == startRank && board[fwd + 8 * us] == NO_PIECE) add(s, fwd + 8 * us, DOUBLE_PUSH, 0);
        }
      }
      for (int df = -1; df <= 1; df += 2) {
        if (f + df < 0 || f + df > 7) continue;
        const int t = nr * 8 + f + df;
        if (board[t] * us < 0) add(s, t, CAPTURE, nr == lastRank ? QUEEN : 0);
        else if (t == ep) add(s, t, CAPTURE | EN_PASSANT, 0);
      }
    } else if (p == KNIGHT || p == KING) {
      for (int i = 0; i < 8; ++i) {
        const int rr = r + (p == KNIGHT ? jumps[i][0] : steps[i][0]);
        const int ff = f + (p == KNIGHT ? jumps[i][1] : steps[i][1]);
        if (!onBoard(rr, ff)) continue;
        const int t = rr * 8 + ff, q = board[t] * us;
        if (q > 0 || (q == 0 && capturesOnly)) continue;
        add(s, t, q < 0 ? CAPTURE : 0, 0);
      }
    } else {
      const int first = p == BISHOP ? 4 : 0, last = p == ROOK ? 4 : 8;
      for (int d = first; d < last; ++d) {
        int rr = r + steps[d][0], ff = f + steps[d][1];
        for (; onBoard(rr, ff); rr += steps[d][0], ff += steps[d][1]) {
          const int t = rr * 8 + ff, q = board[t] * us;
          if (q > 0) break;
          if (q < 0) { add(s, t, CAPTURE, 0); break; }
          if (!capturesOnly) add(s, t, 0, 0);
        }
      }
    }
  }
  if (!capturesOnly) {
    const int home = us > 0 ? 0 : 56;
    const uint8_t shortRight = us > 0 ? 1 : 4, longRight = us > 0 ? 2 : 8;
    if ((castling & shortRight) && !board[home + 5] && !board[home + 6] &&
        !attacked(home + 4, -us) && !attacked(home + 5, -us) && !attacked(home + 6, -us))
      add(home + 4, home + 6, CASTLE, 0);
    if ((castling & longRight) && !board[home + 1] && !board[home + 2] && !board[home + 3] &&
        !attacked(home + 4, -us) && !attacked(home + 3, -us) && !attacked(home + 2, -us))
      add(home + 4, home + 2, CASTLE, 0);
  }
  return n;
}

void make(const Move &m) {
  Undo &u = history[ply++];
  u.move = m; u.castling = castling; u.ep = ep; u.halfmove = halfmove;
  const int8_t piece = board[m.from];
  const int capSq = (m.flags & EN_PASSANT) ? m.to - 8 * side : m.to;
  u.captured = board[capSq];
  board[capSq] = NO_PIECE;
  board[m.to] = m.promo ? side * m.promo : piece;
  board[m.from] = NO_PIECE;
  if (m.flags & CASTLE) {
    const int home = m.to & 56, rookFrom = home + ((m.to & 7) == 6 ? 7 : 0);
    const int rookTo = home + ((m.to & 7) == 6 ? 5 : 3);
    board[rookTo] = board[rookFrom];
    board[rookFrom] = NO_PIECE;
  }
  if (piece * side == KING) kingSq[kingIndex(side)] = m.to;
  castling &= castleMask(m.from) & castleMask(m.to);
  ep = (m.flags & DOUBLE_PUSH) ? (m.from + m.to) / 2 : NO_SQUARE;
  halfmove = (piece * side == PAWN || u.captured) ? 0 : (halfmove < 255 ? halfmove + 1 : 255);
  side = -side;
}

void unmake() {
  const Undo &u = history[--ply];
  const Move &m = u.move;
  side = -side;
  const int8_t piece = m.promo ? side * PAWN : board[m.to];
  board[m.from] = piece;
  board[m.to] = NO_PIECE;
  board[(m.flags & EN_PASSANT) ? m.to - 8 * side : m.to] = u.captured;
  if (m.flags & CASTLE) {
    const int home = m.to & 56, rookFrom = home + ((m.to & 7) == 6 ? 7 : 0);
    const int rookTo = home + ((m.to & 7) == 6 ? 5 : 3);
    board[rookFrom] = board[rookTo];
    board[rookTo] = NO_PIECE;
  }
  if (piece * side == KING) kingSq[kingIndex(side)] = m.from;
  castling = u.castling; ep = u.ep; halfmove = u.halfmove;
}

// Keeps only the moves that don't leave the mover's own king in check.
int generateLegal(Move *out, bool capturesOnly) {
  const int n = generate(out, capturesOnly);
  int kept = 0;
  for (int i = 0; i < n; ++i) {
    make(out[i]);
    const bool ok = !attacked(kingSq[kingIndex(-side)], side);
    unmake();
    if (ok) out[kept++] = out[i];
  }
  return kept;
}

// ---- Evaluation ------------------------------------------------------------------
// Piece-square tables as seen from white, drawn with rank 8 at the top.
const int16_t pieceValue[7] = {0, 100, 320, 330, 500, 900, 0};
const int8_t pst[7][64] = {
  {0},
  { 0,  0,  0,  0,  0,  0,  0,  0,  50, 50, 50, 50, 50, 50, 50, 50,
   10, 10, 20, 30, 30, 20, 10, 10,   5,  5, 10, 25, 25, 10,  5,  5,
    0,  0,  0, 20, 20,  0,  0,  0,   5, -5,-10,  0,  0,-10, -5,  5,
    5, 10, 10,-20,-20, 10, 10,  5,   0,  0,  0,  0,  0,  0,  0,  0},
  {-50,-40,-30,-30,-30,-30,-40,-50, -40,-20,  0,  0,  0,  0,-20,-40,
   -30,  0, 10, 15, 15, 10,  0,-30, -30,  5, 15, 20, 20, 15,  5,-30,
   -30,  0, 15, 20, 20, 15,  0,-30, -30,  5, 10, 15, 15, 10,  5,-30,
   -40,-20,  0,  5,  5,  0,-20,-40, -50,-40,-30,-30,-30,-30,-40,-50},
  {-20,-10,-10,-10,-10,-10,-10,-20, -10,  0,  0,  0,  0,  0,  0,-10,
   -10,  0,  5, 10, 10,  5,  0,-10, -10,  5,  5, 10, 10,  5,  5,-10,
   -10,  0, 10, 10, 10, 10,  0,-10, -10, 10, 10, 10, 10, 10, 10,-10,
   -10,  5,  0,  0,  0,  0,  5,-10, -20,-10,-10,-10,-10,-10,-10,-20},
  {  0,  0,  0,  0,  0,  0,  0,  0,   5, 10, 10, 10, 10, 10, 10,  5,
    -5,  0,  0,  0,  0,  0,  0, -5,  -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,  -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,   0,  0,  0,  5,  5,  0,  0,  0},
  {-20,-10,-10, -5, -5,-10,-10,-20, -10,  0,  0,  0,  0,  0,  0,-10,
   -10,  0,  5,  5,  5,  5,  0,-10,  -5,  0,  5,  5,  5,  5,  0, -5,
     0,  0,  5,  5,  5,  5,  0, -5, -10,  5,  5,  5,  5,  5,  0,-10,
   -10,  0,  5,  0,  0,  0,  0,-10, -20,-10,-10, -5, -5,-10,-10,-20},
  {-30,-40,-40,-50,-50,-40,-40,-30, -30,-40,-40,-50,-50,-40,-40,-30,
   -30,-40,-40,-50,-50,-40,-40,-30, -30,-40,-40,-50,-50,-40,-40,-30,
   -20,-30,-30,-40,-40,-30,-30,-20, -10,-20,-20,-20,-20,-20,-20,-10,
    20, 20,  0,  0,  0,  0, 20, 20,  20, 30, 10,  0,  0, 10, 30, 20},
};
// Once most pieces are gone the king should walk to the middle and help.
const int8_t kingEndgame[64] = {
  -50,-40,-30,-20,-20,-30,-40,-50, -30,-20,-10,  0,  0,-10,-20,-30,
  -30,-10, 20, 30, 30, 20,-10,-30, -30,-10, 30, 40, 40, 30,-10,-30,
  -30,-10, 30, 40, 40, 30,-10,-30, -30,-10, 20, 30, 30, 20,-10,-30,
  -30,-30,  0,  0,  0,  0,-30,-30, -50,-30,-30,-30,-30,-30,-30,-50};

inline int tableIndex(int sq, int color) {
  return color > 0 ? (7 - (sq >> 3)) * 8 + (sq & 7) : sq;
}

// Score in centipawns from the point of view of the side to move.
int evaluate() {
  int score = 0, officers = 0;
  for (int s = 0; s < 64; ++s) {
    const int p = board[s];
    if (!p) continue;
    const int color = p > 0 ? 1 : -1, type = p * color;
    if (type == KING) continue;
    if (type != PAWN) officers += pieceValue[type];
    score += color * (pieceValue[type] + pst[type][tableIndex(s, color)]);
  }
  const int8_t *kingTable = officers <= 2600 ? kingEndgame : pst[KING];
  score += kingTable[tableIndex(kingSq[0], 1)] - kingTable[tableIndex(kingSq[1], -1)];
  return score * side;
}

// ---- Search ----------------------------------------------------------------------
constexpr int MATE = 30000, INF = 32000;
constexpr int stackCapacity = 3072;
Move moveStack[stackCapacity];
int stackTop = 0;
uint32_t deadline = 0, nodes = 0;
bool aborted = false, mayAbort = false;
int quiescenceDepth = 4;

struct Settings { uint8_t depth, quiescence; int16_t noise; uint8_t randomPct; uint16_t ms; };
// Easy looks one move ahead with lots of guesswork and sometimes plays at
// random. Medium looks two moves ahead. Hard deepens until time runs out.
const Settings settings[3] = {{1, 2, 70, 20, 1000}, {2, 4, 15, 0, 2000}, {5, 8, 0, 0, 3000}};

bool outOfTime() {
  if (mayAbort && (++nodes & 255) == 0 && millis() > deadline) aborted = true;
  return aborted;
}

// Captures of valuable pieces by cheap ones first, then promotions.
int orderScore(const Move &m) {
  if (m.flags & CAPTURE) {
    const int victim = (m.flags & EN_PASSANT) ? PAWN : abs(board[m.to]);
    return 100 + victim * 10 - abs(board[m.from]);
  }
  return m.promo ? 90 : 0;
}

void sortMoves(Move *moves, int n) {
  int scores[256];
  for (int i = 0; i < n; ++i) scores[i] = orderScore(moves[i]);
  for (int i = 1; i < n; ++i) {
    const Move m = moves[i];
    const int s = scores[i];
    int j = i - 1;
    for (; j >= 0 && scores[j] < s; --j) { moves[j + 1] = moves[j]; scores[j + 1] = scores[j]; }
    moves[j + 1] = m; scores[j + 1] = s;
  }
}

// Plays out captures so the search doesn't stop in the middle of a trade.
int quiesce(int alpha, int beta, int depth) {
  if (outOfTime()) return 0;
  const int stand = evaluate();
  if (stand >= beta) return stand;
  if (stand > alpha) alpha = stand;
  if (depth <= 0 || stackTop + 256 > stackCapacity) return stand;
  Move *moves = moveStack + stackTop;
  const int n = generate(moves, true);
  stackTop += n;
  sortMoves(moves, n);
  for (int i = 0; i < n; ++i) {
    make(moves[i]);
    if (attacked(kingSq[kingIndex(-side)], side)) { unmake(); continue; }
    const int score = -quiesce(-beta, -alpha, depth - 1);
    unmake();
    if (aborted) break;
    if (score > alpha) alpha = score;
    if (alpha >= beta) break;
  }
  stackTop -= n;
  return alpha;
}

int search(int depth, int alpha, int beta, int fromRoot) {
  if (outOfTime()) return 0;
  if (halfmove >= 100) return 0;
  if (depth <= 0) return quiesce(alpha, beta, quiescenceDepth);
  if (stackTop + 256 > stackCapacity) return evaluate();
  Move *moves = moveStack + stackTop;
  const int n = generate(moves, false);
  stackTop += n;
  sortMoves(moves, n);
  int best = -INF, legal = 0;
  for (int i = 0; i < n; ++i) {
    make(moves[i]);
    if (attacked(kingSq[kingIndex(-side)], side)) { unmake(); continue; }
    ++legal;
    const int score = -search(depth - 1, -beta, -alpha, fromRoot + 1);
    unmake();
    if (aborted) break;
    if (score > best) best = score;
    if (score > alpha) alpha = score;
    if (alpha >= beta) break;
  }
  stackTop -= n;
  // Sooner mates score higher, so the computer finishes the game.
  if (!legal && !aborted) return inCheck(side) ? -MATE + fromRoot : 0;
  return best;
}

// Picks the computer's move for the side to move, which must have one.
Move chooseMove() {
  const Settings &cfg = settings[level];
  quiescenceDepth = cfg.quiescence;
  stackTop = 0;
  Move *moves = moveStack;
  const int n = generateLegal(moves, false);
  stackTop = n;
  if (n == 1) return moves[0];
  if (cfg.randomPct && (int)random(100) < cfg.randomPct) return moves[random(n)];
  sortMoves(moves, n);
  static int scores[256];
  deadline = millis() + cfg.ms;
  aborted = false;
  nodes = 0;
  Move best = moves[0];
  for (int depth = 1; depth <= cfg.depth; ++depth) {
    // The first depth always finishes so there is a move to play.
    mayAbort = depth > 1;
    int alpha = -INF;
    for (int i = 0; i < n && !aborted; ++i) {
      make(moves[i]);
      // Noisy levels need a true score for every move, not just the best.
      scores[i] = cfg.noise ? -search(depth - 1, -INF, INF, 1) : -search(depth - 1, -INF, -alpha, 1);
      unmake();
      if (scores[i] > alpha) alpha = scores[i];
    }
    if (aborted) break;
    for (int i = 0; i < n; ++i)
      if (cfg.noise && abs(scores[i]) < MATE - 100) scores[i] += random(-cfg.noise, cfg.noise + 1);
    // Best first, so the next, deeper pass searches it first.
    for (int i = 1; i < n; ++i) {
      const Move m = moves[i];
      const int s = scores[i];
      int j = i - 1;
      for (; j >= 0 && scores[j] < s; --j) { moves[j + 1] = moves[j]; scores[j + 1] = scores[j]; }
      moves[j + 1] = m; scores[j + 1] = s;
    }
    best = moves[0];
    if (scores[0] >= MATE - 100) break;  // A forced mate was found.
  }
  Serial.printf("Chess AI (%s): %lu nodes, %lu ms\n", levelNames[level],
                (unsigned long)nodes, (unsigned long)(millis() + cfg.ms - deadline));
  mayAbort = false;
  stackTop = 0;
  return best;
}

// ---- Game flow -------------------------------------------------------------------
Move legal[256];
int legalCount = 0;
int selected = -1;                    // Square of the player's picked piece.
uint8_t lastFrom = NO_SQUARE, lastTo = NO_SQUARE;
bool aiTurn = false;
uint32_t aiReadyAt = 0;
int focus = 0;                        // Index into the button-navigation targets.
bool showFocus = false;

Result checkResult() {
  if (!generateLegal(moveStack, false))
    return inCheck(side) ? (side == myColor ? LOSS : WIN) : STALEMATE;
  if (halfmove >= 100) return FIFTY_MOVES;
  if (ply >= gameMaxPlies) return TOO_LONG;
  int minor = 0, other = 0;
  for (int s = 0; s < 64; ++s) {
    const int t = abs(board[s]);
    if (t == KNIGHT || t == BISHOP) ++minor;
    else if (t && t != KING) ++other;
  }
  return !other && minor <= 1 ? NO_MATERIAL : ONGOING;
}

void refreshLegal() {
  legalCount = (side == myColor && result == ONGOING && !aiTurn) ? generateLegal(legal, false) : 0;
}

void newGame() {
  const int8_t back[8] = {ROOK, KNIGHT, BISHOP, QUEEN, KING, BISHOP, KNIGHT, ROOK};
  memset(board, 0, sizeof(board));
  for (int f = 0; f < 8; ++f) {
    board[f] = back[f];
    board[8 + f] = PAWN;
    board[48 + f] = -PAWN;
    board[56 + f] = -back[f];
  }
  side = 1; castling = 15; ep = NO_SQUARE; halfmove = 0; ply = 0;
  kingSq[0] = 4; kingSq[1] = 60;
  lastFrom = lastTo = NO_SQUARE;
  result = ONGOING;
  aiTurn = false;
  selected = -1;
  focus = 0;
  stage = PLAYING;
  refreshLegal();
}

void playMove(const Move &m) {
  make(m);
  lastFrom = m.from; lastTo = m.to;
  selected = -1;
  focus = 0;
  result = checkResult();
  aiTurn = !netGame && result == ONGOING && side != myColor;
  aiReadyAt = millis() + 350;  // Let the player's move show before the AI thinks.
  refreshLegal();
  if (result == WIN) GameAudio::play(GameAudio::Win);
  else if (result == LOSS) GameAudio::play(GameAudio::Lose);
  else if (result != ONGOING) GameAudio::play(GameAudio::Pop);
  else if (inCheck(side)) GameAudio::play(GameAudio::Warning);
  else GameAudio::play((m.flags & CAPTURE) ? GameAudio::Hit : GameAudio::Click);
}

bool canUndo() { return !netGame && ply > 0; }

// Takes back the player's last move and the computer's reply to it.
void undo() {
  if (!canUndo()) return;
  if (aiTurn || side > 0) unmake();
  if (side < 0 && ply > 0) unmake();
  result = ONGOING;
  aiTurn = false;
  selected = -1;
  focus = 0;
  lastFrom = ply ? history[ply - 1].move.from : NO_SQUARE;
  lastTo = ply ? history[ply - 1].move.to : NO_SQUARE;
  refreshLegal();
  GameAudio::play(GameAudio::Click);
}

bool hasMoves(int sq) {
  for (int i = 0; i < legalCount; ++i) if (legal[i].from == sq) return true;
  return false;
}

void tapSquare(int sq) {
  if (aiTurn || result != ONGOING || side != myColor) return;
  if (selected >= 0) {
    for (int i = 0; i < legalCount; ++i)
      if (legal[i].from == selected && legal[i].to == sq) {
        if (netGame) { const uint8_t msg[3] = {'M', legal[i].from, legal[i].to}; NetLink::send(msg, 3); }
        playMove(legal[i]);
        return;
      }
  }
  if (sq != selected && hasMoves(sq)) { selected = sq; GameAudio::play(GameAudio::Click); }
  else selected = -1;
  focus = 0;
}

// ---- Drawing ---------------------------------------------------------------------
// Black's console turns the board around so its pieces are at the bottom.
inline bool flipped() { return myColor < 0; }
inline int squareX(int sq) { return boardX + (flipped() ? 7 - (sq & 7) : (sq & 7)) * cell; }
inline int squareY(int sq) { return boardY + (flipped() ? (sq >> 3) : 7 - (sq >> 3)) * cell; }
int squareAt(int x, int y) {
  if (x < boardX || y < boardY || x >= boardX + 8 * cell || y >= boardY + 8 * cell) return -1;
  const int col = (x - boardX) / cell, row = (y - boardY) / cell;
  return flipped() ? row * 8 + 7 - col : (7 - row) * 8 + col;
}

// One flat silhouette centered on (x, y), about 24 pixels tall.
void pieceShape(int type, int x, int y, uint16_t c) {
  auto &g = gameFrame;
  switch (type) {
    case PAWN:
      g.fillCircle(x, y - 5, 4, c);
      g.fillTriangle(x, y - 3, x - 6, y + 8, x + 6, y + 8, c);
      g.fillRect(x - 4, y - 1, 9, 2, c);
      break;
    case KNIGHT: {
      // A horse's head facing left, filled as a fan around its middle.
      const int px[] = {x + 1, x + 5, x + 6, x - 5, x - 3, x - 8, x - 8, x - 3};
      const int py[] = {y - 12, y - 6, y + 8, y + 8, y + 1, y + 1, y - 3, y - 9};
      for (int i = 0; i < 8; ++i)
        g.fillTriangle(x + 1, y - 2, px[i], py[i], px[(i + 1) % 8], py[(i + 1) % 8], c);
      break;
    }
    case BISHOP:
      g.fillTriangle(x - 6, y + 8, x + 6, y + 8, x, y - 2, c);
      g.fillEllipse(x, y - 3, 5, 6, c);
      g.fillCircle(x, y - 11, 2, c);
      break;
    case ROOK:
      g.fillRect(x - 5, y - 5, 11, 13, c);
      g.fillRect(x - 7, y - 8, 15, 4, c);
      for (int i = 0; i < 3; ++i) g.fillRect(x - 7 + i * 6, y - 11, 3, 3, c);
      break;
    case QUEEN:
      g.fillTriangle(x - 7, y + 8, x + 7, y + 8, x, y - 1, c);
      g.fillRect(x - 5, y - 4, 11, 5, c);
      g.fillTriangle(x - 6, y - 3, x - 8, y - 10, x - 2, y - 3, c);
      g.fillTriangle(x - 3, y - 3, x, y - 12, x + 3, y - 3, c);
      g.fillTriangle(x + 2, y - 3, x + 8, y - 10, x + 6, y - 3, c);
      g.fillCircle(x - 8, y - 10, 1, c);
      g.fillCircle(x, y - 12, 1, c);
      g.fillCircle(x + 8, y - 10, 1, c);
      break;
    case KING:
      g.fillTriangle(x - 7, y + 8, x + 7, y + 8, x, y - 1, c);
      g.fillRoundRect(x - 6, y - 6, 13, 8, 3, c);
      g.fillRect(x - 1, y - 13, 3, 8, c);
      g.fillRect(x - 3, y - 11, 7, 3, c);
      break;
  }
  g.fillRoundRect(x - 8, y + 7, 17, 4, 1, c);
}

void drawPiece(int piece, int x, int y) {
  if (!piece) return;
  const bool white = piece > 0;
  const int type = abs(piece);
  const uint16_t fill = white ? TFT_WHITE : rgb(36, 36, 36);
  const uint16_t edge = white ? TFT_BLACK : rgb(219, 219, 219);
  // The silhouette nudged one pixel each way leaves a crisp outline.
  for (int d = 0; d < 4; ++d) pieceShape(type, x + steps[d][1], y + steps[d][0], edge);
  pieceShape(type, x, y, fill);
  if (type == KNIGHT) gameFrame.fillRect(x - 3, y - 6, 2, 2, edge);
  else if (type == BISHOP) gameFrame.drawLine(x + 1, y - 6, x + 3, y - 3, edge);
  else if (type != PAWN) gameFrame.drawFastHLine(x - 5, y + 6, 11, edge);
}

void drawFocusBox(int x, int y, int w, int h) {
  gameFrame.drawRect(x, y, w, h, COLOR_GOLD);
  gameFrame.drawRect(x + 1, y + 1, w - 2, h - 2, COLOR_GOLD);
}

void drawBoard() {
  const uint16_t light = rgb(219, 219, 170), dark = rgb(109, 146, 85);
  gameFrame.fillRoundRect(boardX - 3, boardY - 3, 8 * cell + 6, 8 * cell + 6, 4, rgb(109, 73, 0));
  const int checkedKing = result == ONGOING && inCheck(side) ? kingSq[kingIndex(side)] : -1;
  for (int sq = 0; sq < 64; ++sq) {
    const bool isLight = ((sq >> 3) + (sq & 7)) & 1;
    uint16_t c = isLight ? light : dark;
    if (sq == lastFrom || sq == lastTo) c = isLight ? rgb(255, 255, 85) : rgb(182, 182, 0);
    if (sq == selected) c = rgb(255, 182, 0);
    if (sq == checkedKing) c = rgb(255, 73, 85);
    gameFrame.fillRect(squareX(sq), squareY(sq), cell, cell, c);
    // File letters along the bottom and rank numbers down the left.
    gameFrame.setTextColor(isLight ? dark : light);
    if ((sq >> 3) == (flipped() ? 7 : 0)) {
      const char file[2] = {(char)('a' + (sq & 7)), 0};
      gameFrame.drawString(file, squareX(sq) + cell - 7, squareY(sq) + cell - 9, 1);
    }
    if ((sq & 7) == (flipped() ? 7 : 0)) {
      const char rank[2] = {(char)('1' + (sq >> 3)), 0};
      gameFrame.drawString(rank, squareX(sq) + 2, squareY(sq) + 2, 1);
    }
  }
  for (int sq = 0; sq < 64; ++sq)
    drawPiece(board[sq], squareX(sq) + cell / 2, squareY(sq) + cell / 2 - 1);
  // Where the picked piece can go: dots on empty squares, rings on captures.
  if (selected >= 0)
    for (int i = 0; i < legalCount; ++i) {
      if (legal[i].from != selected) continue;
      const int cx = squareX(legal[i].to) + cell / 2, cy = squareY(legal[i].to) + cell / 2;
      if (legal[i].flags & CAPTURE) {
        gameFrame.drawCircle(cx, cy, 13, rgb(182, 0, 0));
        gameFrame.drawCircle(cx, cy, 12, rgb(182, 0, 0));
      } else gameFrame.fillCircle(cx, cy, 4, rgb(36, 73, 0));
    }
}

void drawPanelButton(const TouchButton &b, const char *label, uint16_t fill, bool enabled) {
  if (!enabled) fill = rgb(73, 73, 85);
  gameFrame.fillRoundRect(b.x, b.y, b.w, b.h, 8, fill);
  gameFrame.drawRoundRect(b.x, b.y, b.w, b.h, 8, enabled ? TFT_WHITE : rgb(146, 146, 170));
  gameFrame.setTextColor(enabled ? TFT_WHITE : rgb(146, 146, 170));
  gameFrame.drawCentreString(label, b.x + b.w / 2, b.y + 5, 2);
}

void drawPanel() {
  const int cx = 277;
  gameFrame.fillRoundRect(236, 4, 82, 234, 8, rgb(0, 0, 85));
  gameFrame.drawRoundRect(236, 4, 82, 234, 8, rgb(73, 109, 170));
  gameFrame.setTextColor(COLOR_GOLD);
  gameFrame.drawCentreString("CHESS", cx, 10, 4);
  gameFrame.fillRoundRect(244, 40, 66, 18, 9, levelColors[level]);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawCentreString(netGame ? (myColor > 0 ? "AS WHITE" : "AS BLACK") : levelNames[level], cx, 41, 2);

  const char *line1 = "YOUR", *line2 = "MOVE";
  uint16_t color = COLOR_MINT;
  switch (result) {
    case WIN: line1 = "YOU WIN!"; line2 = "CHECKMATE"; color = COLOR_GOLD; break;
    case LOSS: line1 = "CHECKMATE"; line2 = "YOU LOST"; color = COLOR_PINK; break;
    case STALEMATE: line1 = "DRAW"; line2 = "STALEMATE"; color = TFT_WHITE; break;
    case FIFTY_MOVES: line1 = "DRAW"; line2 = "50 MOVES"; color = TFT_WHITE; break;
    case NO_MATERIAL: line1 = "DRAW"; line2 = "NO MATE"; color = TFT_WHITE; break;
    case TOO_LONG: line1 = "DRAW"; line2 = "LONG GAME"; color = TFT_WHITE; break;
    case ONGOING:
      if (aiTurn) { line1 = "THINKING"; line2 = "..."; color = TFT_WHITE; }
      else if (side != myColor) { line1 = "THEIR"; line2 = "MOVE"; color = TFT_WHITE; }
      else if (inCheck(side)) { line1 = "CHECK!"; line2 = "YOUR MOVE"; color = COLOR_PINK; }
      break;
  }
  gameFrame.setTextColor(color);
  gameFrame.drawCentreString(line1, cx, 68, 2);
  gameFrame.drawCentreString(line2, cx, 86, 2);
  char moveLabel[12];
  snprintf(moveLabel, sizeof(moveLabel), "MOVE %d", ply / 2 + 1);
  gameFrame.setTextColor(rgb(146, 146, 170));
  gameFrame.drawCentreString(moveLabel, cx, 106, 2);
  // Whose turn it is, as that side's king.
  if (result == ONGOING) drawPiece(side * KING, cx, 132);

  drawPanelButton(undoButton, "UNDO", rgb(0, 109, 170), canUndo());
  drawPanelButton(newButton, "NEW GAME", COLOR_PURPLE, true);
  drawPanelButton(leaveButton, "EXIT", rgb(146, 0, 85), true);
}

// Button navigation targets: squares 0..63, then panel buttons as 100 + index.
int buildTargets(int *targets) {
  int n = 0;
  if (selected >= 0) {
    for (int i = 0; i < legalCount; ++i) if (legal[i].from == selected) targets[n++] = legal[i].to;
    return n;
  }
  for (int sq = 0; sq < 64; ++sq) if (board[sq] * myColor > 0 && hasMoves(sq)) targets[n++] = sq;
  for (int i = 0; i < 3; ++i) targets[n++] = 100 + i;
  return n;
}

void drawSelectScreen(uint32_t now) {
  drawSpaceBackdrop(now);
  drawMoonSurface();
  drawBackButton(exitButton);
  gameFrame.setFreeFont(FSSBO18);
  drawTitle("CHESS", 8, COLOR_GOLD, rgb(146, 36, 0));
  gameFrame.setFreeFont(NULL);
  drawLabelPill("PICK YOUR OPPONENT", 44, TFT_WHITE, COLOR_PINK);
  for (int i = 0; i < 3; ++i) drawMenuButton(levelCards[i], levelNames[i], levelColors[i]);
  gameFrame.fillRoundRect(consolesButton.x, consolesButton.y, consolesButton.w, consolesButton.h, 10, rgb(146,36,170));
  gameFrame.drawRoundRect(consolesButton.x, consolesButton.y, consolesButton.w, consolesButton.h, 10, TFT_WHITE);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawCentreString("PLAY ON 2 CONSOLES", 160, consolesButton.y + 9, 2);
  UiNavigation::draw();
}

void render(uint32_t now = millis()) {
  lastFrame = now;
  if (stage == SELECT) drawSelectScreen(now);
  else if (stage == LOBBY) { NetLink::drawLobby("CHESS", now); UiNavigation::draw(); }
  else {
    bands(0, 0, 320, 240, rgb(0, 0, 36), rgb(36, 0, 85), 8);
    drawBoard();
    drawPanel();
    if (showFocus) {
      int targets[80];
      const int n = buildTargets(targets);
      if (n) {
        if (focus >= n) focus = 0;
        const int t = targets[focus];
        if (t >= 100) {
          const TouchButton &b = *panelButtons[t - 100];
          gameFrame.drawRoundRect(b.x - 1, b.y - 1, b.w + 2, b.h + 2, 9, COLOR_GOLD);
          gameFrame.drawRoundRect(b.x - 2, b.y - 2, b.w + 4, b.h + 4, 10, COLOR_GOLD);
        } else drawFocusBox(squareX(t), squareY(t), cell, cell);
      }
    }
    if (netGame && NetLink::lost()) { NetLink::drawLost(); UiNavigation::draw(); }
  }
  gameFrame.pushSprite(0, 0);
}

// P0/P1 move the focus, P2 picks it and P3 cancels a pick or leaves. A pick
// becomes a tap at the target's center; returns true when it did.
bool buttonTap(uint8_t pressed, uint16_t &x, uint16_t &y) {
  int targets[80];
  const int n = buildTargets(targets);
  if (focus >= n) focus = 0;
  const bool wasShown = showFocus;
  showFocus = true;
  if (pressed & 8) {
    if (selected >= 0) {
      const int was = selected;
      selected = -1;
      const int m = buildTargets(targets);
      for (int i = 0; i < m; ++i) if (targets[i] == was) focus = i;
      render();
      return false;
    }
    x = leaveButton.x + leaveButton.w / 2; y = leaveButton.y + leaveButton.h / 2;
    return true;
  }
  if ((pressed & 3) == 1 || (pressed & 3) == 2) {
    if (wasShown && n) focus = (focus + n + ((pressed & 1) ? -1 : 1)) % n;
    render();
    return false;
  }
  if ((pressed & 4) && n) {
    if (!wasShown) { render(); return false; }
    const int t = targets[focus];
    if (t >= 100) {
      const TouchButton &b = *panelButtons[t - 100];
      x = b.x + b.w / 2; y = b.y + b.h / 2;
    } else { x = squareX(t) + cell / 2; y = squareY(t) + cell / 2; }
    return true;
  }
  return false;
}

void leaveNetGame() {
  NetLink::close();
  netGame = false;
  myColor = 1;
  stage = SELECT;
}

// The other console's moves: 'M', from square, to square.
void pollNet(uint32_t now) {
  NetLink::poll(now);
  NetLink::Message m;
  while (NetLink::receive(m)) {
    if (!m.reliable || m.len < 3 || m.data[0] != 'M' || side == myColor || result != ONGOING) continue;
    Move moves[256];
    const int n = generateLegal(moves, false);
    for (int i = 0; i < n; ++i)
      if (moves[i].from == m.data[1] && moves[i].to == m.data[2]) { playMove(moves[i]); break; }
    render(now);
  }
}

int navItems(const TouchButton **items) {
  if (stage == LOBBY) return NetLink::navItems(items);
  if (netGame && NetLink::lost()) { items[0] = &NetLink::okButton; return 1; }
  if (stage != SELECT) return 0;
  for (int i = 0; i < 3; ++i) items[i] = &levelCards[i];
  items[3] = &consolesButton;
  return 4;
}
const TouchButton *navBack() {
  if (stage == LOBBY) return NetLink::back();
  if (netGame && NetLink::lost()) return &NetLink::okButton;
  return stage == SELECT ? &exitButton : nullptr;
}

void update(uint32_t now, bool tapped, uint16_t x, uint16_t y, uint8_t pressed) {
  if (stage == LOBBY) {
    switch (NetLink::lobbyUpdate(now, tapped, x, y)) {
      case NetLink::CANCELLED: stage = SELECT; break;
      case NetLink::JOINED:
        netGame = true;
        myColor = NetLink::isHost ? 1 : -1;
        newGame();
        showFocus = false;
        break;
      default: break;
    }
    if (tapped || now - lastFrame >= 100) render(now);
    return;
  }
  if (stage == SELECT) {
    if (now - lastFrame >= 80) render(now);
    if (!tapped) return;
    if (exitButton.contains(x, y)) { drawGameList(); return; }
    if (consolesButton.contains(x, y)) { NetLink::begin("CH1"); stage = LOBBY; render(now); return; }
    for (int i = 0; i < 3; ++i)
      if (levelCards[i].contains(x, y)) {
        level = i;
        netGame = false;
        myColor = 1;
        newGame();
        showFocus = false;
        GameAudio::play(GameAudio::Start);
        render(now);
        return;
      }
    return;
  }
  if (netGame) {
    pollNet(now);
    if (NetLink::lost()) {
      if (tapped && NetLink::okButton.contains(x, y)) { leaveNetGame(); GameAudio::play(GameAudio::Click); render(now); return; }
      if (now - lastFrame >= 200) render(now);
      return;
    }
  }

  if (pressed & 0x0F) tapped = buttonTap(pressed, x, y) || tapped;
  else if (tapped) showFocus = false;  // Touch hides the button focus box.
  if (tapped) {
    if (leaveButton.contains(x, y)) {
      selected = -1;
      if (netGame) leaveNetGame();
      drawGameList();
      return;
    }
    if (newButton.contains(x, y)) {
      if (netGame) leaveNetGame();
      stage = SELECT;
      GameAudio::play(GameAudio::Click);
      render(now);
      return;
    }
    if (undoButton.contains(x, y)) undo();
    else {
      const int sq = squareAt(x, y);
      if (sq >= 0) tapSquare(sq);
    }
    render(now);
  }
  if (aiTurn && result == ONGOING && (int32_t)(now - aiReadyAt) >= 0) {
    playMove(chooseMove());
    render(millis());
  }
}
} // namespace Chess

void beginChess() {
  GameAudio::stop();
  GameAudio::play(GameAudio::Click);
  gameState = CHESS;
  // An unfinished game against the computer is kept, so coming back resumes it.
  if (Chess::netGame || Chess::stage == Chess::LOBBY) Chess::leaveNetGame();
  if (Chess::stage == Chess::PLAYING && Chess::result != Chess::ONGOING) Chess::stage = Chess::SELECT;
  Chess::selected = -1;
  Chess::showFocus = false;
  Chess::aiReadyAt = millis() + 350;
  Chess::render();
}
