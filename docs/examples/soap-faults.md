---
title: "ESP32 SOAP Fault Handling: Diagnose & Fix SOAP Fault Errors"
description: "Detect, diagnose, and fix SOAP 1.1 and SOAP 1.2 Fault errors on ESP32 using SoapFault, getFault(), and onFault() without XML DOM allocation."
keywords: "soap fault, esp32 soap fault, SOAP 1.1 fault, SOAP 1.2 fault, onFault callback, faultcode faultstring ESP32"
tags:
  - examples
  - soap
  - error-handling
  - troubleshooting
---

# ESP32 SOAP Fault Error Handling: Diagnose and Fix SOAP Faults

[:material-download: Install ESP32-HTTP-Client](../getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: GitHub Repository](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

When a SOAP web service cannot process a request, it returns an XML response containing a `<Fault>` (or `<soap:Fault>`) element — typically with HTTP `500 Internal Server Error`, though some legacy servers return HTTP `200` with a Fault inside the envelope.

`ESP32-HTTP-Client` detects SOAP 1.1 and SOAP 1.2 Faults automatically during XML streaming, populates a `SoapFault` struct, and invokes `.onFault(...)` without allocating an XML DOM tree.

---

## 1. Complete Sketch: Inspecting `SoapFault` and Handling Callbacks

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
          Serial.printf("[onSuccess] Order submitted (HTTP %d)\n", code);
        });

  if (fault.matched) {
    Serial.println("--- SOAP Fault Details ---");
    Serial.printf("Code   : %s\n", fault.faultCode.c_str());
    Serial.printf("Reason : %s\n", fault.faultString.c_str());
    Serial.printf("Actor  : %s\n", fault.faultActor.c_str());
    Serial.printf("Detail : %s\n", fault.detail.c_str());
  }

  client.end();
}

void loop() {}
```

**Expected Serial Output (when server returns a SOAP 1.1 Fault with HTTP 500):**

```text
[onFault] [soap:Client] Invalid OrderId
[onError] HTTP 500: Internal Server Error
--- SOAP Fault Details ---
Code   : soap:Client
Reason : Invalid OrderId
Actor  : http://api.example.com/orders
Detail : OrderId must be a positive integer
```

---

## 2. Exact Callback Execution Order

In `src/SoapRequest.cpp`, callbacks run in this exact order after the HTTP response finishes:

1. **`onResponse(code)`** — always runs first (request-level, then client-level).
2. **`onFault(fault)`** — runs next **if `fault.matched == true`**.
3. **`onSuccess(code)`** — runs **only if `200 <= code < 300 && !fault.matched`**.
4. **`onError(code, msg)`** — runs in all other cases, **including when a SOAP Fault is detected inside an HTTP `200 OK` response**.

---

## 3. SOAP 1.1 vs SOAP 1.2 Fault Mapping

| `SoapFault` Field | SOAP 1.1 Element | SOAP 1.2 Element |
| :--- | :--- | :--- |
| `faultCode` | `<faultcode>` | `<Code><Value>` |
| `faultString` | `<faultstring>` | `<Reason><Text>` |
| `faultActor` | `<faultactor>` | `<Node>` or `<Role>` |
| `detail` | `<detail>` | `<Detail>` |
| `matched` | `true` if `<Fault>` found | `true` if `<Fault>` found |

---

## 4. Common SOAP Fault Causes & Fixes

| Fault Code / Symptom | Typical Cause | How to Fix |
| :--- | :--- | :--- |
| **`soap:Client` / `soap:Sender`** | Missing XML namespace (`xmlns`), wrong element name, or invalid input value. | Verify the WSDL schema and include exact namespace prefixes inside `.body(...)`. |
| **`soap:VersionMismatch`** | Sending a SOAP 1.1 envelope to a SOAP 1.2 endpoint (or vice versa). | Match `.version(SOAP_1_1)` or `.version(SOAP_1_2)` to the service endpoint. |
| **Missing / mismatched `SOAPAction`** | Service cannot route the operation header. | Pass the exact action URI from the WSDL to `.soapAction(...)` / `.action(...)`. |
| **`soap:Server` / `soap:Receiver`** | Server-side exception or transient backend failure. | Log `fault.faultString` and `fault.detail`, inspect payload, and retry carefully if idempotent. |
| **HTTP `-11` (`Read Timeout`) with `fault.matched == false`** | Transport timed out before XML arrived. | Increase `.timeout(...)`. See [Timeout & Callback Errors](../guides/esp32-http-timeout-callback-errors.md). |

---

## Related Documentation

- [Consuming SOAP Web Services](soap-requests.md)
- [SoapRequest API Reference](../api/soaprequest.md)
- [Fix Timeout & Callback Errors](../guides/esp32-http-timeout-callback-errors.md)
