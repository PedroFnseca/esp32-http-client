---
title: "ESP32 JSON Parse Tutorial: Read JSON Without ArduinoJson"
description: "Learn how to parse and deserialize JSON on ESP32 without ArduinoJson. Complete examples for nested objects, arrays, C++ structs, POST JSON, and HTTPS."
keywords: "esp32 json parse, esp32 json library, esp32 json deserialize, esp32 json post, parse nested json esp32, parse json array esp32, zero heap json esp32"
tags:
  - guide
  - json
  - rest
  - tutorial
---

# ESP32 JSON Parse Tutorial: Read and Deserialize API Responses

[:material-download: Install ESP32-HTTP-Client](../getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: GitHub Repository](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

With **ESP32-HTTP-Client**, you parse and deserialize JSON responses **directly from the HTTP stream into C++ variables and structs** using dot notation — no `http.getString()`, no `DynamicJsonDocument`, and no `ArduinoJson` dependency.

In the library's documented benchmark (100 consecutive HTTPS GET requests to `jsonplaceholder.typicode.com/users` on a real ESP32), this streaming approach allocated **~15 bytes of heap per request** compared to **~58.2 KB** with `HTTPClient + ArduinoJson`.

---

## Quick Answer: Complete Sketch to Parse JSON on ESP32

This sketch connects to WiFi, calls a real HTTPS JSON API, and extracts simple fields, nested objects, and array elements straight into pre-allocated variables:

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
  int userId = 0;
  char name[64] = {0};
  char city[64] = {0};
  char lat[24] = {0};

  client.get("/users/1")
        .getBody("id", &userId)
        .getBody("name", name, sizeof(name))
        .getBody("address.city", city, sizeof(city))
        .getBody("address.geo.lat", lat, sizeof(lat));

  if (client.isSuccess()) {
    Serial.printf("ID   : %d\n", userId);
    Serial.printf("Name : %s\n", name);
    Serial.printf("City : %s\n", city);
    Serial.printf("Lat  : %s\n", lat);
  } else {
    Serial.printf("HTTP %d: %s\n",
                  client.getStatusCode(),
                  client.getErrorMessage().c_str());
  }

  delay(15000);
}
```

**Expected Serial Output:**

```text
Connected to WiFi
ID   : 1
Name : Leanne Graham
City : Gwenborough
Lat  : -37.3159
```

!!! tip "Add Root CA validation in production"
    The snippet above uses default TLS without a pinned Root CA so you can run it quickly. For production HTTPS with `setCACert()` and NTP time sync, see the [ESP32 HTTPS Request Tutorial](esp32-https-request.md).

---

## 1. Parse Simple JSON Fields (Primitives)

Bind JSON keys directly to C++ types with `.getBody(key, pointer)`. Supported primitive targets are `int*`, `long*`, `float*`, `double*`, `bool*`, `char*` (with `size_t` or fixed `char[N]`), and `String*`.

```cpp
int id = 0;
long timestamp = 0;
float temperature = 0.0f;
double voltage = 0.0;
bool active = false;
char status[32] = {0};

client.get("/sensor/latest")
      .getBody("id", &id)
      .getBody("timestamp", &timestamp)
      .getBody("temperature", &temperature)
      .getBody("voltage", &voltage)
      .getBody("active", &active)
      .getBody("status", status, sizeof(status));
```

Prefer fixed `char[N]` buffers over `String` for short text fields to avoid dynamic heap allocations. If a JSON number uses scientific notation (for example, `6.02e+2` or `-2.5E-3`), `float*` and `double*` bindings parse it automatically.

---

## 2. Parse Nested JSON Objects with Dot Notation

Separate object levels with a dot (`.`). The streaming parser descends only into branches that match one of your registered bindings and skips everything else byte by byte.

Given this response from `GET /users/1`:

```json
{
  "id": 1,
  "address": {
    "street": "Kulas Light",
    "city": "Gwenborough",
    "geo": {
      "lat": "-37.3159",
      "lng": "81.1496"
    }
  }
}
```

Extract deep values in a single HTTP pass:

```cpp
char street[64] = {0};
char city[64] = {0};
char lat[24] = {0};
char lng[24] = {0};

client.get("/users/1")
      .getBody("address.street", street, sizeof(street))
      .getBody("address.city", city, sizeof(city))
      .getBody("address.geo.lat", lat, sizeof(lat))
      .getBody("address.geo.lng", lng, sizeof(lng));
```

For a focused runnable sketch, see [Parse Nested JSON on ESP32](../examples/nested-json.md).

---

## 3. Parse and Filter JSON Arrays

Use zero-based numeric segments to address elements inside a JSON array:

```cpp
char firstName[64] = {0};
char secondCity[64] = {0};

client.get("/users")
      .getBody("0.name", firstName, sizeof(firstName))
      .getBody("1.address.city", secondCity, sizeof(secondCity));
