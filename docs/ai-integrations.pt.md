---
title: "ESP32 MCP e Cliente de LLM: Chame OpenAI, Ollama e APIs de IA"
description: "Chame OpenAI, Ollama, Gemini e DeepSeek no ESP32 via HTTPS POST com parse JSON, e entenda o papel do ESP32-HTTP-Client junto ao MCP e ESP32-MCP."
keywords: "esp32 mcp, esp32 mcp server, esp32 llm, esp32 openai, esp32 ollama, esp32 ia, esp32 https post json ia, model context protocol esp32"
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

# ESP32 com MCP e APIs de LLM: OpenAI, Ollama e IA Local

[:material-download: Instalar ESP32-HTTP-Client](getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: Repositório no GitHub](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

Conecte o ESP32 diretamente a **APIs de LLM em nuvem** (OpenAI, Google Gemini, DeepSeek) ou ao **Ollama local** via HTTPS POST e parsing JSON em streaming — sem SDKs pesados e sem árvores DOM na RAM. E se você trabalha com **Model Context Protocol (MCP)**, este guia mostra com clareza qual é o papel real da `ESP32-HTTP-Client` (e o que ela não implementa).

!!! warning "Nunca deixe chaves de API reais fixas no firmware"
    Os exemplos abaixo usam placeholders (`YOUR_OPENAI_API_KEY`). **Não versione chaves reais no git nem grave chaves de nuvem em dispositivos distribuídos para usuários finais** — strings na flash podem ser extraídas. Em testes locais, use um `secrets.h` ignorado pelo git. Em produção, passe por um proxy backend (veja a Seção 5).

---

## 1. Chamar OpenAI (ou APIs Compatíveis) via HTTPS POST

Envie um POST JSON para `https://api.openai.com/v1/responses` com autenticação `Authorization: Bearer` (`client.bearer()`) e extraia a resposta direto para um buffer `char[]`:

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
const char* apiKey   = "YOUR_OPENAI_API_KEY"; // Use secrets.h ou proxy backend

ESP32HTTPClient openaiClient("https://api.openai.com");

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConectado ao WiFi");

  // Em produção, chame configTime() e openaiClient.setCACert(ROOT_CA_PEM)
  // antes de fazer requisições HTTPS (veja o guia HTTPS).
  openaiClient.bearer(apiKey);
  openaiClient.setTimeout(30000); // Geração de LLM pode levar vários segundos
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
    Serial.printf("Erro (%d): %s\n",
                  openaiClient.getStatusCode(),
                  openaiClient.getErrorMessage().c_str());
  }

  delay(60000);
}
```

**Saída Serial Esperada:**

```text
Conectado ao WiFi
OpenAI (28 tokens):
ESP32 is a low-cost microcontroller with built-in WiFi and Bluetooth for IoT projects.
```

*(Nomes de modelo e caminhos JSON variam conforme a versão da API do provedor. Confira a documentação oficial ao trocar `gpt-4o-mini` ou usar um gateway compatível.)*

!!! tip "Valide o TLS ao enviar chaves de API"
    Combine sempre `client.bearer(apiKey)` com `configTime()` + `setCACert()` ou `setCACertBundle()`. Nunca envie chaves reais com `setInsecure()`. Veja o [Guia HTTPS no ESP32](guides/esp32-https-request.md).

---

## 2. Rodar um LLM Local na Rede com Ollama

Aponte o `ESP32HTTPClient` para sua instância local do [Ollama](https://ollama.com/) na porta `11434`. HTTP puro na LAN evita o handshake TLS e economiza ~45 KB de heap:

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// Substitua pelo IP LAN da máquina executando o Ollama
ESP32HTTPClient ollamaClient("http://192.168.1.150", 11434);

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  ollamaClient.setTimeout(45000); // Inferência local pode levar 5-30s
}

void loop() {
  char answer[512] = {0};
  int tokens = 0;

  ollamaClient.post("/api/generate")
              .body("model", "gemma3")
              .body("prompt", "Qual o ponto de ebulição da água em Celsius?")
              .body("stream", false)
              .getBody("response", answer, sizeof(answer))
              .getBody("eval_count", &tokens);

  if (ollamaClient.isSuccess()) {
    Serial.printf("Ollama (%d tokens):\n%s\n", tokens, answer);
  } else {
    Serial.printf("Erro (%d): %s\n",
                  ollamaClient.getStatusCode(),
                  ollamaClient.getErrorMessage().c_str());
  }

  delay(30000);
}
```

