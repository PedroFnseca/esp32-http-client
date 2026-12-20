---
title: "ESP32 MCP & LLM API Client: Call OpenAI, Ollama and AI APIs"
description: "Call OpenAI, Ollama, Gemini, and DeepSeek LLMs from ESP32 over HTTPS POST with JSON parsing, plus how ESP32-HTTP-Client fits with MCP and ESP32-MCP."
keywords: "esp32 mcp, esp32 mcp server, esp32 llm, esp32 openai, esp32 ollama, esp32 ai client, esp32 https post json ai, model context protocol esp32"
tags:
  - ai
  - mcp
  - llm
  - openai
  - ollama
  - gemini
  - deepseek
  - rest
---

# ESP32 MCP and LLM API Client: OpenAI, Ollama, and AI APIs

[:material-download: Install ESP32-HTTP-Client](getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: GitHub Repository](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

Connect an ESP32 directly to cloud **LLM APIs** (OpenAI, Google Gemini, DeepSeek) or local **Ollama** servers using HTTPS POST and streaming JSON parsing — without vendor SDKs or heavy DOM buffers. And if you are building with the **Model Context Protocol (MCP)**, this guide also explains exactly where `ESP32-HTTP-Client` fits (and where it does not).

!!! warning "Never hardcode real API keys in firmware"
    The examples below use placeholder strings (`YOUR_OPENAI_API_KEY`). **Do not commit real API keys to Git or flash cloud keys directly onto devices distributed to end users** — keys in flash can be extracted. For local experiments, place keys in a git-ignored `secrets.h` header. For production, route ESP32 requests through a backend proxy (see Section 5).

---

## 1. Call OpenAI (or OpenAI-Compatible) LLM APIs via HTTPS POST

Send a JSON POST to `https://api.openai.com/v1/responses` with `Authorization: Bearer` authentication (`client.bearer()`) and bind the generated reply straight into a fixed `char[]` buffer:

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
const char* apiKey   = "YOUR_OPENAI_API_KEY"; // Use secrets.h or a backend proxy

ESP32HTTPClient openaiClient("https://api.openai.com");

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected to WiFi");

  // In production, call configTime() and openaiClient.setCACert(ROOT_CA_PEM)
  // before making HTTPS requests (see HTTPS Request Tutorial).
  openaiClient.bearer(apiKey);
  openaiClient.setTimeout(30000); // LLM generation often takes several seconds
}

void loop() {
  char answer[512] = {0};
  int tokens = 0;

  openaiClient.post("/v1/responses")
              .body("model", "gpt-4o-mini")
              .body("input", "In 15 words or less, explain what an ESP32 is.")
              .getBody("output.0.content.0.text", answer, sizeof(answer))
              .getBody("usage.total_tokens", &tokens);

  if (openaiClient.isSuccess()) {
    Serial.printf("OpenAI (%d tokens):\n%s\n", tokens, answer);
  } else {
    Serial.printf("Error (%d): %s\n",
                  openaiClient.getStatusCode(),
                  openaiClient.getErrorMessage().c_str());
  }

  delay(60000);
}
```

**Expected Serial Output:**

```text
Connected to WiFi
OpenAI (28 tokens):
ESP32 is a low-cost microcontroller with built-in WiFi and Bluetooth for IoT projects.
```

*(Model names and exact response JSON paths depend on the provider's current API version. Check your provider's documentation if you swap `gpt-4o-mini` for another model or point `ESP32HTTPClient` at an OpenAI-compatible gateway.)*

!!! tip "Use validated TLS when sending API keys"
    Always pair `client.bearer(apiKey)` with `configTime()` + `setCACert()` or `setCACertBundle()`. Never send production API keys with `setInsecure()`. See the [ESP32 HTTPS Request Tutorial](guides/esp32-https-request.md).

---

## 2. Run a Local LLM on Your LAN with Ollama

Point `ESP32HTTPClient` at your local [Ollama](https://ollama.com/) server on port `11434`. Plain HTTP on a trusted LAN avoids TLS handshake latency and saves ~45 KB of heap on the ESP32:

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// Replace with your computer's LAN IP running Ollama
ESP32HTTPClient ollamaClient("http://192.168.1.150", 11434);

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  ollamaClient.setTimeout(45000); // Local inference can take 5-30s
}

void loop() {
  char answer[512] = {0};
  int tokens = 0;

  ollamaClient.post("/api/generate")
              .body("model", "gemma3")
              .body("prompt", "What is the boiling point of water in Celsius?")
              .body("stream", false)
              .getBody("response", answer, sizeof(answer))
              .getBody("eval_count", &tokens);

  if (ollamaClient.isSuccess()) {
    Serial.printf("Ollama (%d tokens):\n%s\n", tokens, answer);
  } else {
    Serial.printf("Error (%d): %s\n",
                  ollamaClient.getStatusCode(),
                  ollamaClient.getErrorMessage().c_str());
  }

  delay(30000);
}
```

