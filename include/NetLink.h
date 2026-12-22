#pragma once
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_mac.h>

// Console-to-console link for the multi-console games, with a shared lobby
// screen. One console hosts and the others join NEARBY: ESP-NOW, straight
// between consoles with no router. The radio is only on while linking or
// playing, so its memory is free the rest of the time.
//
// Two-player games call begin(tag): the host links with the first console
// that joins. Group games call beginGroup(tag, players, info): up to 3
// consoles join the host's lobby, which lists them, and the host taps START.
// The host is player 0 and guests are 1, 2, 3 in the order they joined.
// Guests only talk to the host, which passes each guest's messages on to the
// other guests, so every console sees messages in the same order. If a guest
// goes quiet the host carries on, and dropped() says which player left.
//
// Each game has a three-letter tag so consoles only see hosts of the same
// game. Games send two kinds of messages:
//   send()     - delivered once and in order (moves, choices).
//   sendFast() - may be lost; for things replaced many times a second
//                (button states, positions).
// A ping every second keeps the link alive. A guest whose host has been quiet
// for 10 seconds, or has left, becomes LOST; so does a two-player host.
namespace NetLink {
using GameGfx::rgb;

// Two-player games never reach WAITING, so their states keep these numbers.
enum State : uint8_t { CLOSED, CHOOSE, HOSTING, SEARCHING, CONNECTED, LOST, WAITING };
enum Kind : uint8_t { K_HOST = 1, K_JOIN, K_WELCOME, K_ACK, K_DATA, K_FAST, K_PING, K_BYE, K_START };
enum Event { NO_EVENT, CANCELLED, JOINED };
constexpr uint8_t nearbyChannel = 1;
constexpr int headerSize = 6, maxPayload = 200;  // ESP-NOW carries up to 250 bytes.
constexpr int maxGuests = 3, maxInfo = 8, outboxSize = 8;
constexpr uint32_t quietLimit = 10000, beaconEvery = 300;

// from: the player who sent it. A guest sees everything as from the host (0),
// so games that need the original sender put it in the message.
struct Message { bool reliable; uint8_t from, len; uint8_t data[maxPayload]; };

State state = CLOSED;
bool isHost = false;
uint32_t seed = 0;                 // Shared random seed, chosen by the host.
const char *lostReason = "";
int playerIndex = 0, playerCount = 2;  // Known once the game starts.
uint8_t startInfo[maxInfo];        // The host game's setup, passed to guests at START.
int maxPlayers = 2;

char tag[4] = "";
bool radioOpen = false, joining = false, joinedEvent = false;
uint8_t joinTarget[6];
struct Found { uint8_t mac[6]; char name[20]; uint32_t seen; };
Found found[4];
int foundCount = 0;
uint32_t lastBeacon = 0, lastJoin = 0;
char note[40] = "";

struct Outgoing { uint16_t seq; uint8_t len; uint8_t bytes[headerSize + maxPayload]; };
// A linked console: a guest has one (the host); the host has one per guest.
struct Peer {
  uint8_t mac[6];
  char name[20];
  bool active;
  Outgoing outbox[outboxSize];
  int outCount;
  uint16_t outSeq, inSeq;
  uint32_t lastHeard, lastPing, sentAt;
} peers[maxGuests];
int peerCount = 0;
Message inbox[8];
int inHead = 0, inTail = 0;
int droppedQueue[maxGuests], droppedCount = 0;

const uint8_t broadcastMac[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
// ESP-NOW delivers packets on the Wi-Fi task; they wait here for the game loop.
struct RawPacket { uint8_t mac[6]; uint8_t len; uint8_t data[250]; };
RawPacket rawQueue[8];
volatile int rawHead = 0, rawTail = 0;
portMUX_TYPE rawLock = portMUX_INITIALIZER_UNLOCKED;

const TouchButton backButton = {8, 6, 60, 25};
const TouchButton hostButton = {40, 96, 118, 44}, joinButton = {162, 96, 118, 44};
const TouchButton cancelButton = {100, 200, 120, 30};
const TouchButton startButton = {40, 200, 116, 30}, groupCancel = {164, 200, 116, 30};
const TouchButton okButton = {110, 140, 100, 30};
TouchButton foundButtons[4];

bool group() { return maxPlayers > 2; }
int activeGuests() {
  int n = 0;
  for (int i = 0; i < peerCount; ++i) n += peers[i].active;
  return n;
}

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

bool sameMac(const uint8_t *a, const uint8_t *b) { return !memcmp(a, b, 6); }

void addNowPeer(const uint8_t *mac) {
  if (esp_now_is_peer_exist(mac)) return;
  esp_now_peer_info_t info = {};
  memcpy(info.peer_addr, mac, 6);
  info.channel = 0;  // The current channel.
  info.ifidx = WIFI_IF_STA;
  esp_now_add_peer(&info);
}

void sendRaw(const uint8_t *mac, const uint8_t *bytes, int len) {
  if (!radioOpen) return;
  addNowPeer(mac);
  esp_now_send(mac, bytes, len);
}

bool receiveRaw(uint8_t *buf, int &len, uint8_t *mac) {
  if (!radioOpen) return false;
  bool got = false;
  portENTER_CRITICAL(&rawLock);
  if (rawTail != rawHead) {
    const RawPacket &p = rawQueue[rawTail];
    memcpy(mac, p.mac, 6);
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
  // Without a router the radio naps between packets by default, and a console
  // that is only listening then misses hosts and snapshots. Keep it awake.
  WiFi.setSleep(false);
  if (!WiFi.mode(WIFI_STA)) { strcpy(note, "RADIO COULDN'T START (LOW MEMORY)"); return false; }
  // Forget any network saved by older firmware, so the radio never wanders
  // off the consoles' shared channel to join it.
  WiFi.setAutoReconnect(false);
  WiFi.disconnect(false, true);
  const bool tuned = esp_wifi_set_ps(WIFI_PS_NONE) == ESP_OK &&
                     esp_wifi_set_channel(nearbyChannel, WIFI_SECOND_CHAN_NONE) == ESP_OK;
  if (!tuned || esp_now_init() != ESP_OK) { WiFi.mode(WIFI_OFF); strcpy(note, "NEARBY COULDN'T START"); return false; }
  esp_now_register_recv_cb(onNowReceive);
  addNowPeer(broadcastMac);
  radioOpen = true;
  note[0] = 0;
  Serial.printf("Nearby radio on, free heap: %u\n", (unsigned)ESP.getFreeHeap());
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

void sendKind(const uint8_t *mac, Kind kind, uint16_t seq = 0, const void *payload = nullptr, int len = 0) {
  uint8_t bytes[headerSize + maxPayload];
  sendRaw(mac, bytes, makePacket(bytes, kind, seq, payload, min(len, maxPayload)));
}

// Reliable messages wait in the peer's outbox, one in flight at a time,
// resent until the peer acknowledges them.
void queueReliable(Peer &p, Kind kind, const void *data, int len, uint32_t now) {
  if (!p.active || p.outCount >= outboxSize) return;
  Outgoing &o = p.outbox[p.outCount++];
  o.seq = ++p.outSeq;
  o.len = makePacket(o.bytes, kind, o.seq, data, min(len, maxPayload));
  if (p.outCount == 1) { sendRaw(p.mac, o.bytes, o.len); p.sentAt = now; }
}

bool inboxFull() { return (inHead + 1) % 8 == inTail; }
void pushInbox(bool reliable, int from, const uint8_t *data, int len) {
  if (inboxFull()) return;  // Only fast messages get here; another is on its way.
  const int next = (inHead + 1) % 8;
  Message &m = inbox[inHead];
  m.reliable = reliable;
  m.from = from;
  m.len = min(len, maxPayload);
  memcpy(m.data, data, m.len);
  inHead = next;
}

Peer *peerFor(const uint8_t *mac) {
  for (int i = 0; i < peerCount; ++i) if (peers[i].active && sameMac(peers[i].mac, mac)) return &peers[i];
  return nullptr;
}
int slotOf(const Peer &p) { return isHost ? (int)(&p - peers) + 1 : 0; }

void resetPeer(Peer &p, const uint8_t *mac, const char *name, uint32_t now) {
  memset(&p, 0, sizeof(p));
  memcpy(p.mac, mac, 6);
  strncpy(p.name, name, sizeof(p.name) - 1);
  p.active = true;
  p.lastHeard = p.lastPing = now;
}

void dropPeer(Peer &p, const char *reason) {
  if (!p.active) return;
  p.active = false;
  p.outCount = 0;
  if (!isHost) { state = LOST; lostReason = reason; return; }
  if (state == HOSTING) {
    // Still in the lobby: take them off the list.
    const int i = &p - peers;
    for (int k = i + 1; k < peerCount; ++k) peers[k - 1] = peers[k];
    --peerCount;
  } else if (state == CONNECTED) {
    if (droppedCount < maxGuests) droppedQueue[droppedCount++] = slotOf(p);
    if (!group()) { state = LOST; lostReason = reason; }
  }
}

// A reliable message has arrived in order.
void deliver(Peer &p, Kind kind, const uint8_t *payload, int size, uint32_t now) {
  if (kind == K_START) {
    if (state != WAITING || size < 2) return;
    playerIndex = payload[0];
    playerCount = payload[1];
    memset(startInfo, 0, sizeof(startInfo));
    memcpy(startInfo, payload + 2, min(size - 2, maxInfo));
    state = CONNECTED;
    joinedEvent = true;
    return;
  }
  if (state != CONNECTED) return;
  pushInbox(true, slotOf(p), payload, size);
  if (isHost && group())
    for (int i = 0; i < peerCount; ++i)
      if (&peers[i] != &p) queueReliable(peers[i], K_DATA, payload, size, now);
}

void poll(uint32_t now) {
  if (!radioOpen) return;
  uint8_t buf[256], mac[6];
  int len;
  for (int guard = 0; guard < 16 && receiveRaw(buf, len, mac); ++guard) {
    if (len < headerSize || memcmp(buf, tag, 3)) continue;
    const Kind kind = (Kind)buf[3];
    const uint16_t seq = buf[4] | (buf[5] << 8);
    const uint8_t *payload = buf + headerSize;
    const int size = len - headerSize;
    if (kind == K_HOST) {
      if (state != SEARCHING) continue;
      int slot = -1;
      for (int i = 0; i < foundCount; ++i) if (sameMac(found[i].mac, mac)) slot = i;
      if (slot < 0 && foundCount < 4) slot = foundCount++;
      if (slot < 0) continue;
      memcpy(found[slot].mac, mac, 6);
      found[slot].seen = now;
      const int n = min(size, (int)sizeof(found[slot].name) - 1);
      memcpy(found[slot].name, payload, n);
      found[slot].name[n] = 0;
    } else if (kind == K_JOIN) {
      if (!isHost || (state != HOSTING && state != CONNECTED)) continue;
      Peer *p = peerFor(mac);
      if (!p && state == HOSTING && peerCount < maxPlayers - 1) {
        char name[20] = "";
        memcpy(name, payload, min(size, (int)sizeof(name) - 1));
        p = &peers[peerCount++];
        resetPeer(*p, mac, name, now);
      }
      if (!p) continue;
      p->lastHeard = now;
      // Two-player games start straight away; group games wait for START.
      uint8_t welcome[5];
      memcpy(welcome, &seed, 4);
      welcome[4] = !group();
      sendKind(mac, K_WELCOME, 0, welcome, 5);
      if (!group() && state == HOSTING) { state = CONNECTED; playerIndex = 0; playerCount = 2; joinedEvent = true; }
    } else if (kind == K_WELCOME) {
      if (state != SEARCHING || !joining || !sameMac(mac, joinTarget) || size < 5) continue;
      const char *hostName = "";
      for (int i = 0; i < foundCount; ++i) if (sameMac(found[i].mac, mac)) hostName = found[i].name;
      peerCount = 1;
      resetPeer(peers[0], mac, hostName, now);
      memcpy(&seed, payload, 4);
      if (payload[4]) { state = CONNECTED; playerIndex = 1; playerCount = 2; joinedEvent = true; }
      else state = WAITING;
    } else {
      Peer *p = peerFor(mac);
      if (!p || (state != CONNECTED && state != WAITING && state != HOSTING)) continue;
      p->lastHeard = now;
      if (kind == K_ACK) {
        if (p->outCount && p->outbox[0].seq == seq) {
          for (int i = 1; i < p->outCount; ++i) p->outbox[i - 1] = p->outbox[i];
          if (--p->outCount) { sendRaw(p->mac, p->outbox[0].bytes, p->outbox[0].len); p->sentAt = now; }
        }
      } else if (kind == K_DATA || kind == K_START) {
        // In order only: a later message waits for the earlier one's resend.
        // With no room for it, stay quiet so it is sent again.
        if (kind == K_DATA && seq == (uint16_t)(p->inSeq + 1) && inboxFull()) continue;
        const uint16_t ahead = seq - p->inSeq;  // 1: next; 0 or "negative": already have it.
        if (ahead <= 1 || ahead > 0x8000) sendKind(p->mac, K_ACK, seq);
        if (seq == (uint16_t)(p->inSeq + 1)) { p->inSeq = seq; deliver(*p, kind, payload, size, now); }
      } else if (kind == K_FAST) {
        if (state != CONNECTED) continue;
        pushInbox(false, slotOf(*p), payload, size);
        if (isHost && group())
          for (int i = 0; i < peerCount; ++i)
            if (&peers[i] != p && peers[i].active) sendKind(peers[i].mac, K_FAST, 0, payload, size);
      } else if (kind == K_BYE) {
        dropPeer(*p, isHost || !group() ? "THE OTHER PLAYER LEFT" : "THE HOST LEFT THE GAME");
      }
    }
  }
  if (state == HOSTING && now - lastBeacon >= beaconEvery && peerCount < maxPlayers - 1) {
    lastBeacon = now;
    char name[24];
    deviceName(name, sizeof(name));
    if (group()) { const int n = strlen(name); snprintf(name + n, sizeof(name) - n, " %d/%d", peerCount + 1, maxPlayers); }
    sendKind(broadcastMac, K_HOST, 0, name, strlen(name));
  }
  if (state == SEARCHING) {
    for (int i = 0; i < foundCount; ++i)
      if (now - found[i].seen > 4000) { found[i] = found[--foundCount]; --i; }
    if (joining && now - lastJoin > 500) {
      lastJoin = now;
      char name[20];
      deviceName(name, sizeof(name));
      sendKind(joinTarget, K_JOIN, 0, name, strlen(name));
    }
  }
  if (state == CONNECTED || state == WAITING || state == HOSTING) {
    for (int i = 0; i < peerCount; ++i) {
      Peer &p = peers[i];
      if (!p.active) continue;
      if (p.outCount && now - p.sentAt > 250) { sendRaw(p.mac, p.outbox[0].bytes, p.outbox[0].len); p.sentAt = now; }
      if (now - p.lastPing > 1000) { p.lastPing = now; sendKind(p.mac, K_PING); }
      if (now - p.lastHeard > quietLimit) {
        dropPeer(p, isHost || !group() ? "CONNECTION LOST" : "LOST THE HOST");
        if (state == HOSTING) --i;  // The list moved up.
      }
    }
  }
}

// ---- Game interface -----------------------------------------------------------------------
bool connected() { return state == CONNECTED; }
bool lost() { return state == LOST; }
bool inLobby() { return state == CHOOSE || state == HOSTING || state == SEARCHING || state == WAITING; }

// The host sends to every guest; a guest sends to the host (which passes it on).
void send(const void *data, int len) {
  if (state != CONNECTED) return;
  for (int i = 0; i < peerCount; ++i) queueReliable(peers[i], K_DATA, data, len, millis());
}

void sendFast(const void *data, int len) {
  if (state != CONNECTED) return;
  for (int i = 0; i < peerCount; ++i) if (peers[i].active) sendKind(peers[i].mac, K_FAST, 0, data, len);
}

bool receive(Message &m) {
  if (inTail == inHead) return false;
  m = inbox[inTail];
  inTail = (inTail + 1) % 8;
  return true;
}

// Host, group games: the next player whose console left, or -1.
int dropped() {
  if (!droppedCount) return -1;
  const int slot = droppedQueue[0];
  for (int i = 1; i < droppedCount; ++i) droppedQueue[i - 1] = droppedQueue[i];
  --droppedCount;
  return slot;
}

// Opens the lobby. players: 2 for a two-player game, up to 4 for a group
// game. info: up to 8 bytes of the host's setup, handed to guests at START.
void beginGroup(const char *gameTag, int players, const void *info = nullptr, int infoLen = 0) {
  strncpy(tag, gameTag, 3);
  tag[3] = 0;
  maxPlayers = constrain(players, 2, maxGuests + 1);
  memset(startInfo, 0, sizeof(startInfo));
  if (info) memcpy(startInfo, info, min(infoLen, maxInfo));
  state = CHOOSE;
  foundCount = peerCount = droppedCount = 0;
  joining = joinedEvent = false;
  inHead = inTail = 0;
  note[0] = 0;
}
void begin(const char *gameTag) { beginGroup(gameTag, 2); }

void sayBye() {
  bool said = false;
  for (int i = 0; i < peerCount; ++i)
    if (peers[i].active) for (int k = 0; k < 3; ++k) { sendKind(peers[i].mac, K_BYE); said = true; }
  // Packets leave in the background; closing the radio now would lose them.
  if (said) delay(40);
}

// Leaves the lobby or the game, telling the other consoles.
void close() {
  if (state == CONNECTED || state == WAITING || state == HOSTING) sayBye();
  closeRadio();
  state = CLOSED;
  peerCount = droppedCount = 0;
  inHead = inTail = 0;
}

// The host starts a group game with everyone in the lobby.
void startGroup(uint32_t now) {
  playerIndex = 0;
  playerCount = 1 + peerCount;
  for (int i = 0; i < peerCount; ++i) {
    uint8_t msg[2 + maxInfo] = {(uint8_t)(i + 1), (uint8_t)playerCount};
    memcpy(msg + 2, startInfo, maxInfo);
    queueReliable(peers[i], K_START, msg, sizeof(msg), now);
  }
  state = CONNECTED;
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
    snprintf(line, sizeof(line), group() ? "PLAY ON 2-%d CONSOLES" : "PLAY ON 2 CONSOLES", maxPlayers);
    gameFrame.drawCentreString(line, 160, 34, 2);
    gameFrame.setTextColor(COLOR_MINT);
    gameFrame.drawCentreString("NEARBY - NO ROUTER NEEDED", 160, 62, 1);
    lobbyButton(hostButton, "HOST", rgb(0,109,146));
    lobbyButton(joinButton, "JOIN", rgb(0,109,146));
    gameFrame.setTextColor(rgb(182,182,219));
    gameFrame.drawCentreString(group() ? "ONE CONSOLE HOSTS, THE OTHERS JOIN" : "ONE CONSOLE HOSTS, THE OTHER JOINS", 160, 156, 1);
    gameFrame.drawCentreString("KEEP THE CONSOLES WITHIN A ROOM OR TWO", 160, 172, 1);
    if (note[0]) { gameFrame.setTextColor(COLOR_PINK); gameFrame.drawCentreString(note, 160, 206, 1); }
  } else if (state == HOSTING && group()) {
    // The list of who's in, and START once there's someone to play.
    gameFrame.setTextColor(COLOR_GOLD);
    gameFrame.drawCentreString(title, 160, 8, 2);
    gameFrame.setTextColor(TFT_WHITE);
    snprintf(line, sizeof(line), "PLAYERS: %d OF %d", peerCount + 1, maxPlayers);
    gameFrame.drawCentreString(line, 160, 30, 2);
    char name[20];
    deviceName(name, sizeof(name));
    for (int i = 0; i < maxPlayers; ++i) {
      const int y = 56 + i * 24;
      gameFrame.fillRoundRect(60, y, 200, 20, 6, i <= peerCount ? rgb(0,73,109) : rgb(18,18,54));
      if (i == 0) snprintf(line, sizeof(line), "%s (YOU)", name);
      else if (i <= peerCount) snprintf(line, sizeof(line), "%s", peers[i - 1].name);
      else snprintf(line, sizeof(line), (now / 500) % 2 ? "WAITING..." : "WAITING");
      gameFrame.setTextColor(i <= peerCount ? TFT_WHITE : rgb(109,109,146));
      gameFrame.drawCentreString(line, 160, y + 3, 2);
    }
    gameFrame.setTextColor(rgb(182,182,219));
    gameFrame.drawCentreString("ON THE OTHER CONSOLES, TAP JOIN", 160, 158, 1);
    gameFrame.drawCentreString(peerCount ? "TAP START WHEN EVERYONE IS IN" : "START NEEDS AT LEAST 1 MORE CONSOLE", 160, 174, 1);
    if (peerCount) lobbyButton(startButton, "START", rgb(0,146,0));
    else {
      gameFrame.fillRoundRect(startButton.x, startButton.y, startButton.w, startButton.h, 8, rgb(36,36,73));
      gameFrame.setTextColor(rgb(109,109,146));
      gameFrame.drawCentreString("START", startButton.x + startButton.w / 2, startButton.y + 8, 2);
    }
    lobbyButton(groupCancel, "CANCEL", rgb(146,0,85));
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
  } else if (state == WAITING) {
    gameFrame.setTextColor(COLOR_GOLD);
    gameFrame.drawCentreString(title, 160, 20, 2);
    gameFrame.setTextColor(TFT_WHITE);
    snprintf(line, sizeof(line), "JOINED %s", peers[0].name);
    gameFrame.drawCentreString(line, 160, 70, 2);
    gameFrame.drawCentreString((now / 500) % 2 ? "WAITING FOR THE HOST..." : "WAITING FOR THE HOST", 160, 100, 4);
    gameFrame.setTextColor(rgb(182,182,219));
    gameFrame.drawCentreString("THE HOST TAPS START WHEN EVERYONE IS IN", 160, 140, 1);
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
      lobbyButton(foundButtons[i], joining && sameMac(found[i].mac, joinTarget) ? "JOINING..." : found[i].name, rgb(0,109,170));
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
  } else if (state == HOSTING && group()) {
    if (peerCount) items[n++] = &startButton;
    items[n++] = &groupCancel;
  } else if (state == HOSTING || state == WAITING) items[n++] = &cancelButton;
  else if (state == LOST) items[n++] = &okButton;
  return n;
}
const TouchButton *back() {
  if (state == CHOOSE) return &backButton;
  if (state == LOST) return &okButton;
  return state == HOSTING && group() ? &groupCancel : &cancelButton;
}
int navContext() { return (int)state; }

// Runs the lobby: JOINED once the game starts (isHost and playerIndex say
// which console this is), CANCELLED when the player backs out.
Event lobbyUpdate(uint32_t now, bool tapped, uint16_t x, uint16_t y) {
  poll(now);
  if (joinedEvent) { joinedEvent = false; GameAudio::play(GameAudio::Start); return JOINED; }
  if (state == LOST) {
    // The host left before the game started: back to HOST / JOIN.
    closeRadio();
    state = CHOOSE;
    peerCount = 0;
    strcpy(note, "THE HOST CLOSED THE GAME");
    GameAudio::play(GameAudio::Lose);
    return NO_EVENT;
  }
  if (!tapped) return NO_EVENT;
  if (state == CHOOSE) {
    if (backButton.contains(x, y)) { state = CLOSED; GameAudio::play(GameAudio::Click); return CANCELLED; }
    const bool host = hostButton.contains(x, y), join = joinButton.contains(x, y);
    if (!host && !join) return NO_EVENT;
    GameAudio::play(GameAudio::Click);
    if (!openRadio()) return NO_EVENT;
    isHost = host;
    if (host) seed = esp_random() | 1;
    state = host ? HOSTING : SEARCHING;
    foundCount = peerCount = 0; joining = false; lastBeacon = 0;
  } else if (state == HOSTING && group() && peerCount && startButton.contains(x, y)) {
    startGroup(now);
    GameAudio::play(GameAudio::Start);
    return JOINED;
  } else if (back()->contains(x, y)) {
    sayBye();
    closeRadio();
    state = CHOOSE;
    peerCount = 0;
    GameAudio::play(GameAudio::Click);
  } else if (state == SEARCHING) {
    for (int i = 0; i < foundCount; ++i)
      if (foundButtons[i].contains(x, y)) {
        joining = true; memcpy(joinTarget, found[i].mac, 6); lastJoin = 0;
        GameAudio::play(GameAudio::Click);
      }
  }
  return NO_EVENT;
}
} // namespace NetLink
