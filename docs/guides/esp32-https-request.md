---
title: "ESP32 HTTPS Request Tutorial: With and Without Certificate"
description: "Make HTTPS requests on ESP32 in Arduino and PlatformIO using setCACert, CA bundles, mTLS client certificates, or setInsecure (with risks) and TLS diagnostics."
keywords: "esp32 https client, esp32 https request without certificate, esp32 https request with certificate, esp32 https platformio, esp32 setCACert, esp32 setInsecure, esp32 mtls"
tags:
  - guide
  - https
  - tls
  - security
---

# ESP32 HTTPS Request Tutorial: With and Without Certificate

[:material-download: Install ESP32-HTTP-Client](../getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: GitHub Repository](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

Making a reliable **HTTPS request on ESP32** requires three things: choosing a certificate trust mode (`setCACert`, `setCACertBundle`, or `setInsecure`), synchronizing the system clock with NTP before validating certificates, and freeing TLS buffers with `client.end()` when idle.

`ESP32-HTTP-Client` supports both `arduino-esp32` 2.x (`WiFiClientSecure`) and 3.x (`NetworkClientSecure`) automatically, with zero extra dependencies in Arduino IDE and PlatformIO.

---

## Which HTTPS Mode Should You Use?

| Mode | Method | Flash / Heap Cost | Best For | Safe for Production? |
| :--- | :--- | :--- | :--- | :---: |
| **Root CA (recommended)** | `client.setCACert(pem)` | ~1.5–2 KB Flash, ~45 KB heap active | Fixed backend, cloud API, or single provider | **Yes** |
| **CA Bundle** | `client.setCACertBundle(buf, size)` | ~25–65 KB Flash, ~45 KB heap active | Multiple domains, CDNs, or user-configured webhooks | **Yes** |
| **Mutual TLS (mTLS)** | `client.setClientCert(cert, key)` + Root CA | ~3–5 KB Flash, ~45 KB heap active | Servers requiring client certificate identity | **Yes** |
| **Insecure (dev only)** | `client.setInsecure()` | Minimal Flash, ~45 KB heap active | Local testing with self-signed certs only | **No (MITM risk)** |

---

## 1. Validated HTTPS Request with Root CA (`setCACert`)

Always combine `setCACert()` with NTP time synchronization (`configTime`) and `requireValidatedTls(true)` so unvalidated connections fail closed instead of silently skipping verification.

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// Replace with the Root CA PEM for your target host.
// Extract it with:
//   openssl s_client -showcerts -servername jsonplaceholder.typicode.com \
//     -connect jsonplaceholder.typicode.com:443 </dev/null
// IMPORTANT: Certificates are stored by pointer; keep this static/const/PROGMEM.
static const char* ROOT_CA_PEM =
  "-----BEGIN CERTIFICATE-----\n"
  "MIIFazCCA1OgAwIBAgIRAIIQz7urnIjMvluidIT5FsAwDQYJKoZIhvcNAQELBQAw\n"
  "TzELMAkGA1UEBhMCVVMxKTAnBgNVBAoTIEludGVybmV0IFNlY3VyaXR5IFJlc2Vh\n"
  "... (paste the full Root CA PEM here) ...\n"
  "-----END CERTIFICATE-----\n";

ESP32HTTPClient client("https://jsonplaceholder.typicode.com");

void syncNtpTime() {
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  Serial.print("Syncing NTP");
  while (time(nullptr) < 1672531200) { // 2023-01-01 UTC
    delay(500);
    Serial.print(".");
  }
  Serial.println(" done!");
}

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  syncNtpTime();

  client.setCACert(ROOT_CA_PEM);
  client.requireValidatedTls(true); // Fail closed with -12 if CA is missing
}

