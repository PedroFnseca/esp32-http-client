---
title: "Cliente de API REST no ESP32: JSON, JWT e Autenticação Bearer"
description: "Tutorial completo de cliente de API REST no ESP32 com GET, POST, PUT, PATCH, DELETE, parsing JSON direto, autenticação JWT Bearer, Basic Auth e API Keys."
keywords: "cliente api rest esp32, exemplo rest api esp32, autenticacao jwt esp32, bearer token esp32, autenticacao api esp32 json, arduino esp32 rest client"
tags:
  - guide
  - rest
  - auth
  - jwt
---

# Cliente de API REST no ESP32 com JSON e Autenticação JWT

[:material-download: Instalar ESP32-HTTP-Client](../getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: Repositório no GitHub](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

A `ESP32-HTTP-Client` oferece um **cliente de API REST completo para ESP32** com verbos fluentes (`get`, `post`, `put`, `patch`, `del`), parâmetros de rota e query, parse JSON direto sem alocação de DOM e helpers de autenticação (`bearer`, `basic`, `apiKey`, `cookie`).

---

## Resposta Direta: Sketch Completo REST + Login JWT Bearer

Este sketch faz login com `POST /auth/login`, extrai `access_token` direto para um buffer `char`, ativa `client.bearer(token)` e executa chamadas autenticadas `GET`, `PATCH` e `DELETE`, incluindo renovação ao receber `401 Unauthorized`:

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// Guarde credenciais em secrets.h (no .gitignore) ou em NVS em produção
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

  Serial.printf("Falha no login (%d): %s\n",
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
    Serial.println("Token expirado (401), renovando...");
    if (loginAndStoreToken()) {
      client.get("/devices/{id}/config")
            .path("id", deviceId)
            .query("format", "compact")
            .getBody("interval_sec", &intervalSec)
            .getBody("mode", mode, sizeof(mode));
    }
  }

  if (client.isSuccess()) {
    Serial.printf("Config -> intervalo=%ds, modo=%s\n", intervalSec, mode);
  } else {
    Serial.printf("Falha no GET (%d): %s\n",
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

  // Em produção, chame configTime() e client.setCACert(ROOT_CA_PEM) aqui.
  client.setTimeout(10000);

  if (loginAndStoreToken()) {
    fetchDeviceConfig(42);

    // Atualizar recurso (PATCH)
    client.patch("/devices/{id}")
          .path("id", 42)
          .body("mode", "active");

    // Remover recurso (DELETE)
    client.del("/devices/{id}/alerts/old")
          .path("id", 42);
  }

  client.end();
}

void loop() {}
```

**Saída Serial Esperada (em uma API REST/JWT compatível):**

```text
Config -> intervalo=60s, modo=active
```

---

## Métodos de Autenticação Suportados

Cada helper configura um cabeçalho persistente na instância `ESP32HTTPClient` e o envia em todas as requisições seguintes:

| Método | Cabeçalho Enviado | Uso Típico |
| :--- | :--- | :--- |
| `client.bearer(token)` | `Authorization: Bearer <token>` | Tokens JWT / OAuth2 |
| `client.basic(user, pass)` | `Authorization: Basic <base64>` | Usuário e senha (codificados em Base64 automaticamente) |
| `client.apiKey(name, key)` | `<name>: <key>` | Cabeçalhos customizados (ex.: `X-API-Key`) |
| `client.cookie(name, val)` | `Cookie: <name>=<val>` | Cookies de sessão (encadeável) |
| `client.setHeader(name, val)` | `<name>: <val>` | Qualquer cabeçalho HTTP persistente |

!!! warning "Limite de tamanho de JWT e cabeçalhos (256 bytes)"
    Internamente, `HttpHeader::value` é um array fixo de `256` bytes (`255` caracteres + terminador nulo), e `bearer()` adiciona `"Bearer "` (7 bytes). Por isso, **`client.bearer()` comporta tokens de até ~248 caracteres**. Se seu provedor emitir JWTs RS256/ES256 maiores, prefira tokens HS256 compactos, tokens opacos curtos ou um gateway de API.

---

## Parâmetros de Rota, Query String e Verbos CRUD

- **Parâmetros de rota:** `.path("id", 42)` substitui `{id}` em `"/devices/{id}"`.
- **Query string:** `.query("page", 2).query("limit", 10)` adiciona `?page=2&limit=10`.
- **Verbos HTTP:** `client.get()`, `client.post()`, `client.put()` (alias `client.update()`), `client.patch()` e `client.del()`.

---

## Checklist de Segurança para APIs REST Autenticadas

1. **Valide sempre certificados TLS** com `setCACert()` ou `setCACertBundle()` e NTP antes de enviar tokens Bearer ou senhas — nunca combine credenciais reais com `setInsecure()`. Veja o [Guia HTTPS no ESP32](esp32-https-request.md).
2. **Não versione credenciais ou segredos JWT** no git; use `secrets.h` localmente ou NVS em produção.
3. **Trate `401 Unauthorized` com limite** tentando renovar o token uma única vez antes de repetir a requisição.

---

## Próximos Passos

- [Exemplo de Helpers de Autenticação](../examples/auth-helpers.md)
- [Exemplo de Operações CRUD](../examples/crud-operations.md)
- [Tutorial ESP32 JSON Parse](esp32-json-parse.md)
- [Tutorial ESP32 POST JSON](esp32-post-json.md)
- [Guia HTTPS no ESP32](esp32-https-request.md)
