---
title: "Fix ESP32 HTTP Callback Timed Out & Read Timeout (-11) Errors"
description: "Diagnose and fix callback timed out symptoms, HTTPC_ERROR_READ_TIMEOUT (-11), HTTP 408/504, retry loops, and blocking callbacks in ESP32-HTTP-Client."
keywords: "callback timed out, esp32 http read timeout -11, HTTPC_ERROR_READ_TIMEOUT, esp32 http timeout callback, esp32 408 504 timeout"
tags:
  - guide
  - troubleshooting
  - errors
  - timeout
---

# Fix ESP32 HTTP "Callback Timed Out" and Read Timeout (-11) Errors

[:material-download: Install ESP32-HTTP-Client](../getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: GitHub Repository](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

**`ESP32-HTTP-Client` does not emit a literal `"callback timed out"` string.** If you are searching for `"callback timed out"` with ESP32 HTTP requests, the actual error comes from one of two places:

1. **Network/HTTP timeout codes** delivered to your `onError(code, message)` callback: **`-11` (`Read Timeout`)**, **`408` (`Request Timeout`)**, **`504` (`Gateway Timeout`)**, or **`-5` (`Connection Lost`)**.
2. **A blocking operation inside a synchronous callback** (or a long `timeout × (1 + maxRetry)` wait) tripping an external framework timer, HTTP webhook caller, or the ESP32 watchdog.

---

## Exact Timeout & Connection Codes Emitted by `ESP32-HTTP-Client`

All codes returned by `client.getStatusCode()` / `ESP32HTTPClient::errorToString(code)` in `src/ESP32HTTPClient.cpp`:

| Code | String Returned by Library | When It Happens |
| :---: | :--- | :--- |
| **`-11`** | `Read Timeout` | Server accepted the request but stopped sending bytes before `timeoutMs` elapsed (`HTTPC_ERROR_READ_TIMEOUT`). |
| **`-1`** | `Connection Refused` | Host unreachable, wrong port, or TCP/TLS handshake failed (check `getTlsErrorHint()` on HTTPS). |
| **`-5`** | `Connection Lost` | TCP connection closed unexpectedly mid-response. |
| **`408`** | `Request Timeout` | The server timed out waiting for the ESP32 to finish sending the request. |
| **`504`** | `Gateway Timeout` | An upstream proxy/gateway timed out waiting for the backend API. |

---

## How Timeouts, Retries, and Callbacks Actually Work

- **`setTimeout(uint16_t timeoutMs)`** defaults to **`60000` ms** (60 seconds). Because the parameter is `uint16_t`, the maximum value is **`65535` ms**.
- **`.retry(maxRetry)` / `setMaxRetry(maxRetry)`** defaults to **`1` retry** (2 total attempts). **Retries only trigger when `code < 0`** (client/transport errors like `-11` or `-5`), never on HTTP `408`/`504`.
  - Total worst-case blocking time is roughly `(1 + maxRetry) × timeoutMs`. With `timeout(30000)` and `retry(2)`, one failing call can block your task for up to **~90 seconds**.
- **Callbacks execute synchronously** inside `RestRequest::~RestRequest()` **after** `http.end()`. Any `delay()`, heavy I/O, or nested HTTP call inside `onSuccess`, `onError`, or `onResponse` delays return to `loop()`.

---

## Diagnostic Sketch: Timeout, Retry & Observability Metrics

Use `onObservability()` alongside `onError()` to see the exact `totalTimeMs`, `ttfbMs`, `retries`, and heap delta for every request:

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

ESP32HTTPClient client("https://httpbin.org");

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  client.onObservability([](const ObservabilityMetrics& m) {
    Serial.printf("[Metrics] total=%lums ttfb=%lums retries=%d rx=%uB heap=%u->%u\n",
                  m.totalTimeMs, m.ttfbMs, m.retries,
                  (unsigned)m.rxBytes, m.freeHeapBefore, m.freeHeapAfter);
  });

  client.setTimeout(5000); // 5s per attempt
  client.setMaxRetry(1);   // Max 2 attempts (~10s worst case)
}

void loop() {
  // httpbin /delay/8 waits 8s -> triggers -11 Read Timeout with 5s timeout
  client.get("/delay/8")
        .timeout(5000)
        .retry(1)
        .onError([](int code, const char* msg) {
          // Keep callbacks short and non-blocking!
          Serial.printf("Request error (%d): %s\n", code, msg);
        })
        .onSuccess([](int code) {
          Serial.printf("Request OK: HTTP %d\n", code);
        });

  delay(15000);
}
```

**Expected Serial Output:**

```text
Request error (-11): Read Timeout
[Metrics] total=10420ms ttfb=10420ms retries=1 rx=0B heap=234120->234120
```

*(Exact millisecond and heap numbers will vary with network latency and board.)*

---

## Cause → Diagnosis → Fix Checklist

| Cause | How to Diagnose | How to Fix |
| :--- | :--- | :--- |
| **Slow API / LLM endpoint** | `code == -11` and `ttfbMs ≈ timeoutMs` | Increase per-request timeout (e.g., `.timeout(30000)` for LLM APIs). |
| **Retry multiplier blocking too long** | `retries > 0` and `totalTimeMs ≈ (1 + retries) × timeoutMs` | Lower `.retry(0)` or tighten `.timeout(...)` so worst-case wait stays under your watchdog/task limit. |
| **Blocking work inside callback** | Request succeeded, but `loop()` or external caller times out | Set a flag/copy data inside `onSuccess`/`onError` and run heavy work in `loop()` after the request returns. |
| **Stale Keep-Alive socket** | First request succeeds; later request hangs and returns `-5` or `-11` | Call `client.end()` before long idle periods (`delay()`, deep sleep) so the next call opens a fresh socket. |
| **Weak WiFi / TLS stall** | High `ttfbMs` and intermittent `-1`/`-11` | Log `WiFi.RSSI()`, check firewall/DNS, and verify TLS errors via `client.getTlsErrorHint()`. |

---

## Next Steps

- [Callbacks & Error Handling Example](../examples/callbacks-and-errors.md)
- [ESP32 HTTPS Request Tutorial](esp32-https-request.md)
- [FAQ & Troubleshooting](../faq.md)
