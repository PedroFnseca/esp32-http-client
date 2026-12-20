---
title: "Cliente MCP y LLM en ESP32: OpenAI, Ollama y APIs de IA"
description: "Invoca LLMs como OpenAI, Ollama, Gemini y DeepSeek desde ESP32 vía HTTPS POST con parseo JSON, y descubre cómo encaja ESP32-HTTP-Client con MCP y ESP32-MCP."
keywords: "esp32 mcp, servidor mcp esp32, esp32 llm, esp32 openai, esp32 ollama, cliente ia esp32, esp32 https post json ia, model context protocol esp32"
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

# Cliente MCP y APIs de LLM en ESP32: OpenAI, Ollama y APIs de IA

[:material-download: Instalar ESP32-HTTP-Client](getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: Repositorio en GitHub](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

Conecta un ESP32 directamente a **APIs de LLM** en la nube (OpenAI, Google Gemini, DeepSeek) o a servidores locales de **Ollama** usando HTTPS POST y parseo JSON en streaming — sin SDKs de proveedores ni buffers DOM pesados. Y si estás construyendo con **Model Context Protocol (MCP)**, esta guía también explica exactamente dónde encaja `ESP32-HTTP-Client` (y dónde no).

!!! warning "Nunca incluyas API keys reales en el firmware"
    Los ejemplos siguientes usan cadenas de relleno (`TU_OPENAI_API_KEY`). **No subas API keys reales a Git ni las grabes directamente en dispositivos distribuidos a usuarios finales** — las claves en memoria flash pueden extraerse. Para pruebas locales, colócalas en un header `secrets.h` ignorado por Git. Para producción, enruta los requests del ESP32 a través de un backend proxy (ver Sección 5).

---

## 1. Llamar a OpenAI (o APIs Compatibles) vía HTTPS POST

Envía un POST JSON a `https://api.openai.com/v1/responses` con autenticación `Authorization: Bearer` (`client.bearer()`) y enlaza la respuesta generada directamente en un buffer fijo `char[]`:

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "TU_WIFI_SSID";
const char* password = "TU_WIFI_PASSWORD";
const char* apiKey   = "TU_OPENAI_API_KEY"; // Usa secrets.h o un backend proxy

ESP32HTTPClient openaiClient("https://api.openai.com");

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConectado a WiFi");

  // En producción, llama a configTime() y openaiClient.setCACert(ROOT_CA_PEM)
  // antes de hacer requests HTTPS (ver el Tutorial de Request HTTPS).
  openaiClient.bearer(apiKey);
  openaiClient.setTimeout(30000); // La generación de un LLM suele tardar varios segundos
}

