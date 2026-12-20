---
title: "Errores Callback Timed Out y Read Timeout (-11) en ESP32"
description: "Diagnostica y corrige síntomas de callback timed out, HTTPC_ERROR_READ_TIMEOUT (-11), HTTP 408/504, bucles de retry y callbacks bloqueantes en ESP32-HTTP-Client."
keywords: "callback timed out, esp32 http read timeout -11, HTTPC_ERROR_READ_TIMEOUT, esp32 http timeout callback, esp32 408 504 timeout"
tags:
  - guide
  - troubleshooting
  - errors
  - timeout
---

# Solucionar Errores de "Callback Timed Out" y Read Timeout (-11) en ESP32

[:material-download: Instalar ESP32-HTTP-Client](../getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: Repositorio en GitHub](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

**`ESP32-HTTP-Client` no emite literalmente la cadena `"callback timed out"`.** Si estás buscando ese error en peticiones HTTP con ESP32, la causa real viene de uno de estos dos lugares:

1. **Códigos de timeout de red/HTTP** entregados a tu callback `onError(code, message)`: **`-11` (`Read Timeout`)**, **`408` (`Request Timeout`)**, **`504` (`Gateway Timeout`)** o **`-5` (`Connection Lost`)**.
2. **Una operación bloqueante dentro de un callback síncrono** (o una espera larga de `timeout × (1 + maxRetry)`) que dispara el timer de un framework externo, un webhook o el watchdog del ESP32.

---

## Códigos Exactos de Timeout y Conexión Emitidos por `ESP32-HTTP-Client`

Todos los códigos devueltos por `client.getStatusCode()` / `ESP32HTTPClient::errorToString(code)` en `src/ESP32HTTPClient.cpp`:

| Código | Texto Devuelto por la Librería | Cuándo Ocurre |
| :---: | :--- | :--- |
| **`-11`** | `Read Timeout` | El servidor aceptó la petición pero dejó de enviar bytes antes de cumplirse `timeoutMs` (`HTTPC_ERROR_READ_TIMEOUT`). |
| **`-1`** | `Connection Refused` | Host inalcanzable, puerto incorrecto o fallo en el handshake TCP/TLS (revisa `getTlsErrorHint()` en HTTPS). |
| **`-5`** | `Connection Lost` | La conexión TCP se cerró inesperadamente a mitad de la respuesta. |
| **`408`** | `Request Timeout` | El servidor agotó el tiempo esperando a que el ESP32 terminara de enviar la petición. |
| **`504`** | `Gateway Timeout` | Un proxy/gateway intermedio agotó el tiempo esperando respuesta de la API backend. |

---

## Cómo Funcionan Realmente Timeouts, Reintentos y Callbacks

- **`setTimeout(uint16_t timeoutMs)`** tiene un valor por defecto de **`60000` ms** (60 segundos). Como el parámetro es `uint16_t`, el valor máximo es **`65535` ms**.
- **`.retry(maxRetry)` / `setMaxRetry(maxRetry)`** tiene un valor por defecto de **`1` reintento** (2 intentos totales). **Los reintentos solo se activan cuando `code < 0`** (errores de cliente/transporte como `-11` o `-5`), nunca ante HTTP `408`/`504`.
  - El tiempo total de bloqueo en el peor caso es aproximadamente `(1 + maxRetry) × timeoutMs`. Con `timeout(30000)` y `retry(2)`, una llamada que falle puede bloquear tu tarea hasta por **~90 segundos**.
- **Los callbacks se ejecutan de forma síncrona** dentro de `RestRequest::~RestRequest()` **después** de `http.end()`. Cualquier `delay()`, E/S pesada o llamada HTTP anidada dentro de `onSuccess`, `onError` u `onResponse` retrasa el retorno a `loop()`.

---

## Sketch de Diagnóstico: Timeout, Retry y Métricas de Observabilidad

Usa `onObservability()` junto con `onError()` para ver exactamente `totalTimeMs`, `ttfbMs`, `retries` y la variación del heap en cada petición:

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

  client.setTimeout(5000); // 5s por intento
  client.setMaxRetry(1);   // Máximo 2 intentos (~10s en el peor caso)
}

void loop() {
  // httpbin /delay/8 espera 8s -> dispara -11 Read Timeout con timeout de 5s
  client.get("/delay/8")
        .timeout(5000)
        .retry(1)
        .onError([](int code, const char* msg) {
          // ¡Mantén los callbacks cortos y no bloqueantes!
          Serial.printf("Error en la petición (%d): %s\n", code, msg);
        })
        .onSuccess([](int code) {
          Serial.printf("Petición OK: HTTP %d\n", code);
        });

  delay(15000);
}
```

**Salida Serial Esperada:**

```text
Error en la petición (-11): Read Timeout
[Metrics] total=10420ms ttfb=10420ms retries=1 rx=0B heap=234120->234120
```

*(Los milisegundos exactos y el heap variarán según la latencia de red y la placa.)*

---

## Checklist: Causa → Diagnóstico → Solución

| Causa | Cómo Diagnosticar | Cómo Solucionar |
| :--- | :--- | :--- |
| **API lenta / endpoint de LLM** | `code == -11` y `ttfbMs ≈ timeoutMs` | Aumenta el timeout por petición (ej. `.timeout(30000)` para APIs de LLM). |
| **Multiplicador de retry bloqueando demasiado** | `retries > 0` y `totalTimeMs ≈ (1 + retries) × timeoutMs` | Reduce `.retry(0)` o ajusta `.timeout(...)` para que el peor caso quede debajo del límite de tu watchdog o tarea. |
| **Trabajo bloqueante dentro del callback** | La petición tuvo éxito, pero `loop()` o quien la llama se queda sin tiempo | Activa una bandera o copia los datos dentro de `onSuccess`/`onError` y ejecuta el trabajo pesado en `loop()` al volver. |
| **Socket Keep-Alive obsoleto** | La primera petición funciona; una posterior se cuelga y devuelve `-5` o `-11` | Llama a `client.end()` antes de periodos largos de inactividad (`delay()`, *deep sleep*) para que la siguiente llamada abra un socket nuevo. |
| **WiFi débil / bloqueo en TLS** | `ttfbMs` alto y errores `-1`/`-11` intermitentes | Imprime `WiFi.RSSI()`, revisa firewall/DNS y verifica errores TLS con `client.getTlsErrorHint()`. |

---

## Siguientes Pasos

- [Ejemplo de Callbacks y Manejo de Errores](../examples/callbacks-and-errors.md)
- [Tutorial HTTPS Request en ESP32](esp32-https-request.md)
- [FAQ y Solución de Problemas](../faq.md)
