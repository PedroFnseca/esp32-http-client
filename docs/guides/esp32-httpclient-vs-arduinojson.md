---
title: "ESP32-HTTP-Client vs HTTPClient + ArduinoJson: Honest Guide"
description: "Compare ESP32-HTTP-Client vs HTTPClient + ArduinoJson on ESP32: documented heap and speed benchmarks, code verbosity, TLS memory, and when to choose each."
keywords: "esp32 httpclient vs arduinojson, esp32 json library comparison, arduinojson alternative esp32, zero heap json esp32 benchmark"
tags:
  - guide
  - comparison
  - performance
  - json
---

# ESP32-HTTP-Client vs HTTPClient + ArduinoJson

[:material-download: Install ESP32-HTTP-Client](../getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: GitHub Repository](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

Both **ESP32-HTTP-Client** and **`HTTPClient + ArduinoJson`** are solid tools for ESP32 firmware — they solve different parts of the problem. This page compares documented numbers, code ergonomics, trade-offs, and **when ArduinoJson is still the better choice**.

---

## TL;DR: Which Should You Choose?

| Use Case | Better Choice | Why |
| :--- | :--- | :--- |
| Reading known fields from HTTP/HTTPS JSON APIs | **ESP32-HTTP-Client** | Streams directly from socket to C++ variables (~15 B heap per request, Keep-Alive built in). |
| Frequent polling over HTTPS on tight RAM | **ESP32-HTTP-Client** | Reuses TLS session automatically and skips full-body buffering. |
| Calling REST, SOAP 1.1/1.2, GraphQL, and JSON-RPC from one client | **ESP32-HTTP-Client** | Unified client core with streaming parsers for all four protocols. |
| Parsing JSON from LittleFS, SD card, Serial, MQTT, or BLE | **ArduinoJson** | `ESP32-HTTP-Client` is an HTTP client (only `fromJson()` exists for mapped flat structs). |
| Dynamic/unknown schemas or mutating JSON trees in RAM | **ArduinoJson** | Full DOM API for inspecting arbitrary keys, nested arrays, and modifying documents. |
| Building deeply nested outgoing JSON payloads (e.g., chat `messages[]`) | **ArduinoJson** | `RestRequest::body()` only builds flat key/value objects or mapped flat structs. |

---

## Documented Benchmark & Transparent Methodology

All figures below come directly from the repository's [`bench/`](https://github.com/PedroFnseca/esp32-http-client/tree/main/bench) sketches and [`docs/performance.md`](../performance.md):

- **Target:** `https://jsonplaceholder.typicode.com/users` (100 consecutive HTTPS GET requests on a real ESP32 with WiFi pre-connected).
- **Important methodology difference:**
  - `bench_httpclient_arduinojson.ino` creates a fresh `WiFiClientSecure` (`setInsecure()`) + `HTTPClient` on each request, buffers the entire response with `http.getString()`, allocates `DynamicJsonDocument doc(16384)`, and loops over all 10 users in the array.
  - `bench_esp32_http_client.ino` reuses the persistent Keep-Alive TLS session across requests and binds targeted fields (`0.id`, `0.name`, `0.address.*`, `0.company.*`) straight from the network stream into static `char[]` buffers without allocating a document or response `String`.

| Metric | `HTTPClient + ArduinoJson` (documented sketch) | `ESP32-HTTP-Client` (documented sketch) |
| :--- | :---: | :---: |
| **Heap allocation per request** | ~58.2 KB | **~15 bytes** |
| **Avg. RAM footprint** | 34.2% | **24.3%** |
| **Minimum free heap** | 114.3 KB | **128.6 KB** |
| **Avg. execution time** | ~750 ms | **~59 ms** |
| **Active TLS buffers (while open)** | Allocated & freed each request | **~45 KB** (freed by `client.end()`) |
| **External dependencies** | `ArduinoJson` | **None** |

> Because Keep-Alive avoids repeating the full TLS handshake (~700–800 ms on WiFi) and streaming skips `getString()` + DOM allocation, the speed and heap gaps are largest on **repeated requests to the same HTTPS host** when extracting a subset of fields. If you only need a single cold request once per hour, or you must parse every object of a large dynamic array into RAM, the difference will be smaller.

---

## Code Comparison

=== "ESP32-HTTP-Client"

    ```cpp
    char city[32] = {0};
    char name[64] = {0};

    client.get("/users/1")
          .getBody("name", name, sizeof(name))
          .getBody("address.city", city, sizeof(city));
    ```

=== "HTTPClient + ArduinoJson (v6 style from bench/)"

    ```cpp
    HTTPClient http;
    http.begin(tls, "https://jsonplaceholder.typicode.com/users/1");
    int code = http.GET();
    if (code == 200) {
      DynamicJsonDocument doc(4096);
      String payload = http.getString();
      if (!deserializeJson(doc, payload)) {
        strlcpy(name, doc["name"] | "", sizeof(name));
        strlcpy(city, doc["address"]["city"] | "", sizeof(city));
      }
    }
    http.end();
    ```

---

## Using Both Together

You do not have to pick exclusively. If an API mostly uses simple fields except for one dynamic sub-object, stream the simple fields with `ESP32-HTTP-Client` and capture only that sub-object into a `String` for `ArduinoJson`:

```cpp
String metadataRaw;
int deviceId = 0;

client.get("/device/info")
      .getBody("id", &deviceId)
      .getBody("metadata", &metadataRaw);
// Pass metadataRaw to ArduinoJson's deserializeJson() only for the dynamic section
```

---

## Related Documentation

- [Performance & Memory Benchmarks](../performance.md)
- [ESP32 JSON Parse Tutorial: Read JSON Without ArduinoJson](esp32-json-parse.md)
- [ESP32-HTTP-Client Home](../index.md)
- [Install ESP32-HTTP-Client](../getting-started/installation.md)
