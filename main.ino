// Auggie's Games / Evie's Arcade - menus, settings and input for the ESP32
// Cheap Yellow Display. Each game lives in its own header under include/.
//
// One firmware, two owners: building with -DEVIE_HOME=1 (the evie-*
// environments in platformio.ini) gives Evie's pastel home screen and menus
// with her games first. Without it the console is Auggie's space-themed one.
// Every game is on both.
#ifndef EVIE_HOME
#define EVIE_HOME 0
#endif
#include <Arduino.h>
#include <esp_sleep.h>
#include <driver/gpio.h>
#include <FS.h>
#include <SPIFFS.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include "Free_Fonts.h"
#include "include/GameAudio.h"
#include "include/ExpanderButtons.h"
#include "include/BatteryStatus.h"
#include "include/GameDisplay.h"

TFT_eSPI tft;
GameDisplay::Frame gameFrame(&tft);
#include "include/GameGfx.h"

// LCDWIKI ST7796 boards share display SPI; the original CYD uses separate SPI.
constexpr uint8_t TOUCH_CS = 33;
constexpr uint8_t TOUCH_IRQ = 36;
#if !GAME_TOUCH_SHARED_SPI
constexpr uint8_t TOUCH_MOSI = 32;
constexpr uint8_t TOUCH_MISO = 39;
constexpr uint8_t TOUCH_SCLK = 25;
#endif
// Bump this when a fresh saved touch calibration is needed on the device.
constexpr uint32_t CALIBRATION_MAGIC = 0x41554736; // "AUG6": includes physical panel dimensions
constexpr int16_t CALIBRATION_INSET = 18;

#if !GAME_TOUCH_SHARED_SPI
SPIClass touchSPI(VSPI);
#endif
XPT2046_Touchscreen touch(TOUCH_CS, TOUCH_IRQ);

const uint16_t COLOR_SKY = 0x0015;
const uint16_t COLOR_PURPLE = 0xA8FF;
const uint16_t COLOR_PINK = 0xF9B5;
const uint16_t COLOR_GOLD = 0xFEA0;
const uint16_t COLOR_MINT = 0x5FFC;
struct TouchCalibration {
  uint32_t magic;
  uint16_t topLeftX;
  uint16_t topLeftY;
  uint16_t bottomRightX;
  uint16_t bottomRightY;
  uint16_t panelWidth;
  uint16_t panelHeight;
} touchCalibration;

struct TouchButton {
  int16_t x, y, w, h;

  bool contains(uint16_t tx, uint16_t ty) const {
    return tx >= x && tx < x + w && ty >= y && ty < y + h;
  }
} chooseGameButton, backButton, pageButton, gameCards[5];

#include "include/UiNavigation.h"

enum GameState { HOME_MENU, GAME_LIST, SAUCER_PLAYING, SAUCER_RESULTS, YODA_PLAYING, CITY_DRIVING, ZOMBIE_CRASH, BLACK_KNIGHT, SETTINGS, ROAD_TRIP, CHESS, CHEESE_CHASE, LANTERN_HOLLOW, TANK_TUMBLE,
                 SQUISHY_MAKER, MEMORY_MATCH, NOVA_STRIKE, TICK_TOCK, MAKE_24, BEAT_THE_BEAT, MUD_STOMPERS, HUNGRY_GAMES };
GameState gameState = HOME_MENU;
bool touchWasDown = false;
const TouchButton settingsButton={5,5,36,30};
const TouchButton settingsBackButton={8,6,60,25};
const TouchButton soundToggleButton={55,40,210,40};
const TouchButton volumeDownButton={45,102,62,40};
const TouchButton volumeUpButton={213,102,62,40};
const TouchButton brightDownButton={45,166,62,40};
const TouchButton brightUpButton={213,166,62,40};

// Screen brightness, 10-100%, drives the backlight with PWM.
uint8_t brightnessPercent=100;
void applyBrightness(uint8_t percent) {
  const uint32_t duty=(uint32_t)percent*255/100;
  ledcWrite(TFT_BL, TFT_BACKLIGHT_ON==HIGH ? duty : 255-duty);
}
void setBrightness(int percent) {
  brightnessPercent=constrain(percent,10,100);
  applyBrightness(brightnessPercent);
}

void drawCentered(const char *text, int16_t y, uint8_t font, uint16_t color) {
  gameFrame.setTextFont(font);
  gameFrame.setTextColor(color, COLOR_SKY);
  gameFrame.drawCentreString(text, gameFrame.width() / 2, y, font);
}

void drawFreeCentered(const char *text, int16_t y, uint16_t color) {
  gameFrame.setTextColor(color);
  gameFrame.drawString(text, (gameFrame.width() - gameFrame.textWidth(text)) / 2, y);
}

void drawMenuButton(const TouchButton &button, const char *label, uint16_t fill) {
  gameFrame.fillRoundRect(button.x + 3, button.y + 4, button.w, button.h, 12, TFT_BLACK);
  gameFrame.fillRoundRect(button.x, button.y, button.w, button.h, 12, COLOR_PINK);
  gameFrame.fillRoundRect(button.x + 3, button.y + 3, button.w - 6, button.h - 6, 9, fill);
  gameFrame.setTextColor(TFT_WHITE, fill);
  gameFrame.setTextFont(4);
  gameFrame.drawCentreString(label, button.x + button.w / 2, button.y + 10, 4);
}

void drawBackButton(const TouchButton &button, uint8_t font = 2) {
  gameFrame.fillRoundRect(button.x, button.y, button.w, button.h, 8, COLOR_PURPLE);
  gameFrame.drawRoundRect(button.x, button.y, button.w, button.h, 8, TFT_WHITE);
  gameFrame.setTextFont(font);
  gameFrame.setTextColor(TFT_WHITE, COLOR_PURPLE);
  gameFrame.drawCentreString("BACK", button.x + button.w / 2,
                       button.y + (font == 4 ? 12 : 7), font);
}

void drawBatteryBadge() {
  using GameGfx::rgb;
  const bool low=BatteryStatus::percentage>=0 && BatteryStatus::percentage<=20;
#if EVIE_HOME
  const uint16_t fill=TFT_WHITE, border=low ? rgb(255,0,85) : rgb(219,73,182), ink=rgb(182,36,146);
  const uint16_t level=low ? rgb(255,0,85) : rgb(73,219,146), text=ink;
#else
  const uint16_t fill=rgb(0,0,85), border=low ? COLOR_PINK : rgb(73,109,170), ink=TFT_WHITE;
  const uint16_t level=low ? COLOR_PINK : COLOR_MINT, text=low ? COLOR_PINK : TFT_WHITE;
#endif
  gameFrame.fillRoundRect(244,7,70,20,10,fill);
  gameFrame.drawRoundRect(244,7,70,20,10,border);
  // Battery icon with a fill proportional to the charge.
  gameFrame.drawRect(251,12,16,10,ink);
  gameFrame.fillRect(267,15,2,4,ink);
  if (BatteryStatus::percentage>0)
    gameFrame.fillRect(253,14,max(1,12*BatteryStatus::percentage/100),6,level);
  gameFrame.setTextColor(text);
  char label[8];
  if (BatteryStatus::percentage<0) snprintf(label,sizeof(label),"--%%");
  else snprintf(label,sizeof(label),"%d%%",BatteryStatus::percentage);
  gameFrame.drawRightString(label,308,10,2);
}

uint32_t lastMenuFrame = 0;

// Solid color bands instead of a dithered gradient: RGB332 dithering reads as
// a grainy texture on large areas, while bands stay clean.
void bands(int x, int y, int w, int h, uint16_t top, uint16_t bottom, int steps) {
  for (int i=0;i<steps;++i) {
    const int y0=y+h*i/steps, y1=y+h*(i+1)/steps;
    gameFrame.fillRect(x,y0,w,y1-y0,GameGfx::mix565(top,bottom,i,steps-1));
  }
}

