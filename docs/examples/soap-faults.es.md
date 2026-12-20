---
title: "Manejo de SOAP Fault en ESP32: Diagnosticar y Corregir"
description: "Detecta, diagnostica y corrige errores SOAP Fault en SOAP 1.1 y SOAP 1.2 en ESP32 usando SoapFault, getFault() y onFault() sin asignar un DOM XML."
keywords: "soap fault, esp32 soap fault, SOAP 1.1 fault, SOAP 1.2 fault, callback onFault, faultcode faultstring ESP32"
tags:
  - examples
  - soap
  - error-handling
  - troubleshooting
---

# Manejo de Errores SOAP Fault en ESP32: Diagnosticar y Corregir

[:material-download: Instalar ESP32-HTTP-Client](../getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: Repositorio en GitHub](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

Cuando un servicio web SOAP no puede procesar una petición, devuelve una respuesta XML con un elemento `<Fault>` (o `<soap:Fault>`), generalmente con HTTP `500 Internal Server Error`, aunque algunos servidores heredados devuelven HTTP `200` con un Fault dentro del envelope.

`ESP32-HTTP-Client` detecta automáticamente SOAP Faults de SOAP 1.1 y SOAP 1.2 durante el streaming XML, llena un struct `SoapFault` e invoca `.onFault(...)` sin asignar un árbol DOM XML.

---

## 1. Sketch Completo: Inspeccionar `SoapFault` y Manejar Callbacks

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
          Serial.printf("[onSuccess] Orden enviada (HTTP %d)\n", code);
        });

  if (fault.matched) {
    Serial.println("--- Detalles de SOAP Fault ---");
    Serial.printf("Code   : %s\n", fault.faultCode.c_str());
    Serial.printf("Reason : %s\n", fault.faultString.c_str());
    Serial.printf("Actor  : %s\n", fault.faultActor.c_str());
    Serial.printf("Detail : %s\n", fault.detail.c_str());
  }

  client.end();
}

void loop() {}
```

**Salida esperada en el Monitor Serial (cuando el servidor devuelve un SOAP Fault 1.1 con HTTP 500):**

```text
[onFault] [soap:Client] Invalid OrderId
[onError] HTTP 500: Internal Server Error
--- Detalles de SOAP Fault ---
Code   : soap:Client
Reason : Invalid OrderId
Actor  : http://api.example.com/orders
Detail : OrderId must be a positive integer
```

---

## 2. Orden Exacto de Ejecución de Callbacks

En `src/SoapRequest.cpp`, los callbacks se ejecutan en este orden exacto después de que finaliza la respuesta HTTP:

1. **`onResponse(code)`**: siempre se ejecuta primero (a nivel de petición, luego a nivel de cliente).
2. **`onFault(fault)`**: se ejecuta a continuación **si `fault.matched == true`**.
3. **`onSuccess(code)`**: se ejecuta **solo si `200 <= code < 300 && !fault.matched`**.
4. **`onError(code, msg)`**: se ejecuta en todos los demás casos, **incluido cuando se detecta un SOAP Fault dentro de una respuesta HTTP `200 OK`**.

---

## 3. Mapeo de Faults en SOAP 1.1 vs SOAP 1.2

| Campo de `SoapFault` | Elemento SOAP 1.1 | Elemento SOAP 1.2 |
| :--- | :--- | :--- |
| `faultCode` | `<faultcode>` | `<Code><Value>` |
| `faultString` | `<faultstring>` | `<Reason><Text>` |
| `faultActor` | `<faultactor>` | `<Node>` o `<Role>` |
| `detail` | `<detail>` | `<Detail>` |
| `matched` | `true` si se encuentra `<Fault>` | `true` si se encuentra `<Fault>` |

---

## 4. Causas Comunes de SOAP Fault y Soluciones

| Código Fault / Síntoma | Causa Típica | Cómo Solucionarlo |
| :--- | :--- | :--- |
| **`soap:Client` / `soap:Sender`** | Falta un namespace XML (`xmlns`), nombre de elemento incorrecto o valor de entrada inválido. | Verifica el esquema WSDL e incluye los prefijos de namespace exactos dentro de `.body(...)`. |
| **`soap:VersionMismatch`** | Enviar un envelope SOAP 1.1 a un endpoint SOAP 1.2 (o viceversa). | Ajusta `.version(SOAP_1_1)` o `.version(SOAP_1_2)` para que coincida con el endpoint del servicio. |
| **`SOAPAction` ausente o no coincidente** | El servicio no puede enrutar el header de la operación. | Pasa la URI exacta de la acción del WSDL a `.soapAction(...)` / `.action(...)`. |
| **`soap:Server` / `soap:Receiver`** | Excepción en el servidor o fallo transitorio del backend. | Registra `fault.faultString` y `fault.detail`, inspecciona el payload y reintenta con cuidado si la operación es idempotente. |
| **HTTP `-11` (`Read Timeout`) con `fault.matched == false`** | El transporte agotó el timeout antes de que llegara el XML. | Aumenta `.timeout(...)`. Consulta [Errores de Timeout y Callbacks](../guides/esp32-http-timeout-callback-errors.md). |

---

## Documentación Relacionada

- [Consumir Servicios Web SOAP](soap-requests.md)
- [Referencia de API de SoapRequest](../api/soaprequest.md)
- [Corregir Errores de Timeout y Callbacks](../guides/esp32-http-timeout-callback-errors.md)
