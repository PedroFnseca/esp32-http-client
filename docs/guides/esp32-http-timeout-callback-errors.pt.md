---
title: "Corrigir Callback Timed Out e Read Timeout (-11) no ESP32"
description: "Diagnostique e corrija sintomas de callback timed out, HTTPC_ERROR_READ_TIMEOUT (-11), HTTP 408/504, retries e callbacks bloqueantes no ESP32-HTTP-Client."
keywords: "callback timed out, esp32 http read timeout -11, HTTPC_ERROR_READ_TIMEOUT, erro timeout callback esp32, erro 408 504 esp32"
tags:
  - guide
  - troubleshooting
  - errors
  - timeout
---

# Como Corrigir Erros de "Callback Timed Out" e Read Timeout (-11) no ESP32

[:material-download: Instalar ESP32-HTTP-Client](../getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: Repositório no GitHub](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

**A `ESP32-HTTP-Client` não emite uma mensagem literal `"callback timed out"`.** Quando esse sintoma aparece em projetos ESP32 com requisições HTTP, a causa real costuma ser uma destas duas:

1. **Códigos de timeout de rede/HTTP** entregues ao callback `onError(code, message)`: **`-11` (`Read Timeout`)**, **`408` (`Request Timeout`)**, **`504` (`Gateway Timeout`)** ou **`-5` (`Connection Lost`)**.
2. **Trabalho bloqueante dentro de um callback síncrono** (ou espera longa de `timeout × (1 + maxRetry)`) estourando o timer de um framework externo, webhook ou o watchdog do ESP32.

---

## Códigos Exatos de Timeout e Conexão Emitidos pela Biblioteca

Códigos retornados por `client.getStatusCode()` / `ESP32HTTPClient::errorToString(code)` em `src/ESP32HTTPClient.cpp`:

| Código | Texto Retornado pela Biblioteca | Quando Acontece |
| :---: | :--- | :--- |
| **`-11`** | `Read Timeout` | O servidor aceitou a requisição, mas não enviou dados dentro de `timeoutMs` (`HTTPC_ERROR_READ_TIMEOUT`). |
| **`-1`** | `Connection Refused` | Host inacessível, porta errada ou falha no handshake TCP/TLS (em HTTPS, confira `getTlsErrorHint()`). |
| **`-5`** | `Connection Lost` | A conexão TCP foi encerrada inesperadamente no meio da resposta. |
| **`408`** | `Request Timeout` | O servidor expirou esperando o ESP32 concluir o envio da requisição. |
| **`504`** | `Gateway Timeout` | Um proxy ou gateway expirou esperando o backend responder. |

---

## Como Funcionam Timeouts, Retries e Callbacks

- **`setTimeout(uint16_t timeoutMs)`** tem padrão de **`60000` ms** (60 s) e limite máximo de **`65535` ms** (`uint16_t`).
- **`.retry(maxRetry)` / `setMaxRetry(maxRetry)`** tem padrão de **`1` retry** (2 tentativas no total). **Retries só ocorrem quando `code < 0`** (erros de transporte como `-11` ou `-5`), nunca em HTTP `408`/`504`.
  - No pior caso, o bloqueio total é aproximadamente `(1 + maxRetry) × timeoutMs`. Com `timeout(30000)` e `retry(2)`, uma falha pode prender a task por até **~90 segundos**.
- **Callbacks rodam de forma síncrona** dentro de `RestRequest::~RestRequest()`, **após** `http.end()`. Qualquer `delay()`, operação pesada ou nova chamada HTTP dentro de `onSuccess`, `onError` ou `onResponse` atrasa o retorno ao `loop()`.

---

## Sketch de Diagnóstico: Timeout, Retry e Métricas de Observabilidade

Use `onObservability()` junto com `onError()` para ver `totalTimeMs`, `ttfbMs`, `retries` e o delta de heap de cada chamada:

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

  client.setTimeout(5000); // 5s por tentativa
  client.setMaxRetry(1);   // Máximo 2 tentativas (~10s no pior caso)
}

void loop() {
  // httpbin /delay/8 aguarda 8s -> dispara -11 Read Timeout com timeout de 5s
  client.get("/delay/8")
        .timeout(5000)
        .retry(1)
        .onError([](int code, const char* msg) {
          // Mantenha callbacks rápidos e não bloqueantes!
          Serial.printf("Erro na requisição (%d): %s\n", code, msg);
        })
        .onSuccess([](int code) {
          Serial.printf("Requisição OK: HTTP %d\n", code);
        });

  delay(15000);
}
```

**Saída Serial Esperada:**

```text
Erro na requisição (-11): Read Timeout
[Metrics] total=10420ms ttfb=10420ms retries=1 rx=0B heap=234120->234120
```

*(Valores exatos de tempo e heap variam conforme a rede e a placa.)*

---

## Causa → Diagnóstico → Correção

| Causa | Como Diagnosticar | Como Corrigir |
| :--- | :--- | :--- |
| **API lenta / endpoint de LLM** | `code == -11` e `ttfbMs ≈ timeoutMs` | Aumente o timeout da requisição (ex.: `.timeout(30000)` para LLMs). |
| **Retries multiplicando o tempo total** | `retries > 0` e `totalTimeMs ≈ (1 + retries) × timeoutMs` | Use `.retry(0)` ou reduza `.timeout(...)` para respeitar seu watchdog/task. |
| **Lógica bloqueante dentro do callback** | A requisição retorna OK, mas o `loop()` ou caller externo expira | Apenas salve flags/dados dentro do callback e processe fora dele no `loop()`. |
| **Socket Keep-Alive antigo** | Primeira chamada funciona; próxima trava e retorna `-5` ou `-11` | Chame `client.end()` antes de longos períodos ociosos (`delay()`, deep sleep). |
| **WiFi fraco / falha no TLS** | `ttfbMs` alto e `-1`/`-11` intermitentes | Registre `WiFi.RSSI()`, verifique DNS/firewall e cheque `client.getTlsErrorHint()`. |

---

## Próximos Passos

- [Exemplo de Callbacks e Tratamento de Erros](../examples/callbacks-and-errors.md)
- [Requisição HTTPS no ESP32](esp32-https-request.md)
- [FAQ e Solução de Problemas](../faq.md)
