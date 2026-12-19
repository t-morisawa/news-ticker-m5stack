#include "capture.h"

#if __has_include("capture_config.h")
#include "capture_config.h"
#endif

#ifdef DEBUG_CAPTURE_URL
#include <HTTPClient.h>

namespace {
uint32_t g_lastCapture = 0;
bool g_captureStarted = false;
}  // namespace
#endif

bool captureEnabled() {
#ifdef DEBUG_CAPTURE_URL
  return true;
#else
  return false;
#endif
}

void captureMaybeSend(const void* buffer, size_t bytes) {
#ifdef DEBUG_CAPTURE_URL
  if (buffer == nullptr || bytes == 0) return;

  const uint32_t now = millis();
  if (g_captureStarted && now - g_lastCapture < DEBUG_CAPTURE_INTERVAL_MS) return;
  g_captureStarted = true;
  g_lastCapture = now;

  HTTPClient http;
  http.setTimeout(3000);
  if (!http.begin(DEBUG_CAPTURE_URL)) return;
  http.addHeader("Content-Type", "application/octet-stream");
  http.POST(static_cast<uint8_t*>(const_cast<void*>(buffer)), bytes);
  http.end();
#else
  (void)buffer;
  (void)bytes;
#endif
}