void loop() {
  int id = 0;
  char title[64] = {0};

  client.get("/todos/1")
        .getBody("id", &id)
        .getBody("title", title, sizeof(title));

  if (client.isSuccess()) {
    Serial.printf("HTTPS OK -> Todo #%d: %s\n", id, title);
  } else {
    Serial.printf("Error (%d): %s\n",
                  client.getStatusCode(),
                  client.getErrorMessage().c_str());
    if (client.getTlsError() != 0) {
      Serial.printf("TLS -0x%04X | Hint: %s\n",
                    -client.getTlsError(),
                    client.getTlsErrorHint().c_str());
    }
  }

  // Free ~45 KB of mbedTLS buffers before sleeping or long idle delays
  client.end();
  delay(30000);
}
```

**Expected Serial Output (with a valid Root CA PEM):**

```text
Syncing NTP... done!
HTTPS OK -> Todo #1: delectus aut autem
```

### How to Extract the Right Root CA (Not the Leaf Certificate)

Run OpenSSL on your workstation to inspect the server's certificate chain:

```bash
openssl s_client -showcerts -servername api.example.com -connect api.example.com:443 </dev/null
```

Do **not** copy the first (leaf) certificate — leaf certs expire every 60–90 days. Copy the **Root CA** (the last certificate or the CA issuer such as **ISRG Root X1**, **DigiCert Global Root G2**, or **Amazon Root CA 1**).

!!! warning "Pointer lifetime & Root CA rotation"
    1. `setCACert()`, `setCACertBundle()`, and `setClientCert()` store **pointers** without copying data onto the heap. Never pass a local stack buffer that goes out of scope.
    2. Root CAs also expire or change over time (5–20 years). Ship an **OTA firmware update** path — or load the PEM from LittleFS/NVS — so deployed ESP32 devices can rotate trust anchors.

---

## 2. HTTPS Request with a CA Certificate Bundle (`setCACertBundle`)

When your firmware calls arbitrary URLs or CDN-hosted APIs (like Cloudflare or AWS CloudFront) that may rotate across different Root CAs, use `setCACertBundle(bundle, size)`.

In **PlatformIO**, embed the binary bundle generated by ESP-IDF's `gen_crt_bundle.py`:

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
board_build.embed_files =
    certs/x509_crt_bundle
build_flags =
    -DESP32HTTPCLIENT_REQUIRE_VALIDATED_TLS=1
```

Then pass the embedded symbols to `ESP32HTTPClient`:

```cpp
extern const uint8_t x509_crt_bundle_start[] asm("_binary_certs_x509_crt_bundle_start");
extern const uint8_t x509_crt_bundle_end[]   asm("_binary_certs_x509_crt_bundle_end");

void configureTls(ESP32HTTPClient& client) {
  size_t bundleSize = x509_crt_bundle_end - x509_crt_bundle_start;
  client.setCACertBundle(x509_crt_bundle_start, bundleSize);
  client.requireValidatedTls(true);
}
```

The library automatically adapts to both `setCACertBundle(bundle, size)` (core 3.x) and `setCACertBundle(bundle)` (older core variants).

---

## 3. HTTPS Request Without Certificate (`setInsecure`)

For quick local debugging against a self-signed certificate, you can disable certificate and hostname verification with `setInsecure()`:

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

ESP32HTTPClient client("https://jsonplaceholder.typicode.com");

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  // DEVELOPMENT ONLY: disables certificate and hostname validation!
  client.requireValidatedTls(false);
  client.setInsecure();

  int userId = 0;
  client.get("/todos/1").getBody("userId", &userId);

  if (client.isSuccess()) {
    Serial.printf("Insecure HTTPS OK -> userId: %d\n", userId);
  } else {
    Serial.printf("Error (%d): %s\n",
                  client.getStatusCode(),
                  client.getErrorMessage().c_str());
  }

  client.end();
}

void loop() {}
```

**Expected Serial Output:**

```text
Insecure HTTPS OK -> userId: 1
```

!!! danger "Why you must NOT ship `setInsecure()` in production"
    `setInsecure()` completely disables server certificate and hostname checks. Traffic is still encrypted, **but any attacker on the network can intercept and alter requests (Man-in-the-Middle attack)**, stealing Bearer tokens, API keys, and sensor payloads. Whenever `setInsecure()` or unconfigured default TLS is used, `ESP32-HTTP-Client` logs a warning via `log_w`.

### Enforce Fail-Closed HTTPS in PlatformIO

To guarantee no developer accidentally deploys an unvalidated HTTPS call, enable fail-closed mode globally in `platformio.ini`:

```ini
build_flags =
    -DESP32HTTPCLIENT_REQUIRE_VALIDATED_TLS=1
```

With this flag active, calling an `https://` URL without `setCACert()` or `setCACertBundle()` — or after calling `setInsecure()` — refuses the connection before opening a socket and returns **`HTTPC_ERROR_TLS_NOT_VALIDATED` (`-12`)**.

---

## 4. Mutual TLS (mTLS) with Client Certificate

If your backend or IoT gateway requires mutual authentication (both server and device present certificates), call `setClientCert(cert, key)` alongside `setCACert(rootCA)`:

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

static const char* ROOT_CA_PEM =
  "-----BEGIN CERTIFICATE-----\n...\n-----END CERTIFICATE-----\n";
