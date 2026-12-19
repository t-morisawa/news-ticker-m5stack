#pragma once

// このファイルを config.h にコピーして値を書き換える（config.h は gitignore 済み）。
// フィードのURLは認証不要の公開URLなのでここに書いてよい。

#define WIFI_SSID "your-wifi-ssid"
#define WIFI_PASSWORD "your-wifi-password"

// news-schedule の Worker が配信するフィード（GET /news）
#define FEED_URL "https://news-feed.13-35-104.workers.dev/news"

// 起動時にWi-Fi接続を待つ最大時間（ミリ秒）
#define WIFI_CONNECT_TIMEOUT_MS 15000

// 表示の向き（0=基準の横向き、1=時計回り90°、2=180°、3=反時計回り90°）
#define DISPLAY_ROTATION 0

// 表示のスクロール速度（1秒あたりのピクセル数）とフレーム待ち時間
#define TICKER_SPEED_PX_PER_SEC 90
#define TICKER_FRAME_MS 16
