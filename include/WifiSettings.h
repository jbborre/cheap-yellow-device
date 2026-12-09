#pragma once
#include <WiFi.h>
#include <Preferences.h>

// Wi-Fi screen, opened from Settings: scan for networks, tap one, type its
// password on the on-screen keyboard and connect. The network is saved and
// joined again automatically at power-on. The radio stays off until a network
// is saved or this screen is opened, keeping its memory free for the games.
void drawSettings();

namespace WifiSettings {
using GameGfx::rgb;

enum Screen { LIST, KEYBOARD, CONNECTING };
Screen screen = LIST;

constexpr int maxNetworks = 5;
struct Network { char ssid[33]; int8_t rssi; bool locked; };
Network networks[maxNetworks];
int networkCount = 0;
bool scanning = false, radioOn = false, radioFailed = false, pending = false;
char savedSsid[33] = "", savedPass[65] = "";
char chosen[33] = "", password[65] = "";
bool shift = false, symbols = false;
uint32_t connectStart = 0, lastFrame = 0;
char note[48] = "";
uint16_t noteColor = TFT_WHITE;

const TouchButton backBtn = {8, 6, 60, 25};
const TouchButton scanBtn = {190, 6, 60, 25};
const TouchButton forgetBtn = {254, 6, 60, 25};
TouchButton networkButtons[maxNetworks];
TouchButton keys[4][10];
const TouchButton shiftKey = {6, 190, 44, 30};
const TouchButton symbolKey = {52, 190, 40, 30};
const TouchButton spaceKey = {94, 190, 90, 30};
const TouchButton deleteKey = {186, 190, 40, 30};
const TouchButton joinKey = {228, 190, 86, 30};
const char *const letterRows[4] = {"1234567890", "qwertyuiop", "asdfghjkl-", "zxcvbnm_.@"};
const char *const symbolRows[4] = {"!@#$%^&*()", "+=[]{}<>/\\", "~`|:;'\",?-", "_.,!?$&*+@"};

void layout() {
  for (int i = 0; i < maxNetworks; ++i) networkButtons[i] = {10, (int16_t)(62 + i * 30), 300, 27};
  for (int r = 0; r < 4; ++r)
    for (int c = 0; c < 10; ++c) keys[r][c] = {(int16_t)(6 + c * 31), (int16_t)(62 + r * 32), 29, 29};
}

void setNote(uint16_t color, const char *text) {
  strncpy(note, text, sizeof(note) - 1);
  note[sizeof(note) - 1] = 0;
  noteColor = color;
}

bool ensureRadio() {
  if (radioOn) return true;
  if (!WiFi.mode(WIFI_STA)) {
    radioFailed = true;
    setNote(COLOR_PINK, "WI-FI COULDN'T START (LOW MEMORY)");
    Serial.printf("Wi-Fi start failed, free heap %u\n", (unsigned)ESP.getFreeHeap());
    return false;
  }
  WiFi.setAutoReconnect(true);
  radioOn = true;
  return true;
}

void connect(const char *ssid, const char *pass, uint32_t now) {
  if (!ensureRadio()) return;
  strncpy(chosen, ssid, sizeof(chosen) - 1);
  strncpy(password, pass, sizeof(password) - 1);
  WiFi.disconnect();
  WiFi.begin(chosen, password);
  pending = true;
  connectStart = now;
  screen = CONNECTING;
}

// Join the saved network at power-on, if there is one.
void begin() {
  layout();
  Preferences prefs;
  if (prefs.begin("wifi", true)) {
    prefs.getString("ssid", savedSsid, sizeof(savedSsid));
    prefs.getString("pass", savedPass, sizeof(savedPass));
    prefs.end();
  }
  if (savedSsid[0] && ensureRadio()) WiFi.begin(savedSsid, savedPass);
}

void save() {
  strncpy(savedSsid, chosen, sizeof(savedSsid) - 1);
  strncpy(savedPass, password, sizeof(savedPass) - 1);
  Preferences prefs;
  if (prefs.begin("wifi", false)) {
    prefs.putString("ssid", savedSsid);
    prefs.putString("pass", savedPass);
    prefs.end();
  }
}

void forget() {
  Preferences prefs;
  if (prefs.begin("wifi", false)) { prefs.clear(); prefs.end(); }
  savedSsid[0] = savedPass[0] = 0;
  pending = false;
  if (radioOn) WiFi.disconnect(false, true);
  setNote(TFT_WHITE, "SAVED NETWORK FORGOTTEN");
}

void startScan() {
  if (!ensureRadio() || scanning) return;
  networkCount = 0;
  scanning = WiFi.scanNetworks(true) == WIFI_SCAN_RUNNING;
}

// Keeps the strongest few networks, one entry per name.
void collectScan() {
  const int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING) return;
  scanning = false;
  networkCount = 0;
  for (int i = 0; i < n; ++i) {
    const String ssid = WiFi.SSID(i);
    if (!ssid.length()) continue;
    bool duplicate = false;
    for (int k = 0; k < networkCount; ++k) if (ssid == networks[k].ssid) duplicate = true;
    if (duplicate) continue;
    Network net;
    strncpy(net.ssid, ssid.c_str(), sizeof(net.ssid) - 1);
    net.ssid[sizeof(net.ssid) - 1] = 0;
    net.rssi = WiFi.RSSI(i);
    net.locked = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
    int at = networkCount < maxNetworks ? networkCount++ : maxNetworks;
    if (at == maxNetworks) {
      if (net.rssi <= networks[maxNetworks - 1].rssi) continue;
      at = maxNetworks - 1;
    }
    while (at > 0 && networks[at - 1].rssi < net.rssi) { networks[at] = networks[at - 1]; --at; }
    networks[at] = net;
  }
  WiFi.scanDelete();
  if (n < 0) setNote(COLOR_PINK, "SCAN FAILED - TAP SCAN TO TRY AGAIN");
}

