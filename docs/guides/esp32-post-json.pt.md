---
title: "ESP32 POST JSON: Envie Dados de Sensores para um Servidor"
description: "Envie payloads JSON via HTTP POST no ESP32. Exemplos compiláveis de telemetria de sensores, leitura de resposta, servidor local ou nuvem HTTPS e auth Bearer."
keywords: "esp32 post json, enviar dados sensores servidor esp32, esp32 http post json exemplo, arduino esp32 post json, telemetria rest esp32"
tags:
  - guide
  - post
  - json
  - iot
---

# ESP32 POST JSON: Como Enviar Dados de Sensores para um Servidor

[:material-download: Instalar ESP32-HTTP-Client](../getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: Repositório no GitHub](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

Para **enviar dados em JSON via HTTP POST no ESP32**, encadeie chamadas `.body(chave, valor)` em `client.post(caminho)` e leia a resposta com `.getBody(...)`. A `ESP32-HTTP-Client` define `Content-Type: application/json` automaticamente e escreve o retorno direto nas suas variáveis C++ sem alocar um documento JSON.

---

## Resposta Direta: Sketch Completo de POST JSON no ESP32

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
  Serial.println("\nConectado ao WiFi");
}

void loop() {
  int createdId = 0;
  char echoedTitle[64] = {0};

  // Envia: {"userId":1,"title":"esp32-temp-24.5","completed":false}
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
    Serial.printf("Falha no POST (%d): %s\n",
                  client.getStatusCode(),
                  client.getErrorMessage().c_str());
  }

  delay(15000);
}
```

**Saída Serial Esperada:**

```text
Conectado ao WiFi
POST HTTP 201 -> ID: 201 | Title: esp32-temp-24.5
```

---

## 1. Envio Periódico de Sensores com Struct C++

Para telemetria estruturada (temperatura, umidade, RSSI, ID do dispositivo), mapeie uma `struct` com `REST_JSON_MAP` e passe direto em `.body(reading)`. Use um temporizador não bloqueante com `millis()` e `.retry(0)` para evitar registros duplicados em quedas de rede:

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
const char* apiToken = "YOUR_DEVICE_TOKEN"; // Não versione tokens reais no git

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

// Servidor local na LAN (zero custo de heap TLS):
ESP32HTTPClient client("http://192.168.1.50", 8080);

unsigned long lastSendMs = 0;
const unsigned long sendIntervalMs = 30000;

float readTemperature() { return 24.6f; } // Substitua pela leitura do BME280/DHT22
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
        .retry(0) // Evita inserções duplicadas em POST não idempotente
        .body(reading)
        .getBody("id", &recordId)
        .getBody("status", status, sizeof(status));

  if (client.isSuccess()) {
    Serial.printf("Salvo #%d (%s)\n", recordId, status);
  } else {
    Serial.printf("Erro no envio (%d): %s\n",
                  client.getStatusCode(),
                  client.getErrorMessage().c_str());
  }
}
```

**Saída Serial Esperada (para um servidor que retorna `{"id":42,"status":"ok"}`):**

```text
Salvo #42 (ok)
```

---

## 2. Servidor Local (LAN) vs. Servidor em Nuvem (HTTPS)

| Destino | Construtor | Observações de TLS / Memória |
| :--- | :--- | :--- |
| **LAN local (Node.js, FastAPI, Home Assistant)** | `ESP32HTTPClient("http://192.168.1.50", 8080)` | HTTP puro — zero overhead de heap TLS (~45 KB economizados). |
| **API HTTPS na nuvem** | `ESP32HTTPClient("https://api.example.com")` | Chame `configTime(...)` para NTP, `client.setCACert(ROOT_CA_PEM)` e `client.requireValidatedTls(true)`. Chame `client.end()` antes de deep sleep. |

Veja o passo a passo de certificados em [Requisição HTTPS no ESP32: Com e Sem Certificado](esp32-https-request.md).

---

## 3. Autenticação Bearer em Requisições POST

`client.bearer(token)` envia `Authorization: Bearer <token>` em todas as requisições da instância. Também existem `client.apiKey("X-API-Key", key)` e `client.basic(user, password)`.

!!! warning "Não deixe tokens reais no repositório"
    Guarde senhas de WiFi e tokens em um arquivo `secrets.h` ignorado pelo git durante o desenvolvimento, ou grave em NVS nos dispositivos em produção.

---

## 4. Erros Comuns no POST JSON e Como Corrigir

| Código | Significado | Causa Típica e Correção |
| :--- | :--- | :--- |
| **`400`** | Bad Request | O servidor rejeitou alguma chave ou tipo. Confira os nomes, evite aspas não escapadas e inspecione o JSON gerado com `ESP32HTTPClient::toJson(reading)`. |
| **`401`** | Unauthorized | Token Bearer ou API key ausente, expirado ou inválido. Renove o token antes de reenviar. |
| **`415`** | Unsupported Media Type | O endpoint exige outro `Content-Type` (o padrão é `application/json`). Ajuste com `client.setContentType(...)`. |
| **`-1`** | Connection Refused | IP/porta errados, firewall bloqueando a porta `8080` ou servidor escutando apenas em `127.0.0.1` em vez de `0.0.0.0`. |
| **`-3`** | Send Payload Failed | O socket fechou durante o envio do corpo. Cheque o limite de payload do servidor e o sinal WiFi. |
| **`-11`** | Read Timeout | O servidor não respondeu dentro de `setTimeout()`. Aumente o timeout ou cheque a latência do backend. |

---

## Próximos Passos

- [Tutorial ESP32 JSON Parse](esp32-json-parse.md)
- [Requisição HTTPS no ESP32: Com e Sem Certificado](esp32-https-request.md)
- [Cliente de API REST no ESP32 com JSON e JWT](esp32-rest-api-client.md)
- [Desserializar JSON em Structs C++ no ESP32](../examples/struct-json.md)