void drawTitle(const char *text, int16_t y, uint16_t color, uint16_t outline, uint16_t shadow = TFT_BLACK) {
  // A thick outline plus a drop shadow keeps the title readable over the sky.
  drawFreeCentered(text, y + 4, shadow);
  for (int dx=-2; dx<=2; dx+=2)
    for (int dy=-2; dy<=2; dy+=2)
      if (dx || dy) {
        gameFrame.setTextColor(outline);
        gameFrame.drawString(text, (gameFrame.width()-gameFrame.textWidth(text))/2+dx, y+dy);
      }
  drawFreeCentered(text, y, color);
}

// Text on a solid pill so it stays legible over the scenery.
void drawLabelPill(const char *text, int16_t y, uint16_t color, uint16_t border,
                   uint16_t fill = GameGfx::rgb(0,0,36)) {
  const int w=gameFrame.textWidth(text,2)+28;
  const int x=(gameFrame.width()-w)/2;
  gameFrame.fillRoundRect(x,y,w,22,11,fill);
  gameFrame.drawRoundRect(x,y,w,22,11,border);
  gameFrame.setTextColor(color);
  gameFrame.drawCentreString(text,160,y+3,2);
  gameFrame.drawCentreString(text,161,y+3,2); // Double strike for bolder text.
}

void drawSpaceBackdrop(uint32_t now) {
  using GameGfx::rgb;
  bands(0,0,320,240,rgb(0,0,36),rgb(73,36,170),12);
  // Twinkling stars: each pulses on its own phase.
  for (int i=0;i<34;++i) {
    const int x=(i*97+31)%320, y=(i*53+11)%170;
    const int phase=(now/120+i*7)%24;
    const uint16_t c=i%5==0 ? COLOR_MINT : i%7==0 ? COLOR_GOLD : TFT_WHITE;
    if (phase<2) {
      gameFrame.drawFastHLine(x-3,y,7,c);
      gameFrame.drawFastVLine(x,y-3,7,c);
    } else if (phase<20) gameFrame.drawPixel(x,y,c);
  }
}

void drawMoonSurface() {
  using GameGfx::rgb;
  gameFrame.fillEllipse(160,268,250,96,rgb(109,109,170));
  gameFrame.fillEllipse(160,272,250,96,rgb(73,73,85));
  const int craters[][3]={{40,214,10},{112,196,7},{230,200,9},{296,222,8},{176,226,6}};
  for (const auto &c:craters) {
    gameFrame.fillEllipse(c[0],c[1],c[2],c[2]/3+1,rgb(36,36,85));
    gameFrame.drawFastHLine(c[0]-c[2]+2,c[1]+c[2]/3+1,c[2]*2-4,rgb(109,109,170));
  }
}

// ---- Evie's pastel scenery (also used by Memory Match) ----
void drawHeartShape(int x, int y, int r, uint16_t c) {
  gameFrame.fillCircle(x-r,y,r,c);
  gameFrame.fillCircle(x+r,y,r,c);
  gameFrame.fillTriangle(x-2*r,y+1,x+2*r,y+1,x,y+2*r+2,c);
}

void drawCloud(int x, int y, int s) {
  using GameGfx::rgb;
  gameFrame.fillEllipse(x,y+s/3,s*2,s/2+2,rgb(255,219,255));
  gameFrame.fillCircle(x-s,y+s/4,s*2/3,TFT_WHITE);
  gameFrame.fillCircle(x,y,s,TFT_WHITE);
  gameFrame.fillCircle(x+s,y+s/5,s*3/4,TFT_WHITE);
}

// Pastel sky with drifting clouds, floating hearts and twinkling sparkles.
void drawPastelBackdrop(uint32_t now) {
  using GameGfx::rgb;
  bands(0,0,320,240,rgb(255,182,219),rgb(219,182,255),12);
  for (int i=0;i<3;++i) {
    const int x=((i*130+(int)(now/90))%440+440)%440-60;
    drawCloud(x,48+i*38,10+i*2);
  }
  for (int i=0;i<8;++i) {
    const int x=(i*67+23)%320;
    const int y=200-(int)((now/40+i*37)%200);
    drawHeartShape(x,y,2+i%2,i%3 ? rgb(255,146,219) : rgb(255,255,255));
  }
  for (int i=0;i<18;++i) {
    const int x=(i*97+31)%320, y=(i*53+11)%170;
    const int phase=(now/120+i*7)%24;
    const uint16_t c=i%3==0 ? rgb(255,219,85) : TFT_WHITE;
    if (phase<3) {
      gameFrame.drawFastHLine(x-3,y,7,c);
      gameFrame.drawFastVLine(x,y-3,7,c);
    } else if (phase<18) gameFrame.drawPixel(x,y,c);
  }
}

// Rolling candy hills along the bottom.
void drawCandyHills() {
  using GameGfx::rgb;
  gameFrame.fillEllipse(70,262,150,70,rgb(255,146,219));
  gameFrame.fillEllipse(260,268,150,72,rgb(219,146,255));
  gameFrame.fillEllipse(160,280,220,62,rgb(255,182,219));
  for (int i=0;i<6;++i) {
    const int x=20+i*56, y=226+(i%2)*6;
    gameFrame.fillCircle(x,y,4,TFT_WHITE);
    gameFrame.fillCircle(x,y,2,i%2 ? rgb(255,73,146) : rgb(255,219,85));
  }
}

#if EVIE_HOME
// Evie's home: a rainbow behind the title and a bobbing heart balloon.
void drawHomeScene(uint32_t now) {
  using GameGfx::rgb;
  drawPastelBackdrop(now);
  const uint16_t rainbow[6]={rgb(255,109,109),rgb(255,182,85),rgb(255,255,109),
                             rgb(146,255,146),rgb(109,182,255),rgb(219,146,255)};
  for (int i=0;i<6;++i) gameFrame.fillCircle(160,150,128-i*7,rainbow[i]);
  gameFrame.fillCircle(160,150,85,rgb(255,219,255));
  bands(0,150,320,90,rgb(255,219,255),rgb(219,182,255),6);
  drawCloud(36,142,14);
  drawCloud(286,138,14);
  const int by=70+(int)(5*sinf(now/400.0f));
  gameFrame.drawLine(276,by+14,270,by+46,rgb(182,73,182));
  drawHeartShape(276,by,8,rgb(255,73,146));
  gameFrame.fillCircle(270,by-3,2,TFT_WHITE);
  drawCandyHills();
}
#else
// Auggie's home: a ringed planet, a hovering saucer and the moon.
void drawHomeScene(uint32_t now) {
  using GameGfx::rgb;
  drawSpaceBackdrop(now);
  // Ringed planet: back of the ring, planet with a solid lit crescent, front of the ring.
  gameFrame.drawEllipse(52,150,46,10,rgb(255,182,85));
  gameFrame.drawEllipse(52,150,48,11,rgb(255,219,85));
  gameFrame.fillCircle(52,150,26,rgb(182,36,85));
  gameFrame.fillCircle(47,145,22,rgb(219,73,85));
  gameFrame.fillCircle(43,140,9,rgb(255,146,85));
  gameFrame.fillRect(30,148,40,3,rgb(146,36,85));
  for (int dx=-48;dx<=48;++dx) {
    gameFrame.drawPixel(52+dx,150+(int)(11*sqrtf(1.0f-(float)(dx*dx)/(48*48))),rgb(255,219,85));
    if (abs(dx)<=46) gameFrame.drawPixel(52+dx,150+(int)(10*sqrtf(1.0f-(float)(dx*dx)/(46*46))),rgb(255,182,85));
  }
  // Hovering saucer with a scrolling striped tractor beam.
  const int sx=262, sy=60+(int)(4*sinf(now/350.0f));
  for (int y=sy+8;y<180;++y) {
    if ((y+now/60)%4>1) continue;
    const int half=6+(y-sy)/4;
    gameFrame.drawFastHLine(sx-half,y,half*2,rgb(146,255,170));
  }
  gameFrame.fillEllipse(sx,sy-6,11,9,rgb(146,219,255));
  gameFrame.fillCircle(sx-4,sy-9,3,TFT_WHITE);
  gameFrame.fillEllipse(sx,sy+2,30,8,rgb(182,182,170));
  gameFrame.fillEllipse(sx,sy+5,24,4,rgb(109,109,85));
  for (int i=0;i<5;++i)
    gameFrame.fillCircle(sx-18+i*9,sy+2,2,(i+now/180)%5==0 ? COLOR_GOLD : rgb(255,73,85));
  drawMoonSurface();
}
#endif