**Saída Serial Esperada:**

```text
Ollama (16 tokens):
O ponto de ebulição da água ao nível do mar é 100 graus Celsius.
```

!!! tip "Liberar conexões na LAN no Ollama"
    Por padrão, o Ollama escuta apenas em `127.0.0.1`. Inicie com `OLLAMA_HOST=0.0.0.0:11434` (e libere a porta `11434` no firewall) para aceitar requisições do ESP32.

---

## 3. MCP no ESP32: O Que Esta Biblioteca Faz e Não Faz

**Transparência:** **A `ESP32-HTTP-Client` NÃO implementa um servidor MCP** nem negociação de sessão MCP ou streaming SSE.

Veja como dividir as responsabilidades corretamente no ESP32:

| Objetivo | Direção | Ferramenta Recomendada |
| :--- | :--- | :--- |
| **Expor sensores e GPIOs do ESP32 como ferramentas MCP** para Claude Desktop, Cursor ou agentes | Entrada (Cliente IA → ESP32) | Use a biblioteca complementar [**ESP32-MCP**](related-libraries.md#esp32-mcp) (servidor MCP zero-heap dedicado ao ESP32). |
| **Chamar uma API de LLM ou bridge HTTP JSON-RPC 2.0 stateless** a partir do ESP32 | Saída (ESP32 → Servidor) | Use a **`ESP32-HTTP-Client`** como camada de transporte HTTP/HTTPS e JSON-RPC 2.0. |

### Exemplo de Transporte: Chamar um Bridge MCP Stateless via JSON-RPC 2.0

Se você mantiver um gateway HTTP JSON-RPC 2.0 stateless que aceita `tools/call` sem sessão SSE, o builder nativo `jsonRpc()` monta o envelope e extrai o resultado:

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
             Serial.printf("Erro JSON-RPC %d: %s\n", err.code, err.message.c_str());
           });

  if (mcpBridge.isSuccess() && toolOutput[0] != '\0') {
    Serial.printf("Resultado da tool: %s\n", toolOutput);
  } else {
    Serial.printf("HTTP %d: %s\n",
                  mcpBridge.getStatusCode(),
                  mcpBridge.getErrorMessage().c_str());
  }

  mcpBridge.end();
}

