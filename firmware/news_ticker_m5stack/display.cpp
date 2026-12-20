#include "display.h"
#include "capture.h"
#include "config.h"

#include <M5Unified.h>

namespace {

constexpr int SCREEN_W = 320;
constexpr int SCREEN_H = 240;
constexpr uint16_t COLOR_BG = 0x0000;
constexpr uint16_t COLOR_WHITE = 0xFFFF;
constexpr uint16_t COLOR_CYAN = 0x07FF;
constexpr uint16_t COLOR_YELLOW = 0xFFE0;
constexpr uint16_t COLOR_GRAY = 0x8410;
constexpr uint16_t COLOR_BAR = 0x001F;
constexpr uint16_t COLOR_ORANGE = 0xCD0D;  // #CAA26E

M5Canvas* g_canvas = nullptr;

LovyanGFX& target() { return g_canvas ? static_cast<LovyanGFX&>(*g_canvas) : M5.Display; }

void flush() {
  if (g_canvas) g_canvas->pushSprite(0, 0);
}

}  // namespace

void displayBegin() {
#ifndef DISPLAY_ROTATION
#define DISPLAY_ROTATION 0
#endif
  M5.Display.setRotation(DISPLAY_ROTATION);  // 横向き（320x240）。反時計回り90°で1から0へ
  M5.Display.setBrightness(128);
  M5.Display.fillScreen(COLOR_BG);

  // スクロールを滑らかにするため PSRAM に 16bit フレームバッファを作る
  g_canvas = new M5Canvas(&M5.Display);
  g_canvas->setColorDepth(16);
  g_canvas->createSprite(SCREEN_W, SCREEN_H);
  if (g_canvas->getBuffer() == nullptr) {
    // PSRAM が使えない場合は直接描画にフォールバックする
    delete g_canvas;
    g_canvas = nullptr;
  }
}

void displayMessage(const String& title, const String& detail) {
  M5.Display.fillScreen(COLOR_BG);
  M5.Display.setTextWrap(true);
  M5.Display.setFont(&fonts::lgfxJapanGothic_20);
  M5.Display.setTextColor(COLOR_WHITE);
  M5.Display.setCursor(12, 70);
  M5.Display.print(title);
  if (detail.length() > 0) {
    M5.Display.setFont(&fonts::lgfxJapanGothic_16);
    M5.Display.setTextColor(COLOR_CYAN);
    M5.Display.setCursor(12, 115);
    M5.Display.print(detail);
  }
}

void displayFeedLoop(const Feed& feed) {
  if (feed.items.empty()) {
    displayMessage("ニュースがありません", "generatedAt: " + feed.generatedAt);
    while (true) delay(1000);
  }

  constexpr int ITEM_GAP_PX = 24;
  constexpr float TRAIN_AD_SPEED_MULTIPLIER = 2.25f;  // 通常の2.25倍（1.5倍からさらに1.5倍）
  size_t index = 0;
  float titleX = SCREEN_W;
  float bodyX = SCREEN_W;
  bool trainAdMode = false;
  float adX = SCREEN_W;
  uint32_t lastAdvance = millis();

  while (true) {
    M5.update();
    // 画面下部のA/B/Cボタンのいずれかで通常表示と電車内広告風表示を切り替える
    if (M5.BtnA.wasPressed() || M5.BtnB.wasPressed() || M5.BtnC.wasPressed()) {
      trainAdMode = !trainAdMode;
      if (trainAdMode) {
        adX = SCREEN_W;
      } else {
        titleX = SCREEN_W;
        bodyX = SCREEN_W;
      }
    }

    LovyanGFX& g = target();
    const FeedItem& item = feed.items[index];
    const String body = item.summary.length() > 0 ? item.summary : String("（本文なし）");
    int titleWidth = 0;
    int bodyWidth = 0;
    int adWidth = 0;

    g.fillScreen(COLOR_BG);
    g.setTextWrap(false);

    if (trainAdMode) {
      // 電車内広告風: 見出しと本文を一行につなげ、#CAA26E だけで流す
      String adText = item.headline;
      adText += "　";
      adText += body;
      g.setFont(&fonts::lgfxJapanGothic_24);
      g.setTextSize(2);
      g.setTextColor(COLOR_ORANGE);
      adWidth = g.textWidth(adText);
      g.setCursor((int)adX, (SCREEN_H - g.fontHeight()) / 2);
      g.print(adText);
    } else {
      // ヘッダー: サイト名は固定で左、記事番号は右
      g.setFont(&fonts::lgfxJapanGothic_16);
      g.setTextSize(1);
      g.setTextColor(COLOR_YELLOW);
      g.setCursor(10, 5);
      g.print(item.source);
      const String counter = String(index + 1) + "/" + String((int)feed.items.size());
      g.setTextColor(COLOR_WHITE);
      g.setCursor(SCREEN_W - g.textWidth(counter) - 10, 5);
      g.print(counter);
      g.fillRect(0, 30, SCREEN_W, 1, COLOR_GRAY);

      // 1行目: 見出し。本文が流れ切るまで、左に抜けたら右からループする
      g.setFont(&fonts::lgfxJapanGothic_24);
      g.setTextColor(COLOR_WHITE);
      g.setCursor((int)titleX, 62);
      g.print(item.headline);
      titleWidth = g.textWidth(item.headline);

      // 2行目: 本文
      g.setFont(&fonts::lgfxJapanGothic_16);
      g.setTextColor(COLOR_CYAN);
      g.setCursor((int)bodyX, 128);
      g.print(body);
      bodyWidth = g.textWidth(body);

      // 下段に取得日時と進捗バー
      g.setFont(&fonts::lgfxJapanGothic_12);
      g.setTextColor(COLOR_GRAY);
      g.setCursor(10, 205);
      g.print(feed.generatedAt);
      const int barWidth = (int)((long)SCREEN_W * (index + 1) / feed.items.size());
      g.fillRect(0, SCREEN_H - 6, SCREEN_W, 6, 0x2104);
      g.fillRect(0, SCREEN_H - 6, barWidth, 6, COLOR_BAR);
    }

    flush();
    if (g_canvas) captureMaybeSend(g_canvas->getBuffer(), SCREEN_W * SCREEN_H * 2);
    delay(TICKER_FRAME_MS);

    // 経過時間から移動量を計算（描画が重くても速度を一定に保つ）
    const uint32_t now = millis();
    const float speed = TICKER_SPEED_PX_PER_SEC * (trainAdMode ? TRAIN_AD_SPEED_MULTIPLIER : 1.0f);
    const float dx = speed * ((now - lastAdvance) / 1000.0f);
    lastAdvance = now;

    if (trainAdMode) {
      adX -= dx;
      if (adX < -(adWidth + ITEM_GAP_PX)) {
        index = (index + 1) % feed.items.size();
        adX = SCREEN_W;
      }
    } else {
      titleX -= dx;
      bodyX -= dx;

      // タイトルは単独でループ（本文がまだ流れている間も止まらない）
      if (titleX < -(titleWidth + ITEM_GAP_PX)) {
        titleX = SCREEN_W;
      }

      // 本文が左端まで流れ切ったら次の記事へ（待ち時間なし）
      if (bodyX < -(bodyWidth + ITEM_GAP_PX)) {
        index = (index + 1) % feed.items.size();
        titleX = SCREEN_W;
        bodyX = SCREEN_W;
      }
    }
  }
}
