---
title: ESP32 HTTP Authentication Example (Bearer JWT, Basic Auth & API Key)
description: Complete example for authenticating ESP32 REST API requests using Bearer tokens, HTTP Basic Auth, and API Key headers.
keywords: ESP32 HTTP authentication, ESP32 Bearer token, ESP32 Basic Auth example, ESP32 API key header
tags:
  - example
  - auth
  - bearer
  - basic
  - api-key
---
# Authentication Helpers

[:material-download: Install ESP32-HTTP-Client](../getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: GitHub Repository](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

!!! tip "Full REST + JWT login walkthrough"
    See a complete login, `access_token` extraction, and `401` refresh flow in the [ESP32 REST API Client & JWT Auth Guide](../guides/esp32-rest-api-client.md).

Demonstrates how to authenticate requests using Bearer / JWT tokens, HTTP Basic Auth, and custom API Key headers.

**Source:** [`examples/AuthHelpers/AuthHelpers.ino`](https://github.com/PedroFnseca/esp32-http-client/blob/main/examples/AuthHelpers/AuthHelpers.ino)

---

## Overview

The client provides dedicated helpers that configure persistent authorization headers for all subsequent requests:

| Helper Method | Header Generated | Description |
| :--- | :--- | :--- |
| `client.bearer(token)` | `Authorization: Bearer <token>` | For JWT and OAuth2 Bearer tokens. |
| `client.basic(user, pass)` | `Authorization: Basic <base64>` | Automatically encodes credentials into Base64. |
| `client.apiKey(name, key)` | `<name>: <key>` | Sets any API Key header (e.g., `X-API-Key`). |
| `client.cookie(name, value)` | `Cookie: <name>=<value>` | Sets/Appends to the `Cookie` header (can be chained). |
| `client.setHeader(name, val)` | `<name>: <val>` | Sets any generic persistent HTTP header. |

---

## Full Sketch

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";

ESP32HTTPClient client("https://httpbin.org");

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
    char authHeader[128] = {0};

    // 1. Bearer Token Authentication
    Serial.println("\n--- [1] Testing Bearer Token ---");
    client.bearer("eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9.sampleToken");
    client.get("/bearer").getBody("token", authHeader, sizeof(authHeader));

    if (client.isSuccess()) {
        Serial.printf("Bearer Authenticated -> Token verified by server\n");
    }

    // 2. HTTP Basic Authentication (Username + Password)
    Serial.println("\n--- [2] Testing HTTP Basic Auth ---");
    client.basic("admin", "secret123");
    client.get("/basic-auth/admin/secret123");

    if (client.isSuccess()) {
        Serial.println("Basic Auth Success -> 200 OK");
    }

    // 3. API Key Header Authentication
    Serial.println("\n--- [3] Testing API Key Header ---");
    client.apiKey("X-API-KEY", "my-super-secret-api-key-9988");
    client.get("/headers").getBody("headers.X-Api-Key", authHeader, sizeof(authHeader));

    if (client.isSuccess()) {
        Serial.printf("API Key Sent -> Server received: %s\n", authHeader);
    }

    delay(15000);
}
```

---

## Expected Serial Output

```
Connected to WiFi

--- [1] Testing Bearer Token ---
Bearer Authenticated -> Token verified by server

--- [2] Testing HTTP Basic Auth ---
Basic Auth Success -> 200 OK

--- [3] Testing API Key Header ---
API Key Sent -> Server received: my-super-secret-api-key-9988
```

---

## Key Takeaways

- Authentication headers configured via `bearer()`, `basic()`, `apiKey()`, or `setHeader()` **persist** across all requests made by that client instance.
- `client.basic()` encodes username and password on the fly, eliminating the need for manual Base64 encoding.