void drawHomeMenu(uint32_t now) {
  using GameGfx::rgb;
  gameState = HOME_MENU;
  lastMenuFrame = now;
  drawHomeScene(now);

  const TouchButton &b=chooseGameButton;
#if EVIE_HOME
  const uint16_t gearFill=rgb(255,73,182), gearEdge=TFT_WHITE;
  gameFrame.setFreeFont(FSSBO18);
  drawTitle("EVIE'S", 54, TFT_WHITE, rgb(255,73,182), rgb(182,73,182));
  gameFrame.setFreeFont(FSSBO24);
  drawTitle("ARCADE", 98, rgb(255,255,109), rgb(182,73,255), rgb(182,73,182));
  gameFrame.setFreeFont(NULL);
  drawLabelPill("READY TO PLAY?",150,(now/600)%2 ? rgb(219,36,146) : rgb(146,73,219),rgb(255,73,182),TFT_WHITE);
  gameFrame.fillRoundRect(b.x+2,b.y+5,b.w,b.h,20,rgb(182,73,182));
  gameFrame.fillRoundRect(b.x,b.y,b.w,b.h,20,TFT_WHITE);
  gameFrame.fillRoundRect(b.x+3,b.y+3,b.w-6,b.h-6,17,rgb(255,73,182));
  gameFrame.fillRoundRect(b.x+3,b.y+3,b.w-6,(b.h-6)/2,17,rgb(255,146,219));
  gameFrame.fillRect(b.x+3,b.y+3+(b.h-6)/2-10,b.w-6,10,rgb(255,146,219));
  gameFrame.drawFastHLine(b.x+20,b.y+6,b.w-40,TFT_WHITE);
  drawHeartShape(b.x+18,b.y+b.h/2-2,4,TFT_WHITE);
  drawHeartShape(b.x+b.w-18,b.y+b.h/2-2,4,TFT_WHITE);
  gameFrame.setTextColor(rgb(182,36,146));
#else
  const uint16_t gearFill=rgb(0,0,85), gearEdge=rgb(73,109,170);
  gameFrame.setFreeFont(FSSBO18);
  drawTitle("AUGGIE'S", 54, COLOR_PINK, rgb(73,0,85));
  gameFrame.setFreeFont(FSSBO24);
  drawTitle("GAMES", 98, COLOR_GOLD, rgb(146,36,0));
  gameFrame.setFreeFont(NULL);
  drawLabelPill("READY TO PLAY?",148,(now/600)%2 ? TFT_WHITE : COLOR_MINT,COLOR_MINT);
  gameFrame.fillRoundRect(b.x+2,b.y+5,b.w,b.h,14,TFT_BLACK);
  gameFrame.fillRoundRect(b.x,b.y,b.w,b.h,14,COLOR_PINK);
  gameFrame.fillRoundRect(b.x+3,b.y+3,b.w-6,b.h-6,11,rgb(109,0,170));
  gameFrame.fillRoundRect(b.x+3,b.y+3,b.w-6,(b.h-6)/2,11,rgb(146,36,255));
  gameFrame.fillRect(b.x+3,b.y+3+(b.h-6)/2-8,b.w-6,8,rgb(146,36,255));
  gameFrame.drawFastHLine(b.x+14,b.y+6,b.w-28,rgb(219,146,255));
  gameFrame.setTextColor(TFT_BLACK);
#endif
  gameFrame.drawCentreString("CHOOSE GAME",b.x+b.w/2+1,b.y+14,4);
  gameFrame.setTextColor(TFT_WHITE);
  gameFrame.drawCentreString("CHOOSE GAME",b.x+b.w/2,b.y+12,4);

  const TouchButton &g=settingsButton;
  gameFrame.fillRoundRect(g.x,g.y,g.w,g.h,9,gearFill);
  gameFrame.drawRoundRect(g.x,g.y,g.w,g.h,9,gearEdge);
  const float spin=now/1500.0f;
  for (int i=0;i<8;++i) {
    float angle=i*PI/4+spin;
    gameFrame.drawWideLine(23+cosf(angle)*8,20+sinf(angle)*8,
                           23+cosf(angle)*12,20+sinf(angle)*12,4,TFT_WHITE);
  }
  gameFrame.fillCircle(23,20,9,TFT_WHITE);
  gameFrame.fillCircle(23,20,4,gearFill);
  drawBatteryBadge();
  UiNavigation::draw();
  gameFrame.pushSprite(0,0);
}

void drawHomeMenu() {
  GameAudio::stop();
  drawHomeMenu(millis());
}