static const char* CLIENT_CERT_PEM =
  "-----BEGIN CERTIFICATE-----\n...\n-----END CERTIFICATE-----\n";
static const char* CLIENT_KEY_PEM =
  "-----BEGIN PRIVATE KEY-----\n...\n-----END PRIVATE KEY-----\n";

ESP32HTTPClient client("https://mtls.example.com");

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  while (time(nullptr) < 1672531200) {
    delay(250);
  }

  client.setCACert(ROOT_CA_PEM);
  client.setClientCert(CLIENT_CERT_PEM, CLIENT_KEY_PEM);
  client.requireValidatedTls(true);

  char status[32] = {0};
  client.get("/device/status").getBody("status", status, sizeof(status));

  if (client.isSuccess()) {
    Serial.printf("mTLS OK -> %s\n", status);
  } else {
    Serial.printf("Error (%d): %s\n",
                  client.getStatusCode(),
                  client.getErrorMessage().c_str());
  }

  client.end();
}

void loop() {}
```

---

## TLS Memory Lifecycle & Keep-Alive

- **Plain `http://`:** Zero TLS allocation — the internal secure client is created lazily only when TLS is configured.
- **First `https://` handshake:** mbedTLS allocates **~45 KB** of heap for SSL contexts and TX/RX record buffers.
- **Subsequent requests (Keep-Alive):** The client reuses the active TLS session, avoiding repeat handshakes and extra heap churn.
- **Releasing RAM:** Call `client.end()` after a burst of requests or before entering deep sleep to free the ~45 KB mbedTLS buffers.

---

## Common TLS Errors & Diagnostics

When an HTTPS request fails, `client.getErrorMessage()` automatically appends the mbedTLS hex code and an actionable hint from `client.getTlsErrorHint()` (also available statically via `ESP32HTTPClient::tlsErrorToHint(tlsError, currentEpoch)`):

| mbedTLS Code / Client Code | Root Cause | Actionable Fix |
| :--- | :--- | :--- |
| **`-12`** (`HTTPC_ERROR_TLS_NOT_VALIDATED`) | Fail-closed mode blocked HTTPS without a Root CA or bundle (or with `setInsecure()`). | Call `setCACert()` or `setCACertBundle()` before sending HTTPS requests. |
| **`-0x2700`** (clock `< 2023`) | System clock is still at Unix epoch 1970 (not synced via NTP). | Call `configTime(0, 0, "pool.ntp.org", "time.nist.gov")` and wait until `time(nullptr) >= 1672531200`. |
| **`-0x2700`** (clock synced) | Expired cert, wrong Root CA, or hostname mismatch (CN/SAN). | Verify chain with `openssl s_client -showcerts`, use the domain name (not raw IP), and check expiry dates. |
| **`-0x2180`, `-0x2200`, `-0x2300`, `-0x2500`, `-0x2600`, `-0x3D00`, `-0x3E80`** | Invalid PEM/X.509/private key format or dangling pointer. | Confirm `-----BEGIN/END ...-----` headers, `\n` line breaks, null termination, and static/const lifetime. |
| **`-0x7F00`, `-0x2880`, `-0x4D80`, low `0x0010`** | Out of heap during TLS handshake (~45 KB required). | Call `client.end()` on idle clients and avoid large `String` buffers. |
| **`-0x7780`** | Fatal TLS alert from server. | Check mTLS requirement (`setClientCert`), Root CA/hostname, or supported TLS version/cipher. |
| **`-0x7280`, `-0x7880`** | Server closed connection during handshake. | Verify port, SNI hostname (domain instead of IP), or mTLS certificate. |
| **`-0x7100`, `-0x7680`** | Server requires client certificate (mTLS). | Configure `client.setClientCert(cert, key)`. |
| **`-0x6800`, low `0x004C/4E/50`** | Timeout or socket reset during handshake. | Check WiFi signal/firewall and increase timeout via `setTimeout()`. |
| **low `0x0042`, `0x0052`** | DNS or TCP connect failed before TLS handshake. | Verify hostname, DNS resolution, and port. |

---

## Next Steps

- [ESP32 JSON Parse Tutorial](esp32-json-parse.md)
- [ESP32 POST JSON Tutorial](esp32-post-json.md)
- [ESP32 MCP and LLM API Client (OpenAI, Ollama & AI APIs)](../ai-integrations.md)
- [Install ESP32-HTTP-Client](../getting-started/installation.md)