// Runs every loop so a connection finishes even after leaving the screen.
void tick(uint32_t now) {
  if (!pending) return;
  const wl_status_t status = WiFi.status();
  if (status == WL_CONNECTED) {
    pending = false;
    save();
    setNote(COLOR_MINT, "CONNECTED!");
    if (screen == CONNECTING) screen = LIST;
    GameAudio::play(GameAudio::Win);
  } else if (now - connectStart > 15000 || (status == WL_CONNECT_FAILED && now - connectStart > 2000)) {
    pending = false;
    WiFi.disconnect();
    setNote(COLOR_PINK, "COULDN'T CONNECT - CHECK THE PASSWORD");
    if (screen == CONNECTING) screen = LIST;
    GameAudio::play(GameAudio::Lose);
    // Go back to the saved network if this was a different one.
    if (savedSsid[0]) WiFi.begin(savedSsid, savedPass);
  }
}

void statusText(char *out, size_t size) {
  if (radioOn && WiFi.status() == WL_CONNECTED)
    snprintf(out, size, "ON: %s", WiFi.SSID().c_str());
  else if (pending) snprintf(out, size, "CONNECTING...");
  else if (savedSsid[0]) snprintf(out, size, "SAVED: %s", savedSsid);
  else snprintf(out, size, "NOT CONNECTED");
}

// ---- Drawing -------------------------------------------------------------------------
void drawSmallButton(const TouchButton &b, const char *label, uint16_t fill) {
  gameFrame.fillRoundRect(b.x, b.y, b.w, b.h, 7, fill);
  gameFrame.drawRoundRect(b.x, b.y, b.w, b.h, 7, TFT_WHITE);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawCentreString(label, b.x + b.w / 2, b.y + b.h / 2 - 7, 2);
}

void drawBars(int x, int y, int rssi) {
  const int level = rssi > -55 ? 4 : rssi > -67 ? 3 : rssi > -78 ? 2 : 1;
  for (int i = 0; i < 4; ++i)
    gameFrame.fillRect(x + i * 5, y + 12 - i * 4, 3, 4 + i * 4, i < level ? COLOR_MINT : rgb(73,73,109));
}

void drawLock(int x, int y) {
  gameFrame.drawRoundRect(x + 1, y, 7, 8, 3, rgb(255,219,0));
  gameFrame.fillRect(x, y + 5, 9, 7, rgb(255,219,0));
}