// Small hand-drawn icon for each game card, centered on (x, y).
void drawGameIcon(int game, int x, int y, uint32_t now) {
  using GameGfx::rgb;
  if (game==16) {
    // The golden cornucopia with a bow and arrow over it.
    gameFrame.fillTriangle(x-12,y+2,x+6,y-6,x+6,y+10,rgb(219,164,36));
    gameFrame.fillCircle(x+6,y+2,8,rgb(255,200,73));
    gameFrame.fillCircle(x+7,y+2,5,rgb(109,54,0));
    gameFrame.fillCircle(x-12,y+2,2,rgb(219,164,36));
    gameFrame.fillCircle(x+9,y+4,2,rgb(219,36,36));
    gameFrame.fillCircle(x+5,y+5,2,rgb(73,182,36));
    gameFrame.drawLine(x-12,y-12,x+12,y-12,rgb(230,230,230));
    for (int i=-1;i<=1;++i) gameFrame.drawLine(x+12,y-12,x+8,y-12+i*3,rgb(230,230,230));
    gameFrame.drawLine(x-12,y-14,x-8,y-12,rgb(219,36,36));
    gameFrame.drawLine(x-12,y-10,x-8,y-12,rgb(219,36,36));
    return;
  }
  if (game==15) {
    // A monster truck from the side: a red body on two huge wheels.
    gameFrame.fillRoundRect(x-11,y-8,22,8,2,rgb(219,0,0));
    gameFrame.fillRect(x-3,y-13,9,6,rgb(219,0,0));
    gameFrame.fillRect(x-1,y-12,5,4,rgb(146,219,255));
    for (int side=-1;side<=1;side+=2) {
      gameFrame.fillCircle(x+side*7,y+5,6,rgb(36,36,36));
      gameFrame.fillCircle(x+side*7,y+5,2,rgb(182,182,182));
    }
  } else if (game==14) {
    // The console's four buttons under a falling note.
    const uint16_t caps[4]={rgb(0,219,73),rgb(255,219,0),rgb(255,36,36),rgb(73,73,73)};
    for (int i=0;i<4;++i) gameFrame.fillCircle(x-12+i*8,y+7,3,caps[i]);
    gameFrame.fillCircle(x-4,y-6,4,rgb(255,219,0));
    gameFrame.drawFastVLine(x+6,y-11,10,TFT_WHITE);
    gameFrame.fillCircle(x+4,y-2,2,TFT_WHITE);
  } else if (game==13) {
    // A card with 24 on it.
    gameFrame.fillRoundRect(x-9,y-12,19,24,3,TFT_WHITE);
    gameFrame.drawRoundRect(x-9,y-12,19,24,3,rgb(0,182,255));
    gameFrame.setTextColor(rgb(219,36,73));
    gameFrame.drawCentreString("24",x+1,y-7,2);
  } else if (game==12) {
    // A ticking stopwatch with a speech bubble.
    gameFrame.fillCircle(x-3,y+2,9,rgb(255,219,0));
    gameFrame.fillCircle(x-3,y+2,7,TFT_WHITE);
    gameFrame.fillRect(x-5,y-10,5,3,rgb(255,219,0));
    gameFrame.drawLine(x-3,y+2,x-3,y-3,TFT_BLACK);
    gameFrame.drawLine(x-3,y+2,x+1,y+4,TFT_BLACK);
    gameFrame.fillRoundRect(x+4,y-11,11,8,3,rgb(255,109,182));
    gameFrame.fillTriangle(x+6,y-4,x+9,y-4,x+5,y-1,rgb(255,109,182));
  } else if (game==11) {
    // A fighter firing its laser up the tile.
    gameFrame.fillRect(x-1,y-12,3,8,rgb(219,109,255));
    gameFrame.drawFastVLine(x,y-12,8,TFT_WHITE);
    gameFrame.fillTriangle(x,y-5,x-4,y+6,x+4,y+6,rgb(219,219,255));
    gameFrame.fillTriangle(x-3,y+1,x-11,y+7,x-3,y+7,rgb(0,109,255));
    gameFrame.fillTriangle(x+3,y+1,x+11,y+7,x+3,y+7,rgb(0,109,255));
    gameFrame.fillCircle(x,y,1,rgb(0,219,255));
    gameFrame.fillRect(x-2,y+7,4,3,rgb(255,146,0));
  } else if (game==9) {
    // Little pink squishy with a happy face.
    gameFrame.fillEllipse(x,y+2,13,9,rgb(255,182,219));
    gameFrame.fillCircle(x-4,y+1,2,rgb(36,0,36));
    gameFrame.fillCircle(x+4,y+1,2,rgb(36,0,36));
    gameFrame.fillEllipse(x,y+6,2,1,rgb(182,0,73));
    gameFrame.fillCircle(x+8,y-6,1,TFT_WHITE);
  } else if (game==10) {
    // A face-down card with a heart overlapping a face-up one.
    gameFrame.fillRoundRect(x-3,y-11,14,20,3,TFT_WHITE);
    gameFrame.fillCircle(x+4,y-1,4,rgb(255,182,85));
    gameFrame.fillRoundRect(x-12,y-8,14,20,3,rgb(255,73,146));
    gameFrame.drawRoundRect(x-12,y-8,14,20,3,TFT_WHITE);
    drawHeartShape(x-5,y,2,TFT_WHITE);
  } else if (game==0) {
    gameFrame.fillEllipse(x,y-3,6,5,rgb(146,219,255));
    gameFrame.fillEllipse(x,y+2,13,4,rgb(182,182,170));
    for (int i=0;i<3;++i) gameFrame.drawPixel(x-6+i*6,y+2,(i+now/200)%3 ? rgb(255,73,85) : COLOR_GOLD);
  } else if (game==1) {
    const uint16_t green=rgb(146,182,85);
    gameFrame.fillTriangle(x-6,y-3,x-15,y-5,x-6,y+3,green);
    gameFrame.fillTriangle(x+6,y-3,x+15,y-5,x+6,y+3,green);
    gameFrame.fillCircle(x,y,8,green);
    gameFrame.fillCircle(x-3,y,2,TFT_BLACK);
    gameFrame.fillCircle(x+3,y,2,TFT_BLACK);
    gameFrame.fillRect(x-6,y+8,12,4,rgb(182,146,85));
  } else if (game==2) {
    gameFrame.fillRoundRect(x-12,y-2,24,9,3,rgb(255,73,0));
    gameFrame.fillRoundRect(x-7,y-8,14,8,3,rgb(255,73,0));
    gameFrame.fillRect(x-5,y-6,10,4,rgb(146,219,255));
    gameFrame.fillCircle(x-7,y+7,3,TFT_BLACK);
    gameFrame.fillCircle(x+7,y+7,3,TFT_BLACK);
  } else if (game==5) {
    // A white pawn facing a black one.
    for (int side=0;side<2;++side) {
      const int px=x-6+side*12;
      const uint16_t fill=side ? rgb(36,36,36) : TFT_WHITE, edge=side ? TFT_WHITE : TFT_BLACK;
      for (int grow=1;grow>=0;--grow) {
        const uint16_t c=grow ? edge : fill;
        gameFrame.fillCircle(px,y-4,3+grow,c);
        gameFrame.fillTriangle(px,y-3-grow,px-5-grow,y+6+grow,px+5+grow,y+6+grow,c);
        gameFrame.fillRect(px-6-grow,y+6-grow,13+grow*2,3+grow*2,c);
      }
    }
  } else if (game==8) {
    // A little tank on a hill firing a shell.
    gameFrame.fillCircle(x-2,y+14,14,rgb(73,146,36));
    gameFrame.drawWideLine(x-3,y-1,x+6,y-7,2,rgb(182,182,170));
    gameFrame.fillCircle(x-3,y,3,rgb(219,36,0));
    gameFrame.fillRoundRect(x-10,y,15,4,1,rgb(219,36,0));
    gameFrame.fillRoundRect(x-11,y+3,17,3,1,rgb(36,36,36));
    gameFrame.fillCircle(x+11,y-9,2,rgb(255,219,0));
  } else if (game==7) {
    // A lantern glowing in the dark.
    GameGfx::glow(x,y+1,12,rgb(255,182,0));
    gameFrame.fillRect(x-1,y-10,3,3,rgb(73,73,85));
    gameFrame.fillRoundRect(x-5,y-7,11,3,1,rgb(73,73,85));
    gameFrame.fillRoundRect(x-4,y-4,9,11,2,rgb(255,219,0));
    gameFrame.fillCircle(x,y+1,2,TFT_WHITE);
    gameFrame.drawRect(x-4,y-4,9,11,rgb(73,73,85));
    gameFrame.fillRoundRect(x-5,y+7,11,3,1,rgb(73,73,85));
  } else if (game==6) {
    // A mouse sneaking up on a cheese wedge.
    gameFrame.fillTriangle(x+1,y+5,x+13,y+5,x+13,y-4,rgb(255,219,0));
    gameFrame.fillCircle(x+9,y+2,1,rgb(219,146,0));
    gameFrame.drawLine(x-8,y+4,x-13,y,rgb(255,146,170));
    gameFrame.fillEllipse(x-4,y+3,6,4,rgb(182,182,170));
    gameFrame.fillCircle(x-2,y-2,2,rgb(255,182,170));
    gameFrame.drawPixel(x-1,y+2,TFT_BLACK);
  } else if (game==4) {
    // A road running to the horizon with a checkered flag.
    gameFrame.fillTriangle(x-14,y+10,x+14,y+10,x,y-8,rgb(109,109,109));
    gameFrame.drawFastVLine(x,y+1,4,TFT_WHITE);
    gameFrame.drawFastVLine(x,y-4,2,TFT_WHITE);
    gameFrame.drawFastVLine(x+9,y-11,14,TFT_WHITE);
    for (int i=0;i<3;++i) for (int k=0;k<2;++k)
      gameFrame.fillRect(x+10+i*2,y-11+k*2,2,2,(i+k)%2 ? TFT_BLACK : TFT_WHITE);
  } else {
    const uint16_t skin=rgb(109,182,85);
    gameFrame.fillRoundRect(x-8,y-10,16,18,5,skin);
    gameFrame.fillRect(x-5,y-4,4,3,rgb(255,36,0));
    gameFrame.fillRect(x+1,y-4,4,3,rgb(255,36,0));
    gameFrame.drawFastHLine(x-4,y+3,8,TFT_BLACK);
    for (int i=-3;i<=3;i+=3) gameFrame.drawFastVLine(x+i,y+2,3,TFT_BLACK);
    gameFrame.fillRect(x-8,y-11,16,3,rgb(73,36,0));
  }
}

