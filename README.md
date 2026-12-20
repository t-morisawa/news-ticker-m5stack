# news-ticker-m5stack

[news-schedule](../news-schedule) が配信するニュースフィード（`GET /news`）を取得し、M5Stack Core2 の画面に流し続けるティッカーです。

- 起動時に一度だけフィードを取得してメモリに保持し、以降は取得し直さずにループ表示します
- 表示は横向き（320x240）で、見出しと本文を右から左へスクロールします（向きは `config.h` の `DISPLAY_ROTATION` で変更）
- 購読側の依存はフィードのJSON形式と `GET /news` のURLだけです

## 必要なもの

- M5Stack Core2
- [arduino-cli](https://arduino.github.io/arduino-cli/)
- Arduino ESP32 コア、M5Unified、M5GFX、ArduinoJson

セットアップ:

```bash
brew install arduino-cli
arduino-cli config init
arduino-cli config add board_manager.additional_urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index
arduino-cli core install esp32:esp32
arduino-cli lib install M5Unified M5GFX ArduinoJson
```

## 設定

```bash
cp firmware/news_ticker_m5stack/config.example.h firmware/news_ticker_m5stack/config.h
```

`config.h`（gitignore対象）を編集して Wi-Fi の SSID / パスワードを設定します。
フィードURLは認証不要の公開URLなので `config.example.h` のままで使えます（別のWorkerにした場合だけ変更）。

## ビルド・書き込み

```bash
arduino-cli compile --fqbn esp32:esp32:m5stack_core2 firmware/news_ticker_m5stack

# USB接続して書き込む（ポートは環境に合わせて変更）
arduino-cli upload --fqbn esp32:esp32:m5stack_core2 -p /dev/cu.usbserial-XXXX firmware/news_ticker_m5stack
```

シリアルモニタでログを見る場合:

```bash
arduino-cli monitor -p /dev/cu.usbserial-XXXX -c baudrate=115200
```

## 画面の見え方

- ヘッダー: 左にサイト名（ソース名）を固定表示、右に記事番号（例: `3/28`）
- 1行目: 見出し（`lgfxJapanGothic_24`、M5GFX内蔵の日本語ビットマップフォント）。本文が流れ切るまで、左に抜けるたびに右からループする
- 2行目: 本文（`lgfxJapanGothic_16`、フィードの `summary` 全文）
- 下部: フィードの `generatedAt` と進捗バー
- 本文が左端まで流れ切ったら次の記事へ進む（切り替え待ちなし）
- スクロール速度は `config.h` の `TICKER_SPEED_PX_PER_SEC`（既定 90px/秒）
- 画面下部の A / B / C ボタンのいずれかを押すたびに、通常表示と「電車内広告風」表示を切り替え
  - 電車内広告風: 見出しと本文を一行につなげた色 `#CAA26E` の文字だけをスクロール（ヘッダー・記事番号・取得日時・進捗バーは非表示）。速度は通常表示の2.25倍

フィードの形式は news-schedule 側の [`src/feed/schema.ts`](../news-schedule/src/feed/schema.ts) に合わせています。
`version` が 1 または 2 以外、JSONが不正、HTTPエラーなどの場合は起動画面にエラー内容を表示して停止します（version 1 は本文なしとして表示）。

## 画面キャプチャ（デバッグ）

実機のフレームバッファ（RGB565 320x240）を Wi-Fi 経由で Mac に送り、PNG 連番で確認できます。

```bash
# Mac側でキャプチャサーバーを起動（例: 45秒間）
python3 tools/capture_frames.py --out captures --duration 45

# firmware/news_ticker_m5stack/capture_config.example.h を capture_config.h にコピーし、
# DEBUG_CAPTURE_URL を Mac の LAN IP に変更してビルド・書き込み
arduino-cli compile --upload --fqbn esp32:esp32:m5stack_core2 \
  -p /dev/cu.usbserial-XXXX firmware/news_ticker_m5stack
```

`capture_config.h` がある間は Wi-Fi を切らず、`DEBUG_CAPTURE_INTERVAL_MS` ごとにフレームを POST します。
確認が終わったら `capture_config.h` を削除して再ビルドしてください（通常運用では Wi-Fi を切り、キャプチャも行いません）。