void drawList(uint32_t now) {
  drawBackButton(backBtn);
  gameFrame.setTextColor(COLOR_GOLD);
  gameFrame.drawCentreString("WI-FI", 129, 8, 4);
  drawSmallButton(scanBtn, "SCAN", rgb(0,109,170));
  drawSmallButton(forgetBtn, "FORGET", savedSsid[0] ? rgb(146,0,85) : rgb(73,73,85));
  char status[48];
  statusText(status, sizeof(status));
  const bool connected = radioOn && WiFi.status() == WL_CONNECTED;
  gameFrame.setTextColor(connected ? COLOR_MINT : TFT_WHITE);
  gameFrame.drawCentreString(status, 160, 38, 2);
  if (scanning) {
    gameFrame.setTextColor(TFT_WHITE);
    gameFrame.drawCentreString((now / 400) % 2 ? "LOOKING FOR NETWORKS..." : "LOOKING FOR NETWORKS", 160, 120, 2);
  } else if (!networkCount && !radioFailed) {
    gameFrame.setTextColor(rgb(182,182,219));
    gameFrame.drawCentreString("NO NETWORKS FOUND - TAP SCAN", 160, 120, 2);
  }
  for (int i = 0; i < networkCount; ++i) {
    const TouchButton &b = networkButtons[i];
    const bool current = connected && WiFi.SSID() == networks[i].ssid;
    gameFrame.fillRoundRect(b.x, b.y, b.w, b.h, 7, current ? rgb(0,73,36) : rgb(0,0,85));
    gameFrame.drawRoundRect(b.x, b.y, b.w, b.h, 7, current ? COLOR_MINT : rgb(73,109,170));
    gameFrame.setTextColor(TFT_WHITE);
    gameFrame.drawString(networks[i].ssid, b.x + 10, b.y + 6, 2);
    if (networks[i].locked) drawLock(b.x + b.w - 50, b.y + 7);
    drawBars(b.x + b.w - 28, b.y + 6, networks[i].rssi);
  }
  if (note[0]) {
    gameFrame.setTextColor(noteColor);
    gameFrame.drawCentreString(note, 160, 216, 2);
  }
}

void drawKeyboard(uint32_t now) {
  drawBackButton(backBtn);
  gameFrame.setTextColor(TFT_WHITE);
  char title[48];
  snprintf(title, sizeof(title), "PASSWORD FOR %s", chosen);
  gameFrame.drawString(title, 76, 11, 2);
  gameFrame.fillRoundRect(6, 34, 308, 24, 6, TFT_WHITE);
  gameFrame.setTextColor(TFT_BLACK);
  // Show the end of a long password so the newest letters stay visible.
  const char *shown = password;
  while (gameFrame.textWidth(shown, 2) > 290) ++shown;
  gameFrame.drawString(shown, 12, 38, 2);
  if ((now / 500) % 2) gameFrame.fillRect(13 + gameFrame.textWidth(shown, 2), 38, 2, 16, TFT_BLACK);
  const char *const *rows = symbols ? symbolRows : letterRows;
  for (int r = 0; r < 4; ++r)
    for (int c = 0; c < 10; ++c) {
      const TouchButton &k = keys[r][c];
      char label[2] = {rows[r][c], 0};
      if (shift && label[0] >= 'a' && label[0] <= 'z') label[0] -= 32;
      gameFrame.fillRoundRect(k.x, k.y, k.w, k.h, 5, rgb(36,36,109));
      gameFrame.drawRoundRect(k.x, k.y, k.w, k.h, 5, rgb(109,109,182));
      gameFrame.setTextColor(TFT_WHITE);
      gameFrame.drawCentreString(label, k.x + k.w / 2, k.y + 7, 2);
    }
  drawSmallButton(shiftKey, "SHIFT", shift ? rgb(219,109,0) : rgb(73,73,109));
  drawSmallButton(symbolKey, symbols ? "ABC" : "#+=", rgb(73,73,109));
  drawSmallButton(spaceKey, "SPACE", rgb(73,73,109));
  drawSmallButton(deleteKey, "DEL", rgb(146,0,85));
  drawSmallButton(joinKey, "CONNECT", rgb(0,146,0));
}