void drawGameCard(const TouchButton &b, int game, const char *label, uint16_t accent, uint32_t now) {
  using GameGfx::rgb;
#if EVIE_HOME
  const uint16_t shadow=rgb(182,73,182), inside=TFT_WHITE, ink=rgb(146,36,146);
#else
  const uint16_t shadow=TFT_BLACK, inside=rgb(0,0,85), ink=TFT_WHITE;
#endif
  gameFrame.fillRoundRect(b.x+2,b.y+3,b.w,b.h,10,shadow);
  gameFrame.fillRoundRect(b.x,b.y,b.w,b.h,10,accent);
  gameFrame.fillRoundRect(b.x+2,b.y+2,b.w-4,b.h-4,8,inside);
  // Icon tile on the left in the game's accent color.
  gameFrame.fillRoundRect(b.x+4,b.y+4,b.h-8+10,b.h-8,6,GameGfx::darker(accent));
  drawGameIcon(game,b.x+4+(b.h+2)/2,b.y+b.h/2,now);
  // Fall back to the small font if a long name would reach the chevron.
  const int textX=b.x+b.h+18, font=gameFrame.textWidth(label,4)<=b.x+b.w-24-textX ? 4 : 2;
  gameFrame.setTextColor(ink);
  gameFrame.drawString(label,textX,b.y+(b.h-(font==4 ? 18 : 14))/2,font);
  // Chevron that nudges right in time with the stars.
  const int cx=b.x+b.w-16+((now/300)%2);
  gameFrame.fillTriangle(cx,b.y+b.h/2-6,cx+7,b.y+b.h/2,cx,b.y+b.h/2+6,accent);
}

// Five cards fit on a page; more games spill onto further pages. The icon
// number also picks which game a card starts (see launchGame).
struct GameEntry { uint8_t icon; const char *label; uint16_t accent; };
const GameEntry gameEntries[] = {
#if EVIE_HOME
  {9,"SQUISHY MAKER",GameGfx::rgb(255,73,182)},
  {10,"MEMORY MATCH",GameGfx::rgb(255,109,146)},
#endif
  {0,"SPACE SAUCER",COLOR_PURPLE},
  {1,"BABY YODA",GameGfx::rgb(73,182,85)},
  {2,"CITY DRIVE",GameGfx::rgb(255,146,0)},
  {4,"ROAD TRIP RALLY",GameGfx::rgb(0,182,255)},
  {3,"ZOMBIE CRASH",GameGfx::rgb(219,36,0)},
  {5,"CHESS",GameGfx::rgb(0,219,170)},
  {6,"CHEESE CHASE",GameGfx::rgb(255,182,0)},
  {7,"LANTERN HOLLOW",GameGfx::rgb(146,73,255)},
  {8,"TANK TUMBLE",GameGfx::rgb(73,182,36)},
  {11,"NOVA STRIKE",GameGfx::rgb(73,109,255)},
  {12,"TICK TOCK TALK",GameGfx::rgb(255,182,0)},
  {13,"MAKE 24",GameGfx::rgb(0,182,255)},
  {14,"BEAT THE BEAT",GameGfx::rgb(255,0,182)},
  {15,"MUD STOMPERS",GameGfx::rgb(182,109,36)},
  {16,"HUNGRY GAMES",GameGfx::rgb(255,146,36)},
#if !EVIE_HOME
  {9,"SQUISHY MAKER",GameGfx::rgb(255,73,182)},
  {10,"MEMORY MATCH",GameGfx::rgb(255,109,146)},
#endif
};
constexpr int gameCount=sizeof(gameEntries)/sizeof(gameEntries[0]);
constexpr int gamesPerPage=5;
constexpr int gamePages=(gameCount+gamesPerPage-1)/gamesPerPage;
int gameListPage=0;
int gamesOnPage() { return min(gamesPerPage,gameCount-gameListPage*gamesPerPage); }

// NEXT steps forward; on the last page the button reads PREV and wraps back.
void drawPageButton(const TouchButton &b) {
  const bool last=gameListPage==gamePages-1;
  gameFrame.fillRoundRect(b.x,b.y,b.w,b.h,8,COLOR_PURPLE);
  gameFrame.drawRoundRect(b.x,b.y,b.w,b.h,8,TFT_WHITE);
  gameFrame.setTextColor(TFT_WHITE,COLOR_PURPLE);
  gameFrame.drawCentreString(last ? "< PREV" : "NEXT >",b.x+b.w/2,b.y+5,2);
}

void drawGameList(uint32_t now) {
  using GameGfx::rgb;
  gameState = GAME_LIST;
  lastMenuFrame = now;
  backButton = {8, 6, 60, 25};
#if EVIE_HOME
  drawPastelBackdrop(now);
  drawCandyHills();
  drawBackButton(backButton);
  gameFrame.setFreeFont(FSSBO12);
  drawTitle("PICK A GAME", 26, TFT_WHITE, rgb(255,73,182), rgb(182,73,182));
  gameFrame.setFreeFont(NULL);
  drawLabelPill("WHAT DO YOU WANT TO PLAY?",50,rgb(182,36,146),rgb(255,73,182),TFT_WHITE);
#else
  drawSpaceBackdrop(now);
  drawMoonSurface();
  drawBackButton(backButton);
  gameFrame.setFreeFont(FSSBO12);
  drawTitle("PICK A GAME", 26, COLOR_GOLD, rgb(146,36,0));
  gameFrame.setFreeFont(NULL);
  drawLabelPill("WHAT DO YOU WANT TO PLAY?",50,TFT_WHITE,COLOR_PINK);
#endif
  if (gameListPage>=gamePages) gameListPage=0;
  for (int i=0;i<gamesOnPage();++i) {
    const GameEntry &g=gameEntries[gameListPage*gamesPerPage+i];
    drawGameCard(gameCards[i],g.icon,g.label,g.accent,now);
  }
  if (gamePages>1) drawPageButton(pageButton);
  UiNavigation::draw();
  gameFrame.pushSprite(0,0);
}

void drawGameList() {
  GameAudio::stop();
  GameAudio::play(GameAudio::Click);
  drawGameList(millis());
}

bool readTouch(uint16_t &x, uint16_t &y) {
  if (!touch.touched()) return false;

  TS_Point point = touch.getPoint();
  // The calibration touches are inset from the bezel, so preserve that inset
  // in the mapping. Mapping them to (0, 0) shifts upper-left taps outward.
  long screenX = map(point.x, touchCalibration.topLeftX,
                     touchCalibration.bottomRightX, CALIBRATION_INSET,
                     tft.width() - 1 - CALIBRATION_INSET);
  long screenY = map(point.y, touchCalibration.topLeftY,
                     touchCalibration.bottomRightY, CALIBRATION_INSET,
                     tft.height() - 1 - CALIBRATION_INSET);
  // Saved calibration describes landscape rotation 1; display now uses 3.
  screenX = tft.width() - 1 - screenX;
  screenY = tft.height() - 1 - screenY;
  x = GameDisplay::logicalCoordinate(screenX,tft.width(),GameDisplay::width);
  y = GameDisplay::logicalCoordinate(screenY,tft.height(),GameDisplay::height);
  return true;
}

void drawCalibrationTarget(int16_t x, int16_t y) {
  tft.drawFastHLine(x - 12, y, 25, COLOR_PINK);
  tft.drawFastVLine(x, y - 12, 25, COLOR_PINK);
  tft.drawCircle(x, y, 7, TFT_WHITE);
}

TS_Point waitForCalibrationTouch() {
  while (!touch.touched()) delay(10);
  delay(30);
  TS_Point point = touch.getPoint();
  while (touch.touched()) delay(10);
  delay(150);
  return point;
}

