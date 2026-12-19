#include "feed.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

bool fetchFeed(const char* url, Feed& out, String& errorMessage) {
  out = Feed();

  // 公開ニュースの要約のみを扱う読み取り専用フィードなので、証明書検証は省略する。
  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;
  http.setTimeout(15000);
  if (!http.begin(client, url)) {
    errorMessage = "HTTPClient の開始に失敗しました";
    return false;
  }
  http.addHeader("User-Agent", "news-ticker-m5stack/0.1");

  const int status = http.GET();
  if (status != HTTP_CODE_OK) {
    errorMessage = String("HTTP ") + status;
    http.end();
    return false;
  }

  const String payload = http.getString();
  http.end();

  // 必要なフィールドだけ読む（32KB のフィードでもメモリを抑えるため）
  JsonDocument filter;
  filter["version"] = true;
  filter["generatedAt"] = true;
  filter["items"][0]["source"] = true;
  filter["items"][0]["headline"] = true;
  filter["items"][0]["summary"] = true;
  filter["items"][0]["url"] = true;

  JsonDocument doc;
  const DeserializationError err =
      deserializeJson(doc, payload, DeserializationOption::Filter(filter));
  if (err) {
    errorMessage = String("JSON パース失敗: ") + err.c_str();
    return false;
  }

  const int version = doc["version"] | 0;
  if (version != 1 && version != 2) {
    errorMessage = String("未対応の version: ") + version;
    return false;
  }
  if (!doc["items"].is<JsonArray>()) {
    errorMessage = "items が配列ではありません";
    return false;
  }

  out.version = version;
  out.generatedAt = (const char*)(doc["generatedAt"] | "");

  JsonArray items = doc["items"].as<JsonArray>();
  out.items.reserve(items.size() <= 100 ? items.size() : 100);
  for (JsonObject obj : items) {
    if (out.items.size() >= 100) break;
    const char* headline = obj["headline"] | "";
    if (headline[0] == '\0') continue;
    FeedItem item;
    item.source = (const char*)(obj["source"] | "");
    item.headline = headline;
    item.summary = (const char*)(obj["summary"] | "");
    item.url = (const char*)(obj["url"] | "");
    out.items.push_back(item);
  }
  return true;
}