void render(uint32_t now = millis()) {
  lastFrame = now;
  gameFrame.fillSprite(COLOR_SKY);
  if (screen == KEYBOARD) drawKeyboard(now);
  else {
    drawList(now);
    if (screen == CONNECTING) {
      gameFrame.fillRoundRect(40, 90, 240, 60, 12, rgb(0,0,36));
      gameFrame.drawRoundRect(40, 90, 240, 60, 12, COLOR_GOLD);
      gameFrame.setTextColor(COLOR_GOLD);
      gameFrame.drawCentreString("CONNECTING TO", 160, 98, 2);
      gameFrame.setTextColor(TFT_WHITE);
      gameFrame.drawCentreString(chosen, 160, 118, 2);
      for (int i = 0; i < 3; ++i)
        gameFrame.fillCircle(150 + i * 10, 142, 2, (now / 250) % 3 == (uint32_t)i ? COLOR_GOLD : rgb(73,73,109));
    }
  }
  UiNavigation::draw();
  gameFrame.pushSprite(0, 0);
}

// ---- Input -----------------------------------------------------------------------------
int navItems(const TouchButton **items) {
  int n = 0;
  if (screen == LIST) {
    for (int i = 0; i < networkCount; ++i) items[n++] = &networkButtons[i];
    items[n++] = &scanBtn;
    items[n++] = &forgetBtn;
  } else if (screen == KEYBOARD) {
    for (int r = 0; r < 4; ++r) for (int c = 0; c < 10; ++c) items[n++] = &keys[r][c];
    items[n++] = &shiftKey; items[n++] = &symbolKey; items[n++] = &spaceKey;
    items[n++] = &deleteKey; items[n++] = &joinKey;
  }
  return n;
}

void open() {
  GameAudio::play(GameAudio::Click);
  gameState = WIFI_SETTINGS;
  screen = pending ? CONNECTING : LIST;
  note[0] = 0;
  startScan();
  render();
}

void type(char c) {
  const size_t len = strlen(password);
  if (len + 1 >= sizeof(password)) return;
  password[len] = c;
  password[len + 1] = 0;
  shift = false;
}

void update(uint32_t now, bool tapped, uint16_t x, uint16_t y) {
  if (scanning) collectScan();
  if (tapped) {
    if (screen == KEYBOARD) {
      if (backBtn.contains(x, y)) screen = LIST;
      else if (shiftKey.contains(x, y)) shift = !shift;
      else if (symbolKey.contains(x, y)) symbols = !symbols;
      else if (spaceKey.contains(x, y)) type(' ');
      else if (deleteKey.contains(x, y)) { const size_t len = strlen(password); if (len) password[len - 1] = 0; }
      else if (joinKey.contains(x, y)) { if (strlen(password) >= 8) connect(chosen, password, now); else setNote(COLOR_PINK, "PASSWORDS ARE AT LEAST 8 LETTERS"); }
      else
        for (int r = 0; r < 4; ++r)
          for (int c = 0; c < 10; ++c)
            if (keys[r][c].contains(x, y)) {
              char ch = (symbols ? symbolRows : letterRows)[r][c];
              if (shift && ch >= 'a' && ch <= 'z') ch -= 32;
              type(ch);
            }
      GameAudio::play(GameAudio::Click);
    } else if (backBtn.contains(x, y)) {
      if (screen == CONNECTING) screen = LIST;  // Keeps trying in the background.
      else { drawSettings(); return; }
    } else if (screen == LIST) {
      if (scanBtn.contains(x, y)) { note[0] = 0; startScan(); GameAudio::play(GameAudio::Click); }
      else if (forgetBtn.contains(x, y) && savedSsid[0]) { forget(); GameAudio::play(GameAudio::Click); }
      else
        for (int i = 0; i < networkCount; ++i)
          if (networkButtons[i].contains(x, y)) {
            GameAudio::play(GameAudio::Click);
            strncpy(chosen, networks[i].ssid, sizeof(chosen) - 1);
            note[0] = 0;
            if (!networks[i].locked) connect(chosen, "", now);
            else {
              // Start from the saved password when re-joining the same network.
              strcpy(password, strcmp(chosen, savedSsid) ? "" : savedPass);
              shift = symbols = false;
              screen = KEYBOARD;
            }
          }
    }
  }
  if (tapped || now - lastFrame >= 100) render(now);
}
} // namespace WifiSettings