void touchCalibrate() {
  bool valid = false;
  if (SPIFFS.begin(true)) {
    File file = SPIFFS.open("/AuggieTouchCal_v6", "r");
    valid = file && file.readBytes((char *)&touchCalibration, sizeof(touchCalibration)) == sizeof(touchCalibration);
    if (file) file.close();
    valid = valid && touchCalibration.magic == CALIBRATION_MAGIC &&
            touchCalibration.panelWidth == tft.width() && touchCalibration.panelHeight == tft.height() &&
            abs((int)touchCalibration.topLeftX - touchCalibration.bottomRightX) > 1000 &&
            abs((int)touchCalibration.topLeftY - touchCalibration.bottomRightY) > 1000;
  }
  if (valid) return;

  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(COLOR_GOLD,TFT_BLACK);
  tft.drawCentreString("TOUCH CALIBRATION",tft.width()/2,68,2);
  tft.setTextColor(TFT_WHITE,TFT_BLACK);
  tft.drawCentreString("Touch each crosshair",tft.width()/2,94,2);
  drawCalibrationTarget(CALIBRATION_INSET, CALIBRATION_INSET);
  TS_Point topLeft = waitForCalibrationTouch();

  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(COLOR_GOLD,TFT_BLACK);
  tft.drawCentreString("TOUCH CALIBRATION",tft.width()/2,68,2);
  tft.setTextColor(TFT_WHITE,TFT_BLACK);
  tft.drawCentreString("Touch each crosshair",tft.width()/2,94,2);
  drawCalibrationTarget(tft.width() - 1 - CALIBRATION_INSET,
                        tft.height() - 1 - CALIBRATION_INSET);
  TS_Point bottomRight = waitForCalibrationTouch();

  touchCalibration = {CALIBRATION_MAGIC,
                      static_cast<uint16_t>(bottomRight.x), static_cast<uint16_t>(bottomRight.y),
                      static_cast<uint16_t>(topLeft.x), static_cast<uint16_t>(topLeft.y),
                      static_cast<uint16_t>(tft.width()), static_cast<uint16_t>(tft.height())};
  File file = SPIFFS.open("/AuggieTouchCal_v6", "w");
  if (file) {
    file.write((const uint8_t *)&touchCalibration, sizeof(touchCalibration));
    file.close();
  }
}

#include "include/SpaceSaucer.h"
#include "include/CityDrive.h"
#include "include/ZombieCrash.h"
#include "include/BabyYoda.h"
#include "include/BlackKnight.h"
#include "include/RoadTrip.h"
#include "include/Chess.h"
#include "include/CheeseChase.h"
#include "include/LanternHollow.h"
#include "include/TankTumble.h"
#include "include/SquishyMaker.h"
#include "include/MemoryMatch.h"
#include "include/NovaStrike.h"
#include "include/TickTockTalk.h"
#include "include/Make24.h"
#include "include/BeatTheBeat.h"
#include "include/MudStompers.h"
#include "include/HungryGames.h"

// Starts the game on a list card. Cards are matched by icon number, so each
// owner's list can be in its own order.
void launchGame(int index) {
  switch (gameEntries[index].icon) {
    case 0: beginSpaceSaucer(); break;
    case 1: beginYodaGame(); break;
    case 2: beginCityDrive(); break;
    case 3: beginZombieCrash(); break;
    case 4: beginRoadTrip(); break;
    case 5: beginChess(); break;
    case 6: beginCheeseChase(); break;
    case 7: beginLanternHollow(); break;
    case 8: beginTankTumble(); break;
    case 9: beginSquishyMaker(); break;
    case 10: beginMemoryMatch(); break;
    case 11: beginNovaStrike(); break;
    case 12: beginTickTock(); break;
    case 13: beginMake24(); break;
    case 14: beginBeatTheBeat(); break;
    case 15: beginMudStompers(); break;
    case 16: beginHungryGames(); break;
  }
}

void saveSoundSettings() {
  Preferences prefs;
  if (prefs.begin("game-sound",false)) {
    prefs.putBool("enabled",GameAudio::enabled);
    prefs.putUChar("volume-pct",GameAudio::percent);
    prefs.putUChar("bright-pct",brightnessPercent);
    prefs.end();
  }
}
void drawSettings() {
  gameState=SETTINGS;
  gameFrame.fillSprite(COLOR_SKY);
  drawBackButton(settingsBackButton);
  drawCentered("SETTINGS",8,4,COLOR_GOLD);
  drawMenuButton(soundToggleButton,GameAudio::enabled ? "SOUND: ON" : "SOUND: OFF",COLOR_PURPLE);
  drawMenuButton(volumeDownButton,"-",0x0357);
  drawMenuButton(volumeUpButton,"+",0x0357);
  char label[20];
  snprintf(label,sizeof(label),"%d%%",GameAudio::volumePercent());
  drawCentered(label,106,4,COLOR_MINT);
  drawCentered("VOLUME",86,2,TFT_WHITE);
  // Ten segments, one per 10% step.
  for (int i=0;i<10;++i) {
    const bool on=GameAudio::percent>=(i+1)*10;
    gameFrame.fillRect(116+i*9,134,8,8,on ? COLOR_MINT : 0x2945);
  }
  drawMenuButton(brightDownButton,"-",0x0357);
  drawMenuButton(brightUpButton,"+",0x0357);
  snprintf(label,sizeof(label),"%d%%",brightnessPercent);
  drawCentered(label,170,4,COLOR_MINT);
  drawCentered("BRIGHTNESS",150,2,TFT_WHITE);
  for (int i=0;i<10;++i) {
    const bool on=brightnessPercent>=(i+1)*10;
    gameFrame.fillRect(116+i*9,198,8,8,on ? COLOR_GOLD : 0x2945);
  }
  drawCentered("P0/P1: MOVE   P2: SELECT   P3: BACK",222,1,TFT_WHITE);
  UiNavigation::draw();
  gameFrame.pushSprite(0,0);
}
void beginSettings() { GameAudio::stop(); drawSettings(); }
void updateSettings(bool tapped,uint16_t x,uint16_t y) {
  if (!tapped) return;
  if (settingsBackButton.contains(x,y)) { drawHomeMenu(); return; }
  if (soundToggleButton.contains(x,y)) GameAudio::setEnabled(!GameAudio::enabled);
  else if (volumeDownButton.contains(x,y)) GameAudio::setVolumePercent(GameAudio::percent-10);
  else if (volumeUpButton.contains(x,y)) GameAudio::setVolumePercent(GameAudio::percent+10);
  else if (brightDownButton.contains(x,y)) setBrightness(brightnessPercent-10);
  else if (brightUpButton.contains(x,y)) setBrightness(brightnessPercent+10);
  else return;
  saveSoundSettings();
  GameAudio::play(GameAudio::Click);
  drawSettings();
}