```

When you do not know the element index ahead of time, filter objects inside an array with `.filterArray(field, arrayPath)`, `.equals(...)` / `.notEquals(...)`, and `.collect(...)`:

```cpp
struct MatchedUser {
  int id = 0;
  char name[64] = {0};

  REST_JSON_MAP(
    REST_FIELD(id),
    REST_FIELD(name)
  )
};

std::vector<MatchedUser> matches;

client.get("/users")
      .filterArray("username", "")
      .equals("Bret")
      .collect(&matches);

if (client.isSuccess() && !matches.empty()) {
  Serial.printf("Found #%d: %s\n", matches[0].id, matches[0].name);
}
```

You can also capture an entire element or array into a raw `String` with `.getBody("", &rawJson)` or `.getBody("1", &secondUserJson)`. See [Parse JSON Arrays by Index on ESP32](../examples/array-json.md) and [Capture Raw JSON Objects and Arrays on ESP32](../examples/raw-json.md).

---

## 4. Deserialize JSON into C++ Structs

Define `REST_JSON_MAP` inside a `struct` to map JSON keys bidirectionally — no boilerplate `getBody()` lines per field:

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

struct Todo {
  int id = 0;
  int userId = 0;
  char title[64] = {0};
  bool completed = false;

  REST_JSON_MAP(
    REST_FIELD(id),
    REST_FIELD(userId),
    REST_FIELD(title),
    REST_FIELD(completed)
  )
};

ESP32HTTPClient client("https://jsonplaceholder.typicode.com");

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  // 1. Deserialize straight from HTTP response stream
  Todo todo;
  client.get("/todos/1").getBody(&todo);

  if (client.isSuccess()) {
    Serial.printf("HTTP -> #%d: %s (done=%s)\n",
                  todo.id, todo.title, todo.completed ? "true" : "false");
  }

  // 2. Deserialize a standalone JSON string offline
  const char* localJson = "{\"id\":7,\"userId\":2,\"title\":\"Check sensor\",\"completed\":true}";
  Todo parsed;
  ESP32HTTPClient::fromJson(localJson, &parsed);
  Serial.printf("Local -> #%d: %s\n", parsed.id, parsed.title);

  // 3. Serialize struct back to JSON string
  String serialized = ESP32HTTPClient::toJson(parsed);
  Serial.println(serialized);
}

void loop() {}
```

**Expected Serial Output:**

```text
HTTP -> #1: delectus aut autem (done=false)
Local -> #7: Check sensor
{"id":7,"userId":2,"title":"Check sensor","completed":true}
```

Use `REST_FIELD_NAMED("snake_case", camelCase)` when JSON key names differ from your C++ struct members, or `REST_JSON_MAP_EXT(Type, ...)` for structs you cannot modify. More details in [Deserialize JSON into C++ Structs on ESP32](../examples/struct-json.md).

---

## 5. Send POST JSON and Parse the Response

Chain `.body(key, value)` (or `.body(mappedStruct)`) with `.getBody(...)` to send JSON and read the server's JSON reply in a single statement:

```cpp
int createdId = 0;
char savedTitle[64] = {0};

client.post("/todos")
      .body("userId", 1)
      .body("title", "Read DHT22")
      .body("completed", false)
      .getBody("id", &createdId)
      .getBody("title", savedTitle, sizeof(savedTitle));
```

For periodic sensor uploads, local vs. cloud endpoints, and Bearer authentication, read the full [ESP32 POST JSON Tutorial](esp32-post-json.md).

---

## 6. Parse JSON Over Validated HTTPS

Before making validated `https://` requests, synchronize the ESP32 clock via NTP (`configTime`) and configure a Root CA with `setCACert()` (or a CA bundle with `setCACertBundle()`):

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// Replace with the Root CA PEM obtained via:
// openssl s_client -showcerts -servername api.example.com -connect api.example.com:443 </dev/null
static const char* ROOT_CA_PEM =
  "-----BEGIN CERTIFICATE-----\n"
  "...\n"
  "-----END CERTIFICATE-----\n";

ESP32HTTPClient client("https://api.example.com");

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
  client.requireValidatedTls(true);

  float temp = 0.0f;
  client.get("/sensor/1").getBody("temperature", &temp);
  if (client.isSuccess()) {
    Serial.printf("Temp: %.2f C\n", temp);
  } else {
    Serial.printf("Error (%d): %s\n",
                  client.getStatusCode(),
                  client.getErrorMessage().c_str());
  }
  client.end();
}

