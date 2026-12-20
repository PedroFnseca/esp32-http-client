---
title: "ESP32 POST JSON Tutorial: Send Sensor Data to a Server"
description: "Send JSON payloads with HTTP POST on ESP32. Compilable examples for sensor telemetry, reading responses, local LAN and cloud HTTPS servers, and Bearer auth."
keywords: "esp32 post json, esp32 send sensor data to server, esp32 http post json example, arduino esp32 post json, esp32 rest post telemetry"
tags:
  - guide
  - post
  - json
  - iot
---

# ESP32 POST JSON Tutorial: Send Sensor Data to a Server

[:material-download: Install ESP32-HTTP-Client](../getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: GitHub Repository](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

To **send JSON data via HTTP POST on ESP32**, chain `.body(key, value)` calls on `client.post(path)` and bind the server's JSON response directly with `.getBody(...)`. `ESP32-HTTP-Client` sets `Content-Type: application/json` automatically and parses the response straight into your C++ variables without allocating a JSON document.

---

## Quick Answer: Complete ESP32 POST JSON Sketch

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
    Serial.print(".");
  }
  Serial.println("\nConnected to WiFi");
}

void loop() {
  int createdId = 0;
  char echoedTitle[64] = {0};

  // Sends: {"userId":1,"title":"esp32-temp-24.5","completed":false}
  client.post("/todos")
        .body("userId", 1)
        .body("title", "esp32-temp-24.5")
        .body("completed", false)
        .getBody("id", &createdId)
        .getBody("title", echoedTitle, sizeof(echoedTitle));

  if (client.isSuccess()) {
    Serial.printf("POST HTTP %d -> ID: %d | Title: %s\n",
                  client.getStatusCode(), createdId, echoedTitle);
  } else {
    Serial.printf("POST failed (%d): %s\n",
                  client.getStatusCode(),
                  client.getErrorMessage().c_str());
  }

  delay(15000);
}
```

**Expected Serial Output:**

```text
Connected to WiFi
POST HTTP 201 -> ID: 201 | Title: esp32-temp-24.5
```

---

## 1. Periodic Sensor Telemetry with a Mapped C++ Struct

For structured payloads (temperature, humidity, battery voltage, device ID), map a `struct` with `REST_JSON_MAP` and pass it directly to `.body(reading)`. Combine it with a non-blocking `millis()` timer and `.retry(0)` when you want to avoid duplicate records on transient network drops:

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
const char* apiToken = "YOUR_DEVICE_TOKEN"; // Keep out of git in real projects

struct SensorReading {
  char device[24] = {0};
  float temperature = 0.0f;
  float humidity = 0.0f;
  int rssi = 0;
  bool online = true;

  REST_JSON_MAP(
    REST_FIELD(device),
    REST_FIELD(temperature),
    REST_FIELD(humidity),
    REST_FIELD(rssi),
    REST_FIELD(online)
  )
};

// Local LAN server (no TLS heap overhead):
ESP32HTTPClient client("http://192.168.1.50", 8080);

unsigned long lastSendMs = 0;
const unsigned long sendIntervalMs = 30000;

float readTemperature() { return 24.6f; } // Replace with BME280/DHT22 read
float readHumidity()    { return 58.2f; }

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  client.bearer(apiToken);
  client.setTimeout(10000);
}

void loop() {
  if (millis() - lastSendMs < sendIntervalMs) {
    return;
  }
  lastSendMs = millis();

  SensorReading reading;
  strncpy(reading.device, "esp32-lab-01", sizeof(reading.device) - 1);
  reading.temperature = readTemperature();
  reading.humidity    = readHumidity();
  reading.rssi        = WiFi.RSSI();
  reading.online      = true;

  int recordId = 0;
  char status[24] = {0};

  client.post("/api/v1/telemetry")
        .retry(0) // Avoid duplicate inserts on non-idempotent POST
        .body(reading)
        .getBody("id", &recordId)
        .getBody("status", status, sizeof(status));

  if (client.isSuccess()) {
    Serial.printf("Saved #%d (%s)\n", recordId, status);
  } else {
    Serial.printf("Upload error (%d): %s\n",
                  client.getStatusCode(),
                  client.getErrorMessage().c_str());
  }
}
```

**Expected Serial Output (against a compatible server returning `{"id":42,"status":"ok"}`):**

```text
Saved #42 (ok)
```

---

## 2. Local LAN Server vs. Cloud HTTPS Server

| Target | Constructor | TLS / Memory Notes |
| :--- | :--- | :--- |
| **Local LAN (Node.js, FastAPI, Home Assistant)** | `ESP32HTTPClient("http://192.168.1.50", 8080)` | Plain HTTP — zero TLS heap overhead (~45 KB saved). |
| **Cloud HTTPS API** | `ESP32HTTPClient("https://api.example.com")` | Call `configTime(...)` for NTP, `client.setCACert(ROOT_CA_PEM)`, and `client.requireValidatedTls(true)`. Call `client.end()` before deep sleep. |

For validated TLS setup and Root CA extraction, see the [ESP32 HTTPS Request Tutorial](esp32-https-request.md).

---

## 3. Authenticating POST Requests with Bearer Token

`client.bearer(token)` attaches `Authorization: Bearer <token>` to every request sent by that client instance. You can also use `client.apiKey("X-API-Key", key)` or `client.basic(user, password)`.

!!! warning "Avoid committing real tokens"
    Store WiFi passwords and API tokens in a git-ignored `secrets.h` header during development, or provision them via NVS in deployed devices.

---

## 4. Common POST JSON Errors & Fixes

| Code | Meaning | Typical Cause & Fix |
| :--- | :--- | :--- |
| **`400`** | Bad Request | Server rejected a field name or value type. Check JSON keys, avoid unescaped quotes inside string values, and verify the payload with `ESP32HTTPClient::toJson(reading)`. |
| **`401`** | Unauthorized | Missing, expired, or invalid Bearer/API key header. Refresh the token before retrying. |
| **`415`** | Unsupported Media Type | Endpoint expects a different `Content-Type` (default is `application/json`). Override with `client.setContentType(...)` if needed. |
| **`-1`** | Connection Refused | Wrong IP/port, firewall blocking port `8080`, or server bound only to `127.0.0.1` instead of `0.0.0.0`. |
| **`-3`** | Send Payload Failed | Socket closed while writing the request body. Check server max body size and WiFi stability. |
| **`-11`** | Read Timeout | Server accepted the connection but did not reply within `setTimeout()`. Increase timeout or verify backend speed. |

---

## Next Steps

- [ESP32 JSON Parse Tutorial: Read JSON Without ArduinoJson](esp32-json-parse.md)
- [ESP32 HTTPS Request Tutorial: With and Without Certificate](esp32-https-request.md)
- [ESP32 REST API Client Example: JSON, JWT & Bearer Auth](esp32-rest-api-client.md)
- [Deserialize JSON into C++ Structs on ESP32](../examples/struct-json.md)
