#pragma once

#include <Arduino.h>

// capture_config.h があれば画面キャプチャ(デバッグ)が有効になる
bool captureEnabled();

// フレームバッファ(RGB565, 320x240x2)を一定間隔で DEBUG_CAPTURE_URL にPOSTする
void captureMaybeSend(const void* buffer, size_t bytes);