void loop() {}
```

See the [ESP32 HTTPS Request Tutorial](esp32-https-request.md) for CA bundles, mTLS, `setInsecure()` risks, and mbedTLS error diagnostics.

---

## Common JSON Parsing Errors & Fixes

| Symptom / Error | Cause | How to Fix |
| :--- | :--- | :--- |
| **Variable keeps its initial value** | Key is missing, misspelled, wrong nesting path, or `Content-Type`/body is not valid JSON. | Always initialize variables (`= 0`, `= {0}`). Verify exact key spelling and dot path (arrays are 0-based). |
| **Numeric field becomes `0` or string becomes `""`** | JSON value is `null`. | By design, `null` resets `int`/`long`/`float`/`double` to `0`, `bool` to `false`, and `char[]`/`String` to empty. |
| **Wrong type (e.g., string `"42"` into `int*` or `"abc"` into `int*`)** | Server returned a quoted string or non-numeric value. | Numeric strings are parsed with `atoi`/`strtof`; non-numeric text evaluates to `0`. Bind to `char[]` if the format varies. |
| **Text is cut off mid-word** | `char[N]` buffer is too small for the string value. | Increase `N` (one byte is reserved for the null terminator `\0`). `String*` targets use a 256-byte temporary buffer for primitive strings. |
| **Request fails with `-11` (`Read Timeout`)** | Server took longer than `setTimeout()` or stalled mid-stream. | Increase timeout with `.timeout(15000)` or `client.setTimeout(15000)`. See [Timeout & Callback Errors](esp32-http-timeout-callback-errors.md). |
| **Heap drops / fragments with `getBody("", &raw)`** | Raw `String` capture buffers the whole JSON payload on the heap character by character. | Use typed `.getBody("path", ...)` or struct bindings instead. Reserve raw `String` capture for small payloads (< a few KB). |

---

## ESP32-HTTP-Client vs. ArduinoJson (Honest Summary)

In the repository's documented benchmark (**100 consecutive HTTPS GET requests** to `https://jsonplaceholder.typicode.com/users` on a real ESP32, source in [`bench/`](https://github.com/PedroFnseca/esp32-http-client/tree/main/bench)):

| Metric | Standard (`HTTPClient + ArduinoJson`) | `ESP32-HTTP-Client` |
| :--- | :---: | :---: |
| **Heap allocation per request** | ~58.2 KB | **~15 bytes** |
| **Avg. RAM footprint** | 34.2% | **24.3%** |
| **Minimum free heap** | 114.3 KB | **128.6 KB** |
| **Avg. execution time** | ~750 ms | **~59 ms** |

**When to choose `ESP32-HTTP-Client`:** You are fetching or posting JSON over HTTP/HTTPS and know the fields you want in advance — especially on memory-constrained ESP32 boards doing frequent polling.

**When to choose `ArduinoJson`:** You are parsing offline JSON (LittleFS, SD card, Serial, BLE), traversing completely unknown/dynamic schemas, mutating a JSON document in memory, or constructing deeply nested outgoing JSON trees (like multi-message LLM chat arrays).

Read the full breakdown and benchmark methodology (including Keep-Alive and parsing scope differences) in [ESP32-HTTP-Client vs HTTPClient + ArduinoJson](esp32-httpclient-vs-arduinojson.md).

---

## Frequently Asked Questions (FAQ)

### Does ESP32-HTTP-Client require ArduinoJson?
No. The library has **zero external dependencies** and includes its own streaming JSON parser (`BufferedStreamReader` + `RestRequest::parseJsonWithBindings`).

### How does the library avoid heap fragmentation when parsing large JSON responses?
Instead of calling `http.getString()` and allocating a DOM tree in RAM, it reads the socket stream byte by byte and writes matched fields directly into your pre-declared variables or structs, skipping unmatched objects and arrays.

### What happens if the server returns fields my code does not bind?
They are skipped safely during streaming without allocating memory or causing errors.

### Can I parse JSON responses that use `Transfer-Encoding: chunked`?
Yes. `BufferedStreamReader` detects chunked transfer encoding (`http.getSize() == -1`) and decodes chunks on the fly.

### Can I combine ESP32-HTTP-Client with ArduinoJson?
Yes. Capture a raw object or sub-array with `.getBody("key", &rawString)` and pass `rawString` to `deserializeJson()` when you specifically need dynamic DOM inspection.

### How do I install ESP32-HTTP-Client in Arduino IDE or PlatformIO?
Search for **ESP32-HTTP-Client** in the Arduino Library Manager or add `PedroFnseca/ESP32-HTTP-Client@^1.10.0` to `lib_deps` in `platformio.ini`. Follow the [Installation Guide](../getting-started/installation.md).

---

## Next Steps

- [ESP32 POST JSON Tutorial: Send Sensor Data to a Server](esp32-post-json.md)
- [ESP32 HTTPS Request Tutorial: With and Without Certificate](esp32-https-request.md)
- [ESP32 REST API Client: JSON, JWT & Bearer Auth](esp32-rest-api-client.md)
- [Parse Nested JSON on ESP32](../examples/nested-json.md) | [Parse JSON Arrays](../examples/array-json.md) | [Struct Mapping](../examples/struct-json.md) | [Raw JSON](../examples/raw-json.md)
