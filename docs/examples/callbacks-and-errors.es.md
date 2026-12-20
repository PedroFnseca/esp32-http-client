---
title: "Ejemplo de Callbacks, Timeouts, Retries y Errores en ESP32"
description: "Aprende a manejar errores HTTP, configurar reintentos automáticos, ajustar timeouts y registrar callbacks de finalización en ESP32."
keywords: "manejo errores HTTP ESP32, timeout retry HTTP ESP32, callbacks HTTP ESP32, código estado HTTP Arduino ESP32"
tags:
  - example
  - callbacks
  - timeout
  - retry
  - errors
---
# Callbacks y Manejo de Errores

[:material-download: Instalar ESP32-HTTP-Client](../getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: Repositorio en GitHub](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

!!! tip "¿Solucionando errores de timeout?"
    ¿Ves síntomas de `"callback timed out"` o `-11` (`Read Timeout`)? Lee [Solucionar Errores de Timeout y Callback HTTP en ESP32](../guides/esp32-http-timeout-callback-errors.md).

Demuestra callbacks globales y por petición (`onSuccess`, `onError`, `onResponse`), configuración de timeouts, reintentos automáticos ante fallos de red, actualización de URL en tiempo de ejecución y verificación de códigos de estado de error.

**Código fuente:** [`examples/CallbacksAndErrors/CallbacksAndErrors.ino`](https://github.com/PedroFnseca/esp32-http-client/blob/main/examples/CallbacksAndErrors/CallbacksAndErrors.ino)

---

## Resumen

| Funcionalidad | Sintaxis | Descripción |
| :--- | :--- | :--- |
| **Callback de Éxito** | `.onSuccess([](int code){ ... })` | Se ejecuta cuando la petición devuelve HTTP 2xx. |
| **Callback de Error** | `.onError([](int code, const char* msg){ ... })` | Se ejecuta cuando la petición falla (`code < 200 \|\| code >= 400`). |
| **Callback de Respuesta** | `.onResponse([](int code){ ... })` | Se ejecuta al finalizar la petición independientemente del resultado. |
| **Timeout** | `.timeout(3000)` / `client.setTimeout(5000)` | Configura el `timeout` de red en milisegundos. |
| **Máx. Retries** | `.retry(2)` / `client.setMaxRetry(3)` | Cantidad de reintentos automáticos ante fallo de red. |
| **URL en Ejecución** | `client.setUrl("https://api.v2.com")` | Redirige dinámicamente el cliente a una nueva URL de host. |
| **Verificación de Estado** | `client.isSuccess()`, `client.hasError()` | Helpers booleanos para inspeccionar el estado de la respuesta. |

---

## Sketch Completo

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";

ESP32HTTPClient client("https://jsonplaceholder.typicode.com");

void setup() {
    Serial.begin(115200);

    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println("\nConectado a WiFi");

    // Callbacks globales en la instancia del cliente
    client.onSuccess([](int statusCode) {
        Serial.printf("[Callback Global] Éxito con HTTP %d\n", statusCode);
    });

    client.onError([](int errorCode, const char* message) {
        Serial.printf("[Callback Global] Error (%d): %s\n", errorCode, message);
    });

    client.onResponse([](int statusCode) {
        Serial.printf("[Callback Global] Petición completada, estado: %d\n", statusCode);
    });
}

void loop() {
    // 1. Callbacks por petición, timeout y retry personalizados
    Serial.println("\n--- [1] Petición con Callbacks y Timeout/Retry ---");
    int id = 0;

    client.get("/todos/1")
          .timeout(3000)   // Timeout de 3 segundos para esta petición
          .retry(2)        // Reintentar hasta 2 veces ante fallo de red
          .onSuccess([](int code) {
              Serial.printf("[Callback de Petición] Todo obtenido correctamente (HTTP %d)\n", code);
          })
          .onError([](int code, const char* message) {
              Serial.printf("[Callback de Petición] Falló (%d): %s\n", code, message);
          })
          .getBody("id", &id);

    // 2. Comprobaciones de manejo de errores
    Serial.println("\n--- [2] Manejando Error (404 Not Found) ---");
    client.get("/non_existent_endpoint");

    if (client.hasError()) {
        Serial.printf("Error detectado: HTTP %d (%s)\n",
                      client.getStatusCode(),
                      client.getErrorMessage().c_str());
    }

    // 3. Cambio de URL destino en tiempo de ejecución
    Serial.println("\n--- [3] Cambiando URL en tiempo de ejecución ---");
    client.setUrl("https://httpbin.org");
    client.get("/status/200");

    if (client.isSuccess()) {
        Serial.printf("Cambio exitoso a %s (HTTP %d)\n",
                      client.getBaseUrl(),
                      client.getStatusCode());
    }

    // Restaurar para la siguiente iteración de loop
    client.setUrl("https://jsonplaceholder.typicode.com");

    delay(15000);
}
```

---

## Salida Esperada en el Monitor Serial

```
Conectado a WiFi

--- [1] Petición con Callbacks y Timeout/Retry ---
[Callback Global] Éxito con HTTP 200
[Callback de Petición] Todo obtenido correctamente (HTTP 200)
[Callback Global] Petición completada, estado: 200

--- [2] Manejando Error (404 Not Found) ---
[Callback Global] Error (404): Not Found
[Callback Global] Petición completada, estado: 404
Error detectado: HTTP 404 (Not Found)

--- [3] Cambiando URL en tiempo de ejecución ---
[Callback Global] Éxito con HTTP 200
[Callback Global] Petición completada, estado: 200
Cambio exitoso a https://httpbin.org (HTTP 200)
```

---

## Puntos Clave

- Los `callback`s reciben el código de estado HTTP exacto (ej. `200`, `404`, `500`) o el código de error negativo estándar (ej. `HTTPC_ERROR_CONNECTION_REFUSED`).
- `client.getErrorMessage()` proporciona contexto legible para cualquier error sin depender de códigos numéricos crípticos.
