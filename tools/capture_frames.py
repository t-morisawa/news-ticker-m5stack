#!/usr/bin/env python3
"""M5Stack から POST される RGB565 フレームを PNG 連番として保存するデバッグ用サーバー。

使い方:
    python3 tools/capture_frames.py --out captures --duration 30

M5Stack 側は firmware/news_ticker_m5stack/capture_config.h に
    #define DEBUG_CAPTURE_URL "http://<this-mac-ip>:8765/frame"
    #define DEBUG_CAPTURE_INTERVAL_MS 500
を設定してビルドする。
"""

import argparse
import os
import struct
import sys
import time
import zlib
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer


def write_png(path: str, rgb: bytes, width: int, height: int) -> None:
    def chunk(tag: bytes, data: bytes) -> bytes:
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    row_len = width * 3
    raw = b"".join(b"\x00" + rgb[y * row_len : (y + 1) * row_len] for y in range(height))
    ihdr = struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", zlib.compress(raw, 6)) + chunk(b"IEND", b"")
    with open(path, "wb") as f:
        f.write(png)


def rgb565_to_rgb(frame: bytes, width: int, height: int) -> bytes:
    # M5GFX の 16bit スプライト(swap565)は big-endian の RGB565
    pixels = struct.unpack(">%dH" % (width * height), frame)
    out = bytearray(width * height * 3)
    for i, v in enumerate(pixels):
        r = (v >> 11) & 0x1F
        g = (v >> 5) & 0x3F
        b = v & 0x1F
        out[i * 3] = (r << 3) | (r >> 2)
        out[i * 3 + 1] = (g << 2) | (g >> 4)
        out[i * 3 + 2] = (b << 3) | (b >> 2)
    return bytes(out)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--host", default="0.0.0.0")
    parser.add_argument("--port", type=int, default=8765)
    parser.add_argument("--out", default="captures")
    parser.add_argument("--width", type=int, default=320)
    parser.add_argument("--height", type=int, default=240)
    parser.add_argument("--duration", type=float, default=0, help="秒。0なら Ctrl-C まで")
    args = parser.parse_args()

    os.makedirs(args.out, exist_ok=True)
    seq = 0
    expected = args.width * args.height * 2

    class Handler(BaseHTTPRequestHandler):
        def do_POST(self):
            nonlocal seq
            if self.path != "/frame":
                self.send_response(404)
                self.end_headers()
                return
            length = int(self.headers.get("Content-Length", "0"))
            data = self.rfile.read(length)
            if len(data) != expected:
                self.send_response(400)
                self.send_header("Content-Type", "text/plain")
                self.end_headers()
                self.wfile.write(f"expected {expected} bytes, got {len(data)}\n".encode())
                return
            seq += 1
            stem = os.path.join(args.out, f"frame_{seq:04d}")
            with open(stem + ".bin", "wb") as f:
                f.write(data)
            write_png(stem + ".png", rgb565_to_rgb(data, args.width, args.height), args.width, args.height)
            print(f"[capture] frame {seq} {len(data)}B -> {stem}.png", flush=True)
            self.send_response(204)
            self.end_headers()

        def log_message(self, fmt, *a):
            pass

    server = ThreadingHTTPServer((args.host, args.port), Handler)
    server.timeout = 0.2
    print(f"[capture] listen http://{args.host}:{args.port}/frame -> {args.out}", flush=True)
    end = time.time() + args.duration if args.duration > 0 else None
    try:
        while end is None or time.time() < end:
            server.handle_request()
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()
    print(f"[capture] done, {seq} frame(s)", flush=True)


if __name__ == "__main__":
    main()