// Translate physical menu presses into the same actions as touch selection.
void navigateUi(uint8_t pressed, bool &touching, bool &tapped, uint16_t &x, uint16_t &y) {
  const TouchButton *items[32] = {};
  const TouchButton *back = nullptr;
  int count = 0, context = (int)gameState * 16;
  // On the home screen P2 selects on release, and is cancelled if other buttons
  // join in, so the four-button secret code doesn't also open a menu.
  static bool homeSelectArmed = false;
  if (gameState == HOME_MENU) {
    if (pressed & 4) { homeSelectArmed = true; pressed &= ~4; }
    if (homeSelectArmed && (ExpanderButtons::held & 0x0B)) homeSelectArmed = false;
    if (homeSelectArmed && !(ExpanderButtons::held & 4)) { homeSelectArmed = false; pressed |= 4; }
  } else homeSelectArmed = false;
  switch (gameState) {
    case HOME_MENU:
      items[count++]=&chooseGameButton; items[count++]=&settingsButton; break;
    case SETTINGS:
      items[count++]=&soundToggleButton; items[count++]=&volumeDownButton;
      items[count++]=&volumeUpButton; items[count++]=&brightDownButton;
      items[count++]=&brightUpButton; back=&settingsBackButton; break;
    case GAME_LIST:
      context+=gameListPage;
      for (int i=0;i<gamesOnPage();++i) items[count++]=&gameCards[i];
      if (gamePages>1) items[count++]=&pageButton;
      back=&backButton; break;
    case CHESS:
      // While playing, Chess reads the buttons itself to walk the board.
      context+=(int)Chess::stage*4+(Chess::stage==Chess::LOBBY ? NetLink::navContext()%4 : 0);
      count=Chess::navItems(items); back=Chess::navBack(); break;
    case SQUISHY_MAKER:
      context+=(int)Squishy::stage*4+Squishy::step;
      count=Squishy::navItems(items); back=&Squishy::exitButton; break;
    case HUNGRY_GAMES:
      context+=HungryGames::navContext();
      count=HungryGames::navItems(items); back=HungryGames::navBack(); break;
    case MUD_STOMPERS:
      context+=(int)MudStompers::stage;
      count=MudStompers::navItems(items); back=MudStompers::navBack(); break;
    case BEAT_THE_BEAT:
      context+=(int)BeatTheBeat::stage;
      count=BeatTheBeat::navItems(items); back=BeatTheBeat::navBack(); break;
    case MAKE_24:
      context+=Make24::navContext();
      count=Make24::navItems(items); back=Make24::navBack(); break;
    case TICK_TOCK:
      context+=(int)TickTock::stage;
      count=TickTock::navItems(items); back=TickTock::navBack(); break;
    case NOVA_STRIKE:
      context+=(int)NovaStrike::stage;
      count=NovaStrike::navItems(items); back=NovaStrike::navBack(); break;
    case MEMORY_MATCH:
      context+=Memory::navContext();
      count=Memory::navItems(items); back=Memory::navBack(); break;
    case TANK_TUMBLE:
      // Lobby screens each get their own focus: 1 + 8 + state stays below 16.
      context+=(int)TankTumble::stage+(TankTumble::stage==TankTumble::LOBBY ? 8+NetLink::navContext()%7 : 0);
      count=TankTumble::navItems(items); back=TankTumble::backButton(); break;
    case LANTERN_HOLLOW:
      context+=(int)LanternHollow::mode;
      count=LanternHollow::navItems(items); back=LanternHollow::backButton(); break;
    case CHEESE_CHASE:
      context+=(int)CheeseChase::phase;
      count=CheeseChase::navItems(items); back=CheeseChase::backButton(); break;
    case SAUCER_RESULTS:
      items[count++]=&SpaceSaucer::againButton; items[count++]=&SpaceSaucer::menuButton;
      back=&SpaceSaucer::menuButton; break;
    case YODA_PLAYING:
      context+=(int)BabyYoda::mode;
      count=BabyYoda::navItems(items); back=&BabyYoda::exitButton; break;
    case SAUCER_PLAYING:
      if (pressed & 8) { drawGameList(); pressed=0; }
      break;
    case CITY_DRIVING:
      if (CityDrive::choosing) {
        context+=2;
        for (int i=0;i<CityDrive::vehicleCount;++i)
          if (CityDrive::unlocked(i)) items[count++]=&CityDrive::vehicleCards[i];
        back=&CityDrive::exitButton;
      } else if (CityDrive::finished) {
        context++; items[count++]=&CityDrive::retryButton; back=&CityDrive::exitButton;
      }
      break;
    case ROAD_TRIP:
      context+=(int)RoadTrip::stage;
      count=RoadTrip::navItems(items); back=&RoadTrip::exitButton; break;
    case BLACK_KNIGHT:
      context+=BlackKnight::navContext();
      count=BlackKnight::navItems(items); back=BlackKnight::navBack(); break;
    case ZOMBIE_CRASH:
      context+=(int)ZombieCrash::stage;
      if (ZombieCrash::stage==ZombieCrash::CHARACTER_SELECT || ZombieCrash::stage==ZombieCrash::WEAPON_SELECT) {
        items[count++]=&ZombieCrash::firstChoice; items[count++]=&ZombieCrash::secondChoice;
        if (ZombieCrash::stage==ZombieCrash::CHARACTER_SELECT && ZombieCrash::crownUnlocked)
          items[count++]=&ZombieCrash::outfitButton;
      } else if (ZombieCrash::stage==ZombieCrash::ARMORY) {
        for (int i=0;i<3;++i) items[count++]=&ZombieCrash::armoryChoices[i];
      } else if (ZombieCrash::stage!=ZombieCrash::ACTIVE_LEVEL) {
        items[count++]=&ZombieCrash::retryButton; items[count++]=&ZombieCrash::menuButton;
      }
      if (count) back=&ZombieCrash::exitButton;
      break;
  }
  bool redraw=UiNavigation::update(context,items,count,pressed);
  if (redraw) {
    if (gameState==HOME_MENU) drawHomeMenu();
    else if (gameState==SETTINGS) drawSettings();
    else if (gameState==GAME_LIST) drawGameList(millis());
    else if (gameState==SAUCER_RESULTS) SpaceSaucer::showResults(false);
    else if (gameState==YODA_PLAYING) BabyYoda::render(millis());
    else if (gameState==CITY_DRIVING) CityDrive::render(false,0,0);
    else if (gameState==ZOMBIE_CRASH) ZombieCrash::render(false,0,0,0);
    else if (gameState==BLACK_KNIGHT) BlackKnight::render();
    else if (gameState==ROAD_TRIP) RoadTrip::render();
    else if (gameState==CHESS) Chess::render();
    else if (gameState==CHEESE_CHASE) CheeseChase::render();
    else if (gameState==LANTERN_HOLLOW) LanternHollow::render();
    else if (gameState==TANK_TUMBLE) TankTumble::render();
    else if (gameState==SQUISHY_MAKER) Squishy::render();
    else if (gameState==MEMORY_MATCH) Memory::render();
    else if (gameState==NOVA_STRIKE) NovaStrike::render();
    else if (gameState==TICK_TOCK) TickTock::render();
    else if (gameState==MAKE_24) Make24::render();
    else if (gameState==BEAT_THE_BEAT) BeatTheBeat::render();
    else if (gameState==MUD_STOMPERS) MudStompers::render();
    else if (gameState==HUNGRY_GAMES) HungryGames::render();
  }
  const TouchButton *activate=(pressed & 8) ? back : (pressed & 4) ? UiNavigation::target : nullptr;
  if (activate) {
    UiNavigation::visible=false;
    x=activate->x+activate->w/2; y=activate->y+activate->h/2;
    touching=tapped=true;
  }
}

// BOOT is active-low GPIO0. Light sleep retains RAM and the current game.
constexpr uint8_t BOOT_BUTTON_PIN = 0;

void waitForBootRelease() {
  uint32_t releasedAt = millis();
  while (millis() - releasedAt < 40) {
    if (digitalRead(BOOT_BUTTON_PIN) == LOW) releasedAt = millis();
    delay(10);
  }
}

void sleepFromBootButton() {
  const uint32_t pausedAt = millis();
  const bool soundEnabled = GameAudio::enabled;
  GameAudio::setEnabled(false);
  applyBrightness(0);
  tft.writecommand(0x10); // Display sleep-in; display RAM is retained.
  delay(120);
  // Do not let the press that requested sleep immediately wake the ESP32.
  waitForBootRelease();
  esp_err_t error = gpio_wakeup_enable(GPIO_NUM_0, GPIO_INTR_LOW_LEVEL);
  if (error == ESP_OK) error = esp_sleep_enable_gpio_wakeup();
  if (error == ESP_OK) {
    Serial.flush();
    error = esp_light_sleep_start();
  }
  gpio_wakeup_disable(GPIO_NUM_0);
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_GPIO);
  // Consume the waking press as well, including switch bounce.
  waitForBootRelease();
  tft.writecommand(0x11); // Display sleep-out.
  delay(120);
  applyBrightness(brightnessPercent);
  GameAudio::setEnabled(soundEnabled);

  const uint32_t pausedFor = millis() - pausedAt;
  SpaceSaucer::pause(pausedFor);
  BabyYoda::pause(pausedFor);
  CityDrive::lastFrame += pausedFor;
  ZombieCrash::lastFrame += pausedFor;
  BlackKnight::lastFrame += pausedFor;
  RoadTrip::lastFrame += pausedFor;
  TankTumble::pause(pausedFor);
  Memory::pause(pausedFor);
  NovaStrike::pause(pausedFor);
  TickTock::pause(pausedFor);
  Make24::pause(pausedFor);
  BeatTheBeat::pause(pausedFor);
  MudStompers::pause(pausedFor);
  HungryGames::pause(pausedFor);
  // A finger left on the screen must not become a new tap on waking.
  touchWasDown = touch.touched();
  if (error != ESP_OK) Serial.printf("Sleep failed: %s\n", esp_err_to_name(error));
}

