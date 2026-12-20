---
title: "ESP32 REST API Client Example: JSON, JWT & Bearer Auth"
description: "Complete ESP32 REST API client tutorial with GET, POST, PUT, PATCH, DELETE, direct JSON binding, JWT Bearer token login and refresh, Basic Auth, and API keys."
keywords: "esp32 rest api client, esp32 rest api client example, esp32 jwt authentication, esp32 bearer token, esp32 api authentication json, arduino esp32 rest client"
tags:
  - guide
  - rest
  - auth
  - jwt
---

# ESP32 REST API Client Example with JSON and JWT Authentication

[:material-download: Install ESP32-HTTP-Client](../getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: GitHub Repository](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

`ESP32-HTTP-Client` gives you a complete **ESP32 REST API client** with fluent verbs (`get`, `post`, `put`, `patch`, `del`), URL path/query builders, zero-copy JSON binding, and built-in authentication helpers (`bearer`, `basic`, `apiKey`, `cookie`).

---

## Quick Answer: Complete REST + JWT Bearer Login Sketch

This sketch logs in with `POST /auth/login`, extracts the `access_token` directly into a `char` buffer, sets `client.bearer(token)`, and performs authenticated `GET`, `PATCH`, and `DELETE` calls with a `401 Unauthorized` refresh flow:

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// Store credentials in a git-ignored secrets.h or NVS in real projects
const char* apiUser  = "YOUR_API_USER";
const char* apiPass  = "YOUR_API_PASS";

ESP32HTTPClient client("https://api.example.com");
char jwtToken[248] = {0};

bool loginAndStoreToken() {
  jwtToken[0] = '\0';

  client.post("/auth/login")
        .body("username", apiUser)
        .body("password", apiPass)
        .getBody("access_token", jwtToken, sizeof(jwtToken));

  if (client.isSuccess() && jwtToken[0] != '\0') {
    client.bearer(jwtToken);
    return true;
  }

  Serial.printf("Login failed (%d): %s\n",
                client.getStatusCode(),
                client.getErrorMessage().c_str());
  return false;
}

void fetchDeviceConfig(int deviceId) {
  int intervalSec = 0;
  char mode[24] = {0};

  client.get("/devices/{id}/config")
        .path("id", deviceId)
        .query("format", "compact")
        .getBody("interval_sec", &intervalSec)
        .getBody("mode", mode, sizeof(mode));

  if (client.getStatusCode() == 401) {
    Serial.println("Token expired (401), refreshing...");
    if (loginAndStoreToken()) {
      client.get("/devices/{id}/config")
            .path("id", deviceId)
            .query("format", "compact")
            .getBody("interval_sec", &intervalSec)
            .getBody("mode", mode, sizeof(mode));
    }
  }

  if (client.isSuccess()) {
    Serial.printf("Config -> interval=%ds, mode=%s\n", intervalSec, mode);
  } else {
    Serial.printf("GET failed (%d): %s\n",
                  client.getStatusCode(),
                  client.getErrorMessage().c_str());
  }
}

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  // In production, call configTime() and client.setCACert(ROOT_CA_PEM) here.
  client.setTimeout(10000);

  if (loginAndStoreToken()) {
    fetchDeviceConfig(42);

    // Update a resource (PATCH)
    client.patch("/devices/{id}")
          .path("id", 42)
          .body("mode", "active");

    // Delete a resource (DELETE)
    client.del("/devices/{id}/alerts/old")
          .path("id", 42);
  }

  client.end();
}

void loop() {}
```

**Expected Serial Output (against a compatible REST/JWT API):**

```text
Config -> interval=60s, mode=active
```

---

## Authentication Methods Supported

Every helper below stores a persistent header on the `ESP32HTTPClient` instance and sends it on all subsequent requests:

| Method | Header Sent | Typical Use Case |
| :--- | :--- | :--- |
| `client.bearer(token)` | `Authorization: Bearer <token>` | JWT / OAuth2 access tokens |
| `client.basic(user, pass)` | `Authorization: Basic <base64>` | Username + password (auto Base64-encoded) |
| `client.apiKey(name, key)` | `<name>: <key>` | Custom key headers (e.g., `X-API-Key`) |
| `client.cookie(name, val)` | `Cookie: <name>=<val>` | Session cookies (chainable for multiple cookies) |
| `client.setHeader(name, val)` | `<name>: <val>` | Any custom persistent HTTP header |

!!! warning "JWT & header length limit (256 bytes)"
    Internally, `HttpHeader::value` is a fixed `256`-byte array (`255` chars + null terminator), and `bearer()` prepends `"Bearer "` (7 bytes). That means **`client.bearer()` supports tokens up to ~248 characters**. If your identity provider issues longer RS256/ES256 JWTs, issue compact HS256 tokens, short opaque API tokens, or exchange the JWT at a lightweight API gateway.

---

## Path Parameters, Query Parameters & CRUD Verbs

- **Path placeholders:** `.path("id", 42)` replaces `{id}` inside `"/devices/{id}"`.
- **Query string:** `.query("page", 2).query("limit", 10)` appends `?page=2&limit=10`.
- **HTTP verbs:** `client.get()`, `client.post()`, `client.put()` (alias `client.update()`), `client.patch()`, and `client.del()`.

---

## Security Checklist for Authenticated ESP32 REST Clients

1. **Always validate TLS certificates** with `setCACert()` or `setCACertBundle()` and NTP clock sync before sending Bearer tokens or passwords — never combine real credentials with `setInsecure()`. See the [ESP32 HTTPS Request Tutorial](esp32-https-request.md).
2. **Never commit credentials or JWT secrets** to version control; use a git-ignored `secrets.h` locally or NVS provisioning in production.
3. **Handle `401 Unauthorized` gracefully** by re-authenticating once before retrying (never loop indefinitely on bad credentials).

---

## Next Steps

- [Authentication Helpers Example](../examples/auth-helpers.md)
- [CRUD Operations Example](../examples/crud-operations.md)
- [ESP32 JSON Parse Tutorial](esp32-json-parse.md)
- [ESP32 POST JSON Tutorial](esp32-post-json.md)
- [ESP32 HTTPS Request Tutorial](esp32-https-request.md)