**Expected Serial Output:**

```text
Ollama (16 tokens):
The boiling point of water at sea level is 100 degrees Celsius.
```

!!! tip "Allow LAN connections in Ollama"
    By default, Ollama binds to `127.0.0.1`. Start it with `OLLAMA_HOST=0.0.0.0:11434` (and allow TCP port `11434` in your firewall) so the ESP32 can reach it over WiFi.

---

## 3. ESP32 MCP (Model Context Protocol): What This Library Does and Does Not Do

**Honest scope:** **`ESP32-HTTP-Client` does NOT implement an MCP server**, nor does it implement stateful MCP client session negotiation or Server-Sent Events (SSE) streams.

Here is how the pieces fit together cleanly on ESP32:

| Goal | Direction | Recommended Tool |
| :--- | :--- | :--- |
| **Expose ESP32 sensors & GPIOs as MCP tools** to Claude Desktop, Cursor, or AI agents | Inbound (AI Client → ESP32) | Use the companion library [**ESP32-MCP**](related-libraries.md#esp32-mcp) (dedicated zero-heap MCP server for ESP32). |
| **Call a cloud/local LLM API or a stateless HTTP JSON-RPC 2.0 MCP bridge** from your ESP32 | Outbound (ESP32 → Server) | Use **`ESP32-HTTP-Client`** as the HTTP/HTTPS + JSON-RPC 2.0 transport layer. |

### Outbound Transport Example: Calling a Stateless JSON-RPC 2.0 MCP Bridge

If you run a stateless HTTP JSON-RPC 2.0 gateway/bridge that accepts `tools/call` without an SSE session, `ESP32-HTTP-Client`'s native `jsonRpc()` builder handles the JSON-RPC envelope and response extraction:

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

ESP32HTTPClient mcpBridge("http://192.168.1.150", 8080);

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  mcpBridge.setTimeout(15000);

  char toolOutput[256] = {0};

  mcpBridge.jsonRpc("/mcp")
           .method("tools/call")
           .param("name", "get_temperature")
           .rawParam("arguments", "{\"room\":\"lab\"}")
           .id(1)
           .header("Accept", "application/json")
           .getResult("content.0.text", toolOutput, sizeof(toolOutput))
           .onJsonRpcError([](const JsonRpcError& err) {
             Serial.printf("JSON-RPC error %d: %s\n", err.code, err.message.c_str());
           });

  if (mcpBridge.isSuccess() && toolOutput[0] != '\0') {
    Serial.printf("Tool result: %s\n", toolOutput);
  } else {
    Serial.printf("HTTP %d: %s\n",
                  mcpBridge.getStatusCode(),
                  mcpBridge.getErrorMessage().c_str());
  }

  mcpBridge.end();
}

