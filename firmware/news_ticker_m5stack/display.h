#pragma once

#include <Arduino.h>
#include "feed.h"

// ディスプレイを横向きに初期化する（M5.begin のあとに呼ぶ）
void displayBegin();

// 起動中・エラー時のメッセージを表示する
void displayMessage(const String& title, const String& detail = "");

// 取得済みのフィードをメモリから読み、エンドレスでスクロール表示する（戻らない）
void displayFeedLoop(const Feed& feed);
