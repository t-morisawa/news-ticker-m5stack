#pragma once

#include <Arduino.h>
#include <vector>

struct FeedItem {
  String source;
  String headline;
  String summary;
  String url;
};

struct Feed {
  int version = 0;
  String generatedAt;
  std::vector<FeedItem> items;
};

// フィードを HTTP GET して JSON をパースする。成功時 true。
// 形式は news-schedule の src/feed/schema.ts に合わせる（version 1〜2 を受け付ける。v1は summary なし）。
bool fetchFeed(const char* url, Feed& out, String& errorMessage);