void loop() {
  char answer[512] = {0};
  int tokens = 0;

  openaiClient.post("/v1/responses")
              .body("model", "gpt-4o-mini")
              .body("input", "En 15 palabras o menos, explica qué es un ESP32.")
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

**Salida esperada en el Monitor Serie:**

```text
Conectado a WiFi
OpenAI (28 tokens):
ESP32 es un microcontrolador de bajo costo con WiFi y Bluetooth integrados para IoT.
```

*(Los nombres de los modelos y las rutas JSON exactas de la respuesta dependen de la versión actual de la API del proveedor. Consulta la documentación de tu proveedor si cambias `gpt-4o-mini` por otro modelo o apuntas `ESP32HTTPClient` a un gateway compatible con OpenAI.)*

!!! tip "Usa TLS validado al enviar API keys"
    Combina siempre `client.bearer(apiKey)` con `configTime()` + `setCACert()` o `setCACertBundle()`. Nunca envíes API keys de producción con `setInsecure()`. Consulta el [Tutorial de Request HTTPS en ESP32](guides/esp32-https-request.md).

---

## 2. Ejecutar un LLM Local en tu LAN con Ollama

Apunta `ESP32HTTPClient` a tu servidor local de [Ollama](https://ollama.com/) en el puerto `11434`. Usar HTTP plano en una LAN de confianza evita la latencia del handshake TLS y ahorra ~45 KB de heap en el ESP32:

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "TU_WIFI_SSID";
const char* password = "TU_WIFI_PASSWORD";

// Reemplaza con la IP LAN de tu computadora ejecutando Ollama
ESP32HTTPClient ollamaClient("http://192.168.1.150", 11434);

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  ollamaClient.setTimeout(45000); // La inferencia local puede tardar de 5 a 30s
}

void loop() {
  char answer[512] = {0};
  int tokens = 0;

  ollamaClient.post("/api/generate")
              .body("model", "gemma3")
              .body("prompt", "¿Cuál es el punto de ebullición del agua en Celsius?")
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

**Salida esperada en el Monitor Serie:**

```text
Ollama (16 tokens):
El punto de ebullición del agua a nivel del mar es de 100 grados Celsius.
```

!!! tip "Permite conexiones LAN en Ollama"
    Por defecto, Ollama se vincula a `127.0.0.1`. Inícialo con `OLLAMA_HOST=0.0.0.0:11434` (y permite el puerto TCP `11434` en tu firewall) para que el ESP32 pueda alcanzarlo por WiFi.

---

## 3. ESP32 MCP (Model Context Protocol): Qué Hace y Qué No Hace Esta Biblioteca

**Alcance honesto:** **`ESP32-HTTP-Client` NO implementa un servidor MCP**, ni implementa negociación de sesiones MCP con estado ni streams Server-Sent Events (SSE).

Así es como encajan limpiamente las piezas en ESP32:

| Objetivo | Dirección | Herramienta Recomendada |
| :--- | :--- | :--- |
| **Exponer sensores y GPIOs del ESP32 como herramientas MCP** para Claude Desktop, Cursor o agentes de IA | Entrante (Cliente IA → ESP32) | Usa la biblioteca complementaria [**ESP32-MCP**](related-libraries.md#esp32-mcp) (servidor MCP zero-heap dedicado para ESP32). |
| **Llamar a una API de LLM local/nube o a un bridge MCP HTTP JSON-RPC 2.0 sin estado** desde tu ESP32 | Saliente (ESP32 → Servidor) | Usa **`ESP32-HTTP-Client`** como capa de transporte HTTP/HTTPS + JSON-RPC 2.0. |

### Ejemplo de Transporte Saliente: Llamar a un Bridge MCP JSON-RPC 2.0 sin Estado

Si ejecutas un gateway/bridge HTTP JSON-RPC 2.0 sin estado que acepte `tools/call` sin sesión SSE, el builder nativo `jsonRpc()` de `ESP32-HTTP-Client` se encarga del envelope JSON-RPC y la extracción de la respuesta:

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "TU_WIFI_SSID";
const char* password = "TU_WIFI_PASSWORD";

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
             Serial.printf("Error JSON-RPC %d: %s\n", err.code, err.message.c_str());
           });

  if (mcpBridge.isSuccess() && toolOutput[0] != '\0') {
    Serial.printf("Resultado de la herramienta: %s\n", toolOutput);
  } else {
    Serial.printf("HTTP %d: %s\n",
                  mcpBridge.getStatusCode(),
                  mcpBridge.getErrorMessage().c_str());
  }

  mcpBridge.end();
}

void loop() {}
```

¿Quieres convertir al **propio ESP32** en un servidor MCP? Ve directamente a [**ESP32-MCP en Bibliotecas Relacionadas**](related-libraries.md#esp32-mcp).

---

## 4. Google Gemini y DeepSeek (Endpoints Directos de JSON Plano)

Los endpoints que aceptan campos JSON planos (`model` + `input`) se mapean directamente con `.body(key, value)`:

=== "Google Gemini"

    ```cpp
    #include <Arduino.h>
    #include <WiFi.h>
    #include "ESP32HTTPClient.h"

    const char* ssid     = "TU_WIFI_SSID";
    const char* password = "TU_WIFI_PASSWORD";
    const char* apiKey   = "TU_GEMINI_API_KEY"; // Usa secrets.h o un proxy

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
                  .body("input", "Enumera 3 consejos HTTP para IoT en 20 palabras.")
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

    const char* ssid     = "TU_WIFI_SSID";
    const char* password = "TU_WIFI_PASSWORD";
    const char* apiKey   = "TU_DEEPSEEK_API_KEY"; // Usa secrets.h o un proxy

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
                    .body("input", "Da 2 consejos de WiFi de bajo consumo para ESP32 en 20 palabras.")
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

