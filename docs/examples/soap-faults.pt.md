---
title: "SOAP Fault no ESP32: Como Diagnosticar e Tratar Erros SOAP"
description: "Detecte, diagnostique e corrija erros SOAP Fault 1.1 e 1.2 no ESP32 usando SoapFault, getFault() e onFault() sem alocação de DOM XML."
keywords: "soap fault, soap fault esp32, erro SOAP 1.1 1.2, callback onFault, faultcode faultstring ESP32"
tags:
  - examples
  - soap
  - error-handling
  - troubleshooting
---

# SOAP Fault no ESP32: Como Diagnosticar e Tratar Erros SOAP

[:material-download: Instalar ESP32-HTTP-Client](../getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: Repositório no GitHub](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

Quando um web service SOAP não consegue processar uma requisição, ele retorna um XML contendo o elemento `<Fault>` (ou `<soap:Fault>`) — geralmente com HTTP `500 Internal Server Error`, embora alguns serviços legados devolvam HTTP `200` com o Fault dentro do envelope.

A `ESP32-HTTP-Client` detecta SOAP Faults 1.1 e 1.2 automaticamente durante o streaming XML, preenche a struct `SoapFault` e dispara `.onFault(...)` sem alocar um DOM XML na RAM.

---

## 1. Sketch Completo: Inspecionando `SoapFault` e Callbacks

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

ESP32HTTPClient client("https://api.example.com");

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  SoapFault fault;

  client.soap("/orders")
        .version(SOAP_1_1)
        .soapAction("http://example.com/SubmitOrder")
        .body("<m:SubmitOrder xmlns:m=\"http://example.com\"><m:OrderId>-1</m:OrderId></m:SubmitOrder>")
        .getFault(&fault)
        .onFault([](const SoapFault& f) {
          Serial.printf("[onFault] [%s] %s\n",
                        f.faultCode.c_str(),
                        f.faultString.c_str());
        })
        .onError([](int code, const char* msg) {
          Serial.printf("[onError] HTTP %d: %s\n", code, msg);
        })
        .onSuccess([](int code) {
          Serial.printf("[onSuccess] Pedido enviado (HTTP %d)\n", code);
        });

  if (fault.matched) {
    Serial.println("--- Detalhes do SOAP Fault ---");
    Serial.printf("Código  : %s\n", fault.faultCode.c_str());
    Serial.printf("Motivo  : %s\n", fault.faultString.c_str());
    Serial.printf("Actor   : %s\n", fault.faultActor.c_str());
    Serial.printf("Detalhe : %s\n", fault.detail.c_str());
  }

  client.end();
}

void loop() {}
```

**Saída Serial Esperada (quando o servidor retorna SOAP 1.1 Fault com HTTP 500):**

```text
[onFault] [soap:Client] Invalid OrderId
[onError] HTTP 500: Internal Server Error
--- Detalhes do SOAP Fault ---
Código  : soap:Client
Motivo  : Invalid OrderId
Actor   : http://api.example.com/orders
Detalhe : OrderId must be a positive integer
```

---

## 2. Ordem Exata de Execução dos Callbacks

Em `src/SoapRequest.cpp`, os callbacks executam nesta ordem após o fim da resposta HTTP:

1. **`onResponse(code)`** — executa sempre primeiro (por requisição, depois no cliente).
2. **`onFault(fault)`** — executa em seguida **se `fault.matched == true`**.
3. **`onSuccess(code)`** — executa **apenas se `200 <= code < 300 && !fault.matched`**.
4. **`onError(code, msg)`** — executa em todos os outros casos, **inclusive quando há um SOAP Fault dentro de um HTTP `200 OK`**.

---

## 3. Mapeamento entre SOAP 1.1 e SOAP 1.2

| Campo em `SoapFault` | Elemento SOAP 1.1 | Elemento SOAP 1.2 |
| :--- | :--- | :--- |
| `faultCode` | `<faultcode>` | `<Code><Value>` |
| `faultString` | `<faultstring>` | `<Reason><Text>` |
| `faultActor` | `<faultactor>` | `<Node>` ou `<Role>` |
| `detail` | `<detail>` | `<Detail>` |
| `matched` | `true` se `<Fault>` encontrado | `true` se `<Fault>` encontrado |

---

## 4. Causas Comuns de SOAP Fault e Correções

| Código / Sintoma | Causa Típica | Como Corrigir |
| :--- | :--- | :--- |
| **`soap:Client` / `soap:Sender`** | Namespace XML ausente (`xmlns`), nome de tag errado ou dado inválido. | Confira o WSDL e inclua os namespaces exatos dentro de `.body(...)`. |
| **`soap:VersionMismatch`** | Envio de envelope SOAP 1.1 para endpoint SOAP 1.2 (ou vice-versa). | Ajuste `.version(SOAP_1_1)` ou `.version(SOAP_1_2)` conforme o serviço. |
| **`SOAPAction` ausente ou incorreta** | O servidor não consegue rotear a operação. | Informe a URI exata do WSDL em `.soapAction(...)` / `.action(...)`. |
| **`soap:Server` / `soap:Receiver`** | Exceção interna ou falha temporária no backend. | Registre `fault.faultString` e `fault.detail` e repita só se a operação for idempotente. |
| **HTTP `-11` (`Read Timeout`) com `fault.matched == false`** | Falha de transporte antes da chegada do XML. | Aumente `.timeout(...)`. Veja [Erros de Timeout e Callback](../guides/esp32-http-timeout-callback-errors.md). |

---

## Documentação Relacionada

- [Consumindo Web Services SOAP](soap-requests.md)
- [Referência da Classe SoapRequest](../api/soaprequest.md)
- [Corrigir Erros de Timeout e Callback](../guides/esp32-http-timeout-callback-errors.md)