void loop() {}
```

Looking to make the ESP32 **itself** an MCP server? Head straight to [**ESP32-MCP in Related Libraries**](related-libraries.md#esp32-mcp).

---

## 4. Google Gemini & DeepSeek (Direct Flat-JSON Endpoints)

Endpoints that accept flat JSON fields (`model` + `input`) map directly onto `.body(key, value)`:

=== "Google Gemini"

    ```cpp
    #include <Arduino.h>
    #include <WiFi.h>
    #include "ESP32HTTPClient.h"

    const char* ssid     = "YOUR_WIFI_SSID";
    const char* password = "YOUR_WIFI_PASSWORD";
    const char* apiKey   = "YOUR_GEMINI_API_KEY"; // Use secrets.h or a proxy

    ESP32HTTPClient geminiClient("https://generativelanguage.googleapis.com");

    void setup() {
      Serial.begin(115200);
      WiFi.begin(ssid, password);
      while (WiFi.status() != WL_CONNECTED) {
        delay(500);
      }

      geminiClient.setHeader("x-goog-api-key", apiKey);
      geminiClient.setTimeout(30000);
    }

    void loop() {
      char reply[512] = {0};

      geminiClient.post("/v1beta/interactions")
                  .body("model", "gemini-2.5-flash")
                  .body("input", "List 3 IoT HTTP tips in 20 words.")
                  .getBody("steps.0.content.0.text", reply, sizeof(reply));

      if (geminiClient.isSuccess()) {
        Serial.println(reply);
      } else {
        Serial.printf("Error (%d): %s\n",
                      geminiClient.getStatusCode(),
                      geminiClient.getErrorMessage().c_str());
      }

      delay(60000);
    }
    ```

=== "DeepSeek"

    ```cpp
    #include <Arduino.h>
    #include <WiFi.h>
    #include "ESP32HTTPClient.h"

    const char* ssid     = "YOUR_WIFI_SSID";
    const char* password = "YOUR_WIFI_PASSWORD";
    const char* apiKey   = "YOUR_DEEPSEEK_API_KEY"; // Use secrets.h or a proxy

    ESP32HTTPClient deepseekClient("https://api.deepseek.com");

    void setup() {
      Serial.begin(115200);
      WiFi.begin(ssid, password);
      while (WiFi.status() != WL_CONNECTED) {
        delay(500);
      }

      deepseekClient.bearer(apiKey);
      deepseekClient.setTimeout(35000);
    }

    void loop() {
      char output[512] = {0};

      deepseekClient.post("/v1/responses")
                    .body("model", "deepseek-chat")
                    .body("input", "Give 2 low-power WiFi tips for ESP32 in 20 words.")
                    .getBody("output.0.content.0.text", output, sizeof(output));

      if (deepseekClient.isSuccess()) {
        Serial.println(output);
      } else {
        Serial.printf("Error (%d): %s\n",
                      deepseekClient.getStatusCode(),
                      deepseekClient.getErrorMessage().c_str());
      }

      delay(60000);
    }
    ```

---

## 5. Production Pattern: Use a Backend AI Proxy

Because `RestRequest::body()` constructs flat JSON objects (and because vendor API keys should never live in firmware), the cleanest production architecture for **any** LLM provider — including APIs requiring nested `messages[]` arrays (Anthropic Claude, vLLM, LM Studio, or OpenAI Chat Completions) — is a small proxy service (FastAPI, Node.js, or Cloudflare Workers):

1. The ESP32 posts flat sensor readings to your proxy with a revocable device token.
2. Your proxy holds the LLM provider key, builds the nested `messages[]` request, and calls the LLM.
3. The proxy returns a compact JSON object (`{"insight":"...","alertLevel":1}`) that streams straight into fixed `char[]` / `int` variables on the ESP32.

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid        = "YOUR_WIFI_SSID";
const char* password    = "YOUR_WIFI_PASSWORD";
const char* deviceToken = "DEVICE_SECRET_TOKEN"; // Keep out of git

ESP32HTTPClient aiProxy("https://api.example-ai.com");

float readTemperature() { return 28.4f; }
float readHumidity()    { return 71.0f; }

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  aiProxy.bearer(deviceToken);
  aiProxy.setTimeout(20000);
}

void loop() {
  char insight[256] = {0};
  int alertLevel = 0;

  aiProxy.post("/v1/analyze")
         .body("deviceId", "esp32-sensor-01")
         .body("temperature", readTemperature())
         .body("humidity", readHumidity())
         .getBody("insight", insight, sizeof(insight))
         .getBody("alertLevel", &alertLevel);

  if (aiProxy.isSuccess()) {
    Serial.printf("Alert %d: %s\n", alertLevel, insight);
  } else {
    Serial.printf("Error (%d): %s\n",
                  aiProxy.getStatusCode(),
                  aiProxy.getErrorMessage().c_str());
  }

  delay(60000);
}
```

---

## Common AI API Errors & Troubleshooting

| Error / Symptom | Root Cause | How to Fix |
| :--- | :--- | :--- |
| **`401 Unauthorized`** | Invalid/expired API key, missing `Bearer` prefix, or wrong header name (`x-goog-api-key` vs `Authorization`). | Verify credentials and check the `client.bearer()` ~248-character token limit. See [REST API & JWT Auth](guides/esp32-rest-api-client.md). |
| **`429 Too Many Requests`** | Provider rate limit or billing quota reached. | Read the backoff header via `.getHeader("Retry-After", &retrySec)` and delay before retrying. |
| **`-11 Read Timeout`** | Model inference took longer than `setTimeout()`. | Increase timeout with `client.setTimeout(30000)` or `45000` (max `65535` ms). See [Timeout & Callback Errors](guides/esp32-http-timeout-callback-errors.md). |
| **Long LLM reply is truncated** | Response exceeded the `char[N]` buffer size (e.g., `char answer[512]`). | Ask the LLM for concise replies, trim in your backend proxy, or enlarge the `char[]` buffer carefully within free RAM. |
| **`-12` or `-0x2700` TLS Error** | Missing Root CA/bundle in fail-closed mode, or unsynchronized NTP clock. | Sync NTP (`configTime`) and call `setCACert()`/`setCACertBundle()`. See [HTTPS Request Tutorial](guides/esp32-https-request.md). |

---

## Related Documentation

- [ESP32-MCP (Inbound MCP Server for ESP32)](related-libraries.md#esp32-mcp)
- [ESP32 JSON Parse Tutorial](guides/esp32-json-parse.md)
- [ESP32 HTTPS Request Tutorial](guides/esp32-https-request.md)
- [ESP32 REST API Client: JSON, JWT & Bearer Auth](guides/esp32-rest-api-client.md)
- [Fix Timeout & Callback Errors](guides/esp32-http-timeout-callback-errors.md)
- [Install ESP32-HTTP-Client](getting-started/installation.md)