void setup() {
  Serial.begin(115200);
  pinMode(BOOT_BUTTON_PIN, INPUT_PULLUP);
  // Deselect touch before initializing the shared display bus.
  pinMode(TOUCH_CS, OUTPUT);
  digitalWrite(TOUCH_CS, HIGH);
  Serial.printf("Display init: BL=%d, CS=%d, DC=%d, SCLK=%d, MOSI=%d, MISO=%d\n",
                TFT_BL,TFT_CS,TFT_DC,TFT_SCLK,TFT_MOSI,TFT_MISO);
  tft.init();
  ledcAttach(TFT_BL, 5000, 8);  // PWM so the brightness setting can dim it.
  applyBrightness(brightnessPercent);
  tft.setRotation(3); // Opposite landscape orientation (180 degrees from rotation 1).
  // 8-bit color keeps the full-screen buffer below 80 KB, leaving ample RAM
  // for the ESP32 and ensuring the game level can always allocate its frame.
  gameFrame.setColorDepth(8);
  if (!gameFrame.createSprite(GameDisplay::width, GameDisplay::height)) {
    Serial.println("Game frame allocation failed");
    tft.fillScreen(TFT_BLACK);
    tft.setTextColor(TFT_RED,TFT_BLACK);
    tft.drawString("Game frame allocation failed",10,10,2);
    while (true) delay(1000);
  }
#if GAME_TOUCH_SHARED_SPI
  touch.begin(tft.getSPIinstance());
  Serial.println("Touch: shared display SPI");
#else
  touchSPI.begin(TOUCH_SCLK, TOUCH_MISO, TOUCH_MOSI, TOUCH_CS);
  touch.begin(touchSPI);
  Serial.println("Touch: separate SPI");
#endif
  // Keep the raw touch coordinate system used by saved calibration.
  touch.setRotation(1);
  ExpanderButtons::begin();
  randomSeed(micros());
  chooseGameButton = {(int16_t)((GameDisplay::width - 190) / 2), 181, 190, 48};
  for (int i = 0; i < gamesPerPage; ++i) gameCards[i] = {20, (int16_t)(78 + i * 32), 280, 29};
  backButton = {8, 6, 60, 25};
  pageButton = {252, 6, 60, 25};
  Serial.println("Checking touch calibration");
  touchCalibrate();
  DamageLed::begin();
  GameAudio::begin();
  Preferences soundPrefs;
  if (soundPrefs.begin("game-sound",true)) {
    // Older firmware stored a 0-4 DAC level; convert it once to a percentage.
    const uint8_t legacy[]={0,10,30,50,100};
    const uint8_t oldLevel=min<uint8_t>(soundPrefs.getUChar("volume",4),4);
    GameAudio::setVolumePercent(soundPrefs.getUChar("volume-pct",legacy[oldLevel]));
    GameAudio::setEnabled(soundPrefs.getBool("enabled",true));
    setBrightness(soundPrefs.getUChar("bright-pct",100));
    soundPrefs.end();
  }
  BatteryStatus::begin();
  BabyYoda::load();
  Memory::loadBest();
  drawHomeMenu();
  Serial.printf("Free heap: %u\n", (unsigned)ESP.getFreeHeap());
  Serial.println("Home menu ready");
}

void loop() {
  if (digitalRead(BOOT_BUTTON_PIN) == LOW) {
    delay(30);
    if (digitalRead(BOOT_BUTTON_PIN) == LOW) {
      sleepFromBootButton();
      return;
    }
  }
  uint16_t x = 0, y = 0;
  bool touching = readTouch(x, y);
  bool tapped = touching && !touchWasDown;
  const uint32_t now = millis();
  ExpanderButtons::update(now);
  BatteryStatus::update(now);
  const bool actualTouching=touching;
  navigateUi(ExpanderButtons::pressed,touching,tapped,x,y);

  if (gameState == HOME_MENU) {
    // Twinkling stars, saucer and gear animate at ~12 fps.
    if (now - lastMenuFrame >= 80) drawHomeMenu(now);
    // Secret: hold all four buttons for 3 seconds to unlock Black Knight.
    static uint32_t secretHeldSince = 0;
    if ((ExpanderButtons::held & 0x0F) == 0x0F) {
      if (!secretHeldSince) secretHeldSince = now;
      else if (now - secretHeldSince >= 3000) { secretHeldSince = 0; beginBlackKnight(); }
    } else secretHeldSince = 0;
    if (tapped && settingsButton.contains(x,y)) beginSettings();
    else if (tapped && chooseGameButton.contains(x, y)) { gameListPage = 0; drawGameList(); }
  } else if (gameState == SETTINGS) {
    updateSettings(tapped,x,y);
  } else if (gameState == GAME_LIST) {
    if (now - lastMenuFrame >= 80) drawGameList(now);
    if (tapped && backButton.contains(x, y)) drawHomeMenu();
    else if (tapped && gamePages > 1 && pageButton.contains(x, y)) {
      gameListPage = (gameListPage + 1) % gamePages;
      GameAudio::play(GameAudio::Click);
      drawGameList(now);
    } else if (tapped) {
      for (int i = 0; i < gamesOnPage(); ++i)
        if (gameCards[i].contains(x, y)) { launchGame(gameListPage * gamesPerPage + i); break; }
    }
  } else if (gameState == SAUCER_RESULTS) {
    SpaceSaucer::updateResults(touching, tapped, x, y);
  } else if (gameState == SAUCER_PLAYING) {
    updateSpaceSaucer(now, tapped, x, y);
  } else if (gameState == CITY_DRIVING) {
    updateCityDrive(now, touching, tapped, x, y, ExpanderButtons::held);
  } else if (gameState == ROAD_TRIP) {
    RoadTrip::update(now, touching, tapped, x, y, ExpanderButtons::held);
  } else if (gameState == BLACK_KNIGHT) {
    updateBlackKnight(now, tapped, x, y, ExpanderButtons::held, ExpanderButtons::pressed);
  } else if (gameState == SQUISHY_MAKER) {
    Squishy::update(now, tapped, x, y);
  } else if (gameState == MUD_STOMPERS) {
    MudStompers::update(now, touching, tapped, x, y, ExpanderButtons::held, ExpanderButtons::pressed);
  } else if (gameState == HUNGRY_GAMES) {
    HungryGames::update(now, touching, tapped, x, y, ExpanderButtons::held, ExpanderButtons::pressed);
  } else if (gameState == BEAT_THE_BEAT) {
    BeatTheBeat::update(now, touching, tapped, x, y, ExpanderButtons::held);
  } else if (gameState == MAKE_24) {
    Make24::update(now, tapped, x, y);
  } else if (gameState == TICK_TOCK) {
    TickTock::update(now, tapped, x, y, ExpanderButtons::pressed);
  } else if (gameState == NOVA_STRIKE) {
    NovaStrike::update(now, touching, tapped, x, y, ExpanderButtons::held, ExpanderButtons::pressed);
  } else if (gameState == MEMORY_MATCH) {
    Memory::update(now, tapped, x, y);
  } else if (gameState == TANK_TUMBLE) {
    TankTumble::update(now, touching, tapped, x, y, ExpanderButtons::held, ExpanderButtons::pressed);
  } else if (gameState == LANTERN_HOLLOW) {
    LanternHollow::update(now, tapped, x, y);
  } else if (gameState == CHEESE_CHASE) {
    CheeseChase::update(now, tapped, x, y);
  } else if (gameState == CHESS) {
    Chess::update(now, tapped, x, y, ExpanderButtons::pressed);
  } else if (gameState == ZOMBIE_CRASH) {
    updateZombieCrash(now, touching, tapped, x, y, ExpanderButtons::held, ExpanderButtons::pressed);
  } else {
    BabyYoda::update(now, touching, tapped, x, y, ExpanderButtons::held);
  }

  BabyYoda::tick(millis());
  GameAudio::engine(gameState==CITY_DRIVING && !CityDrive::finished && !CityDrive::choosing ? CityDrive::speed
                    : gameState==ROAD_TRIP && RoadTrip::engineOn() ? RoadTrip::engineSpeed()
                    : MudStompers::engineOn() ? MudStompers::engineSpeed() : 0);
  GameAudio::update(millis());
  DamageLed::update(millis());
  touchWasDown = actualTouching;
  // Yield without adding 10 ms to every completed frame.
  delay(1);
}