## 5. Patrón de Producción: Usa un Backend Proxy de IA

Dado que `RestRequest::body()` construye objetos JSON planos (y las API keys de los proveedores nunca deben residir en el firmware), la arquitectura de producción más limpia para **cualquier** proveedor de LLM — incluidas las APIs que requieren arreglos `messages[]` anidados (Anthropic Claude, vLLM, LM Studio o OpenAI Chat Completions) — es un pequeño servicio proxy (FastAPI, Node.js o Cloudflare Workers):

1. El ESP32 envía lecturas de sensores en formato plano a tu proxy usando un token revocable por dispositivo.
2. Tu proxy resguarda la clave del proveedor LLM, construye la solicitud anidada `messages[]` y llama al LLM.
3. El proxy devuelve un objeto JSON compacto (`{"insight":"...","alertLevel":1}`) que se procesa en streaming directamente en variables fijas `char[]` / `int` del ESP32.

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid        = "TU_WIFI_SSID";
const char* password    = "TU_WIFI_PASSWORD";
const char* deviceToken = "TOKEN_SECRETO_DISPOSITIVO"; // Mantenlo fuera de Git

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
    Serial.printf("Alerta %d: %s\n", alertLevel, insight);
  } else {
    Serial.printf("Error (%d): %s\n",
                  aiProxy.getStatusCode(),
                  aiProxy.getErrorMessage().c_str());
  }

  delay(60000);
}
```

---

## Errores Comunes y Solución de Problemas con APIs de IA

| Error / Síntoma | Causa Raíz | Cómo Solucionarlo |
| :--- | :--- | :--- |
| **`401 Unauthorized`** | API key inválida o vencida, falta el prefijo `Bearer`, o nombre de header incorrecto (`x-goog-api-key` vs `Authorization`). | Verifica las credenciales y comprueba el límite de ~248 caracteres en `client.bearer()`. Consulta [API REST y Autenticación JWT](guides/esp32-rest-api-client.md). |
| **`429 Too Many Requests`** | Límite de tasa (rate limit) o cuota de facturación alcanzada. | Lee el header de espera mediante `.getHeader("Retry-After", &retrySec)` y aplica un delay antes de reintentar. |
| **`-11 Read Timeout`** | La inferencia del modelo tardó más que `setTimeout()`. | Aumenta el timeout con `client.setTimeout(30000)` o `45000` (máximo `65535` ms). Consulta [Errores de Timeout y Callback](guides/esp32-http-timeout-callback-errors.md). |
| **La respuesta larga del LLM se trunca** | La respuesta excedió el tamaño del buffer `char[N]` (por ejemplo, `char answer[512]`). | Pide respuestas más concisas al LLM, recórtalas en tu backend proxy o amplía el buffer `char[]` cuidando la RAM libre. |
| **Error TLS `-12` o `-0x2700`** | Falta el Root CA o bundle en modo fail-closed, o el reloj NTP no está sincronizado. | Sincroniza NTP (`configTime`) y llama a `setCACert()`/`setCACertBundle()`. Consulta el [Tutorial de Request HTTPS](guides/esp32-https-request.md). |

---

## Documentación Relacionada

- [ESP32-MCP (Servidor MCP Entrante para ESP32)](related-libraries.md#esp32-mcp)
- [Tutorial de Parse de JSON en ESP32](guides/esp32-json-parse.md)
- [Tutorial de Request HTTPS en ESP32](guides/esp32-https-request.md)
- [Cliente REST API en ESP32: JSON, JWT y Autenticación Bearer](guides/esp32-rest-api-client.md)
- [Solucionar Errores de Timeout y Callback](guides/esp32-http-timeout-callback-errors.md)
- [Instalar ESP32-HTTP-Client](getting-started/installation.md)
