#pragma once

// 画面キャプチャ(デバッグ)を使うときだけこのファイルを capture_config.h にコピーする。
// capture_config.h は gitignore 済み。
// 例: 同じLANのMacで tools/capture_frames.py を起動し、そのIPを指定する。

#define DEBUG_CAPTURE_URL "http://192.168.1.100:8765/frame"
#define DEBUG_CAPTURE_INTERVAL_MS 1000
