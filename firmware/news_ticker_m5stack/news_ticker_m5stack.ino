// M5Stack Core2 でニュースフィード（GET /news）を取得し、見出しとソース名を流し続けるティッカー。
// 取得は起動時に1回だけ行い、以降はメモリ上のデータをループ表示する。

#include <M5Unified.h>
#include <WiFi.h>

#include "config.h"
#include "capture.h"
#include "display.h"
#include "feed.h"

namespace {

void connectWiFi() {
  displayMessage("Wi-Fi接続中...", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  const unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_CONNECT_TIMEOUT_MS) {
    delay(200);
  }
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[ticker] wifi connect failed");
    displayMessage("Wi-Fi接続失敗", "config.h の SSID / パスワードを確認してください");
    while (true) delay(1000);
  }
}

}  // namespace

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  Serial.begin(115200);
  Serial.println("[ticker] boot");
  displayBegin();

  connectWiFi();
  Serial.print("[ticker] wifi ok, ip=");
  Serial.println(WiFi.localIP());

  displayMessage("フィードを取得中...", FEED_URL);
  Feed feed;
  String errorMessage;
  if (!fetchFeed(FEED_URL, feed, errorMessage)) {
    Serial.print("[ticker] feed error: ");
    Serial.println(errorMessage);
    displayMessage("フィード取得失敗", errorMessage);
    while (true) delay(1000);
  }

  // 取得は起動時のみなので無線は切る（画面キャプチャのデバッグ時は維持する）
  if (!captureEnabled()) {
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
  }
  Serial.print("[ticker] feed ok, items=");
  Serial.println((int)feed.items.size());

  displayFeedLoop(feed);  // 戻らない
}

void loop() {}