void loop() {}
```

Quer transformar o **próprio ESP32** em um servidor MCP? Veja a documentação de [**ESP32-MCP em Bibliotecas Relacionadas**](related-libraries.md#esp32-mcp).

---

## 4. Google Gemini e DeepSeek (Endpoints JSON Planos)

Endpoints que aceitam campos planos (`model` + `input`) funcionam diretamente com `.body(chave, valor)`:

=== "Google Gemini"

    ```cpp
    #include <Arduino.h>
    #include <WiFi.h>
    #include "ESP32HTTPClient.h"

    const char* ssid     = "YOUR_WIFI_SSID";
    const char* password = "YOUR_WIFI_PASSWORD";
    const char* apiKey   = "YOUR_GEMINI_API_KEY"; // Use secrets.h ou proxy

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
                  .body("input", "Liste 3 dicas de HTTP para IoT em 20 palavras.")
                  .getBody("steps.0.content.0.text", reply, sizeof(reply));

      if (geminiClient.isSuccess()) {
        Serial.println(reply);
      } else {
        Serial.printf("Erro (%d): %s\n",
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
    const char* apiKey   = "YOUR_DEEPSEEK_API_KEY"; // Use secrets.h ou proxy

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
                    .body("input", "Dê 2 dicas de WiFi low-power no ESP32 em 20 palavras.")
                    .getBody("output.0.content.0.text", output, sizeof(output));

      if (deepseekClient.isSuccess()) {
        Serial.println(output);
      } else {
        Serial.printf("Erro (%d): %s\n",
                      deepseekClient.getStatusCode(),
                      deepseekClient.getErrorMessage().c_str());
      }

      delay(60000);
    }
    ```

---

## 5. Padrão de Produção: Use um Proxy de IA no Backend

Como `RestRequest::body()` monta objetos JSON planos — e chaves de provedores não devem ficar gravadas no firmware — a arquitetura mais segura para **qualquer** LLM (incluindo APIs que exigem array `messages[]`, como Anthropic Claude, vLLM, LM Studio ou OpenAI Chat Completions) é um proxy simples (FastAPI, Node.js ou Cloudflare Workers):

1. O ESP32 envia leituras simples de sensores ao proxy com um token revogável do dispositivo.
2. O proxy guarda a chave do LLM, monta o payload `messages[]` e chama o modelo.
3. O proxy devolve um JSON enxuto (`{"insight":"...","alertLevel":1}`) lido direto em `char[]` / `int` no ESP32.

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid        = "YOUR_WIFI_SSID";
const char* password    = "YOUR_WIFI_PASSWORD";
const char* deviceToken = "DEVICE_SECRET_TOKEN"; // Não versione no git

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
    Serial.printf("Erro (%d): %s\n",
                  aiProxy.getStatusCode(),
                  aiProxy.getErrorMessage().c_str());
  }

  delay(60000);
}
```

---

## Erros Comuns em APIs de IA e Soluções

| Erro / Sintoma | Causa | Como Corrigir |
| :--- | :--- | :--- |
| **`401 Unauthorized`** | Chave inválida/expirada, falta de prefixo `Bearer` ou header incorreto (`x-goog-api-key` vs `Authorization`). | Confira credenciais e o limite de ~248 caracteres de `client.bearer()`. Veja [API REST e Auth JWT](guides/esp32-rest-api-client.md). |
| **`429 Too Many Requests`** | Limite de taxa ou cota da API atingido. | Leia o cabeçalho `Retry-After` com `.getHeader("Retry-After", &retrySec)` antes de tentar novamente. |
| **`-11 Read Timeout`** | A inferência demorou mais que `setTimeout()`. | Aumente com `client.setTimeout(30000)` ou `45000` (máximo `65535` ms). Veja [Erros de Timeout e Callback](guides/esp32-http-timeout-callback-errors.md). |
| **Resposta longa cortada** | O texto ultrapassou o tamanho do buffer `char[N]` (ex.: `char answer[512]`). | Peça respostas curtas ao modelo, resuma no proxy ou aumente o buffer conforme a RAM livre. |
| **`-12` ou `-0x2700` (Erro TLS)** | Falta de Root CA/bundle no modo fail-closed ou relógio NTP não sincronizado. | Sincronize NTP (`configTime`) e chame `setCACert()`/`setCACertBundle()`. Veja [Guia HTTPS](guides/esp32-https-request.md). |

---

## Documentação Relacionada

- [ESP32-MCP (Servidor MCP de Entrada para ESP32)](related-libraries.md#esp32-mcp)
- [Tutorial ESP32 JSON Parse](guides/esp32-json-parse.md)
- [Guia HTTPS no ESP32](guides/esp32-https-request.md)
- [Cliente de API REST no ESP32 com JWT e Bearer](guides/esp32-rest-api-client.md)
- [Corrigir Erros de Timeout e Callback](guides/esp32-http-timeout-callback-errors.md)
- [Instalar ESP32-HTTP-Client](getting-started/installation.md)
