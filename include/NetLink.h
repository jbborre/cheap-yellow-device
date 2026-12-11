#pragma once
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_mac.h>

// Console-to-console link for the two-console games, with a shared lobby
// screen. One console hosts and the other joins NEARBY: ESP-NOW, straight
// between consoles with no router. The radio is only on while linking or
// playing, so its memory is free the rest of the time.
//
// Each game has a three-letter tag so consoles only see hosts of the same
// game. Games send two kinds of messages:
//   send()     - delivered once and in order (moves, choices).
//   sendFast() - may be lost; for things replaced many times a second
//                (button states, positions).
// A ping every second keeps the link alive; after 10 quiet seconds, or when
// the other console leaves, the state becomes LOST.
namespace NetLink {
using GameGfx::rgb;

enum State : uint8_t { CLOSED, CHOOSE, HOSTING, SEARCHING, CONNECTED, LOST };
enum Kind : uint8_t { K_HOST = 1, K_JOIN, K_WELCOME, K_ACK, K_DATA, K_FAST, K_PING, K_BYE };
enum Event { NO_EVENT, CANCELLED, JOINED };
constexpr uint8_t nearbyChannel = 1;
constexpr int headerSize = 6, maxPayload = 200;  // ESP-NOW carries up to 250 bytes.

struct Addr { uint8_t mac[6]; };
struct Message { bool reliable; uint8_t len; uint8_t data[maxPayload]; };

State state = CLOSED;
bool isHost = false;
uint32_t seed = 0;            // Shared random seed, chosen by the host.
const char *lostReason = "";

char tag[4] = "";
bool radioOpen = false, joining = false, joinedEvent = false;
Addr peer, joinTarget;
struct Found { Addr addr; char name[20]; uint32_t seen; };
Found found[4];
int foundCount = 0;
uint32_t lastBeacon = 0, lastHeard = 0, lastPing = 0, lastJoin = 0, sentAt = 0;
char note[40] = "";

struct Outgoing { uint16_t seq; uint8_t len; uint8_t bytes[headerSize + maxPayload]; };
Outgoing outbox[8];
int outCount = 0;
uint16_t outSeq = 0, inSeq = 0;
Message inbox[8];
int inHead = 0, inTail = 0;

const uint8_t broadcastMac[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
// ESP-NOW delivers packets on the Wi-Fi task; they wait here for the game loop.
struct RawPacket { uint8_t mac[6]; uint8_t len; uint8_t data[250]; };
RawPacket rawQueue[8];
volatile int rawHead = 0, rawTail = 0;
portMUX_TYPE rawLock = portMUX_INITIALIZER_UNLOCKED;

const TouchButton backButton = {8, 6, 60, 25};
const TouchButton hostButton = {40, 96, 118, 44}, joinButton = {162, 96, 118, 44};
const TouchButton cancelButton = {100, 200, 120, 30};
const TouchButton okButton = {110, 140, 100, 30};
TouchButton foundButtons[4];

// ---- Radio --------------------------------------------------------------------------------
void onNowReceive(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  portENTER_CRITICAL(&rawLock);
  const int next = (rawHead + 1) % 8;
  if (next != rawTail && len > 0 && len <= 250) {
    RawPacket &p = rawQueue[rawHead];
    memcpy(p.mac, info->src_addr, 6);
    memcpy(p.data, data, len);
    p.len = len;
    rawHead = next;
  }
  portEXIT_CRITICAL(&rawLock);
}

bool sameAddr(const Addr &a, const Addr &b) { return !memcmp(a.mac, b.mac, 6); }

void addNowPeer(const uint8_t *mac) {
  if (esp_now_is_peer_exist(mac)) return;
  esp_now_peer_info_t info = {};
  memcpy(info.peer_addr, mac, 6);
  info.channel = 0;  // The current channel.
  info.ifidx = WIFI_IF_STA;
  esp_now_add_peer(&info);
}

void sendTo(const Addr &to, const uint8_t *bytes, int len) {
  if (!radioOpen) return;
  addNowPeer(to.mac);
  esp_now_send(to.mac, bytes, len);
}

bool receiveRaw(uint8_t *buf, int &len, Addr &from) {
  if (!radioOpen) return false;
  bool got = false;
  portENTER_CRITICAL(&rawLock);
  if (rawTail != rawHead) {
    const RawPacket &p = rawQueue[rawTail];
    memcpy(from.mac, p.mac, 6);
    memcpy(buf, p.data, p.len);
    len = p.len;
    rawTail = (rawTail + 1) % 8;
    got = true;
  }
  portEXIT_CRITICAL(&rawLock);
  return got;
}

bool openRadio() {
  if (radioOpen) return true;
  rawHead = rawTail = 0;
  WiFi.persistent(false);
  if (!WiFi.mode(WIFI_STA)) { strcpy(note, "RADIO COULDN'T START (LOW MEMORY)"); return false; }
  // Forget any network saved by older firmware, so the radio never wanders
  // off the consoles' shared channel to join it.
  WiFi.setAutoReconnect(false);
  WiFi.disconnect(false, true);
  esp_wifi_set_channel(nearbyChannel, WIFI_SECOND_CHAN_NONE);
  if (esp_now_init() != ESP_OK) { WiFi.mode(WIFI_OFF); strcpy(note, "NEARBY COULDN'T START"); return false; }
  esp_now_register_recv_cb(onNowReceive);
  addNowPeer(broadcastMac);
  radioOpen = true;
  return true;
}

void closeRadio() {
  if (!radioOpen) return;
  esp_now_deinit();
  WiFi.mode(WIFI_OFF);  // Hands the radio's memory back to the games.
  radioOpen = false;
}

void deviceName(char *out, size_t size) {
  uint8_t mac[6];
  esp_read_mac(mac, ESP_MAC_WIFI_STA);  // Works with the radio off.
#if defined(EVIE_HOME) && EVIE_HOME
  snprintf(out, size, "EVIE-%02X%02X", mac[4], mac[5]);
#else
  snprintf(out, size, "AUGGIE-%02X%02X", mac[4], mac[5]);
#endif
}

// ---- Packets ------------------------------------------------------------------------------
// [0..2] game tag, [3] kind, [4..5] sequence number, then the payload.
int makePacket(uint8_t *out, Kind kind, uint16_t seq, const void *payload, int len) {
  memcpy(out, tag, 3);
  out[3] = kind;
  out[4] = seq & 0xFF; out[5] = seq >> 8;
  if (len) memcpy(out + headerSize, payload, len);
  return headerSize + len;
}

void sendKind(const Addr &to, Kind kind, uint16_t seq = 0, const void *payload = nullptr, int len = 0) {
  uint8_t bytes[headerSize + maxPayload];
  sendTo(to, bytes, makePacket(bytes, kind, seq, payload, min(len, maxPayload)));
}

void pushInbox(bool reliable, const uint8_t *data, int len) {
  int next = (inHead + 1) % 8;
  if (next == inTail) inTail = (inTail + 1) % 8;  // Full: drop the oldest.
  Message &m = inbox[inHead];
  m.reliable = reliable;
  m.len = min(len, maxPayload);
  memcpy(m.data, data, m.len);
  inHead = next;
}

void resetSession(uint32_t now) {
  outCount = 0; outSeq = 0; inSeq = 0;
  inHead = inTail = 0;
  lastHeard = lastPing = now;
}

void poll(uint32_t now) {
  if (!radioOpen) return;
  uint8_t buf[256];
  int len;
  Addr from;
  for (int guard = 0; guard < 12 && receiveRaw(buf, len, from); ++guard) {
    if (len < headerSize || memcmp(buf, tag, 3)) continue;
    const Kind kind = (Kind)buf[3];
    const uint16_t seq = buf[4] | (buf[5] << 8);
    const uint8_t *payload = buf + headerSize;
    const int size = len - headerSize;
    if (kind == K_HOST) {
      if (state != SEARCHING) continue;
      int slot = -1;
      for (int i = 0; i < foundCount; ++i) if (sameAddr(found[i].addr, from)) slot = i;
      if (slot < 0 && foundCount < 4) slot = foundCount++;
      if (slot < 0) continue;
      found[slot].addr = from;
      found[slot].seen = now;
      const int n = min(size, (int)sizeof(found[slot].name) - 1);
      memcpy(found[slot].name, payload, n);
      found[slot].name[n] = 0;
    } else if (kind == K_JOIN) {
      if (state == HOSTING) {
        peer = from;
        seed = esp_random() | 1;
        state = CONNECTED;
        resetSession(now);
        joinedEvent = true;
      }
      if (state == CONNECTED && isHost && sameAddr(from, peer)) sendKind(peer, K_WELCOME, 0, &seed, 4);
    } else if (kind == K_WELCOME) {
      if (state == SEARCHING && joining && sameAddr(from, joinTarget) && size >= 4) {
        peer = from;
        memcpy(&seed, payload, 4);
        state = CONNECTED;
        resetSession(now);
        joinedEvent = true;
      }
    } else if (state == CONNECTED && sameAddr(from, peer)) {
      lastHeard = now;
      if (kind == K_ACK) {
        if (outCount && outbox[0].seq == seq) {
          for (int i = 1; i < outCount; ++i) outbox[i - 1] = outbox[i];
          if (--outCount) { sendTo(peer, outbox[0].bytes, outbox[0].len); sentAt = now; }
        }
      } else if (kind == K_DATA) {
        // In order only: a later message waits for the earlier one's resend.
        const uint16_t ahead = seq - inSeq;  // 1: next; 0 or "negative": already have it.
        if (ahead <= 1 || ahead > 0x8000) sendKind(peer, K_ACK, seq);
        if (seq == (uint16_t)(inSeq + 1)) { inSeq = seq; pushInbox(true, payload, size); }
      } else if (kind == K_FAST) pushInbox(false, payload, size);
      else if (kind == K_BYE) { state = LOST; lostReason = "THE OTHER PLAYER LEFT"; }
    }
  }
  if (state == HOSTING && now - lastBeacon > 1000) {
    lastBeacon = now;
    char name[20];
    deviceName(name, sizeof(name));
    Addr all;
    memcpy(all.mac, broadcastMac, 6);
    sendKind(all, K_HOST, 0, name, strlen(name));
  }
  if (state == SEARCHING) {
    for (int i = 0; i < foundCount; ++i)
      if (now - found[i].seen > 4000) { found[i] = found[--foundCount]; --i; }
    if (joining && now - lastJoin > 500) { lastJoin = now; sendKind(joinTarget, K_JOIN); }
  }
  if (state == CONNECTED) {
    if (outCount && now - sentAt > 250) { sendTo(peer, outbox[0].bytes, outbox[0].len); sentAt = now; }
    if (now - lastPing > 1000) { lastPing = now; sendKind(peer, K_PING); }
    if (now - lastHeard > 10000) { state = LOST; lostReason = "CONNECTION LOST"; }
  }
}

// ---- Game interface -----------------------------------------------------------------------
bool connected() { return state == CONNECTED; }
bool lost() { return state == LOST; }
bool inLobby() { return state == CHOOSE || state == HOSTING || state == SEARCHING; }

void send(const void *data, int len) {
  if (state != CONNECTED || outCount >= 8) return;
  Outgoing &o = outbox[outCount++];
  o.seq = ++outSeq;
  o.len = makePacket(o.bytes, K_DATA, o.seq, data, min(len, maxPayload));
  if (outCount == 1) { sendTo(peer, o.bytes, o.len); sentAt = millis(); }
}

void sendFast(const void *data, int len) {
  if (state == CONNECTED) sendKind(peer, K_FAST, 0, data, len);
}

bool receive(Message &m) {
  if (inTail == inHead) return false;
  m = inbox[inTail];
  inTail = (inTail + 1) % 8;
  return true;
}

// Opens the lobby for a game. tag: three letters naming the game.
void begin(const char *gameTag) {
  strncpy(tag, gameTag, 3);
  tag[3] = 0;
  state = CHOOSE;
  foundCount = 0;
  joining = joinedEvent = false;
  note[0] = 0;
}

// Leaves the lobby or the game, telling the other console.
void close() {
  if (state == CONNECTED) for (int i = 0; i < 3; ++i) sendKind(peer, K_BYE);
  closeRadio();
  state = CLOSED;
  outCount = 0;
  inHead = inTail = 0;
}

// ---- Lobby screen ------------------------------------------------------------------------------
void lobbyButton(const TouchButton &b, const char *label, uint16_t fill) {
  gameFrame.fillRoundRect(b.x, b.y, b.w, b.h, 8, fill);
  gameFrame.drawRoundRect(b.x, b.y, b.w, b.h, 8, TFT_WHITE);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawCentreString(label, b.x + b.w / 2, b.y + b.h / 2 - 7, 2);
}

void drawLobby(const char *title, uint32_t now) {
  bands(0, 0, 320, 240, rgb(0,36,85), rgb(36,0,85), 8);
  char line[48];
  if (state == CHOOSE) {
    drawBackButton(backButton);
    gameFrame.setTextColor(COLOR_GOLD);
    gameFrame.drawCentreString(title, 186, 10, 2);
    gameFrame.setTextColor(TFT_WHITE);
    gameFrame.drawCentreString("PLAY ON 2 CONSOLES", 160, 34, 2);
    gameFrame.setTextColor(COLOR_MINT);
    gameFrame.drawCentreString("NEARBY - NO ROUTER NEEDED", 160, 62, 1);
    lobbyButton(hostButton, "HOST", rgb(0,109,146));
    lobbyButton(joinButton, "JOIN", rgb(0,109,146));
    gameFrame.setTextColor(rgb(182,182,219));
    gameFrame.drawCentreString("ONE CONSOLE HOSTS, THE OTHER JOINS", 160, 156, 1);
    gameFrame.drawCentreString("KEEP THE CONSOLES WITHIN A ROOM OR TWO", 160, 172, 1);
    if (note[0]) { gameFrame.setTextColor(COLOR_PINK); gameFrame.drawCentreString(note, 160, 206, 1); }
  } else if (state == HOSTING) {
    gameFrame.setTextColor(COLOR_GOLD);
    gameFrame.drawCentreString(title, 160, 20, 2);
    gameFrame.setTextColor(TFT_WHITE);
    gameFrame.drawCentreString((now / 500) % 2 ? "WAITING FOR A PLAYER..." : "WAITING FOR A PLAYER", 160, 70, 4);
    char name[20];
    deviceName(name, sizeof(name));
    snprintf(line, sizeof(line), "THIS CONSOLE IS %s", name);
    gameFrame.drawCentreString(line, 160, 110, 2);
    gameFrame.setTextColor(rgb(182,182,219));
    gameFrame.drawCentreString("ON THE OTHER CONSOLE, TAP JOIN", 160, 140, 1);
    gameFrame.drawCentreString("KEEP THE CONSOLES WITHIN A ROOM OR TWO", 160, 154, 1);
    lobbyButton(cancelButton, "CANCEL", rgb(146,0,85));
  } else if (state == SEARCHING) {
    gameFrame.setTextColor(COLOR_GOLD);
    gameFrame.drawCentreString("JOIN A GAME", 160, 12, 4);
    if (!foundCount) {
      gameFrame.setTextColor(TFT_WHITE);
      gameFrame.drawCentreString((now / 500) % 2 ? "LOOKING FOR GAMES..." : "LOOKING FOR GAMES", 160, 90, 2);
      gameFrame.setTextColor(rgb(182,182,219));
      gameFrame.drawCentreString("ASK THE OTHER PLAYER TO TAP HOST", 160, 116, 1);
    }
    for (int i = 0; i < foundCount; ++i) {
      foundButtons[i] = {40, (int16_t)(46 + i * 36), 240, 30};
      lobbyButton(foundButtons[i], joining && sameAddr(found[i].addr, joinTarget) ? "JOINING..." : found[i].name, rgb(0,109,170));
    }
    lobbyButton(cancelButton, "CANCEL", rgb(146,0,85));
  }
}

// A box over the game when the link drops; OK closes it.
void drawLost() {
  gameFrame.fillRoundRect(50, 76, 220, 104, 12, rgb(36,0,0));
  gameFrame.drawRoundRect(50, 76, 220, 104, 12, COLOR_PINK);
  gameFrame.setTextColor(COLOR_PINK);
  gameFrame.drawCentreString(lostReason, 160, 96, 2);
  lobbyButton(okButton, "OK", COLOR_PURPLE);
}

int navItems(const TouchButton **items) {
  int n = 0;
  if (state == CHOOSE) {
    items[n++] = &hostButton; items[n++] = &joinButton;
  } else if (state == SEARCHING) {
    for (int i = 0; i < foundCount; ++i) items[n++] = &foundButtons[i];
    items[n++] = &cancelButton;
  } else if (state == HOSTING) items[n++] = &cancelButton;
  else if (state == LOST) items[n++] = &okButton;
  return n;
}
const TouchButton *back() {
  return state == CHOOSE ? &backButton : state == LOST ? &okButton : &cancelButton;
}
int navContext() { return (int)state; }

// Runs the lobby: JOINED once the consoles are linked (isHost tells which
// one this is), CANCELLED when the player backs out.
Event lobbyUpdate(uint32_t now, bool tapped, uint16_t x, uint16_t y) {
  poll(now);
  if (joinedEvent) { joinedEvent = false; GameAudio::play(GameAudio::Start); return JOINED; }
  if (!tapped) return NO_EVENT;
  if (state == CHOOSE) {
    if (backButton.contains(x, y)) { state = CLOSED; GameAudio::play(GameAudio::Click); return CANCELLED; }
    const bool host = hostButton.contains(x, y), join = joinButton.contains(x, y);
    if (!host && !join) return NO_EVENT;
    GameAudio::play(GameAudio::Click);
    if (!openRadio()) return NO_EVENT;
    isHost = host;
    state = host ? HOSTING : SEARCHING;
    foundCount = 0; joining = false; lastBeacon = 0;
  } else if (cancelButton.contains(x, y)) {
    closeRadio();
    state = CHOOSE;
    GameAudio::play(GameAudio::Click);
  } else if (state == SEARCHING) {
    for (int i = 0; i < foundCount; ++i)
      if (foundButtons[i].contains(x, y)) {
        joining = true; joinTarget = found[i].addr; lastJoin = 0;
        GameAudio::play(GameAudio::Click);
      }
  }
  return NO_EVENT;
}
} // namespace NetLink
