---
title: "Autenticación HTTP en ESP32 (Bearer JWT, Basic y API Key)"
description: "Ejemplo completo para autenticar peticiones API REST en ESP32 usando tokens Bearer, HTTP Basic Auth y headers API Key."
keywords: "autenticación HTTP ESP32, Bearer token ESP32, ejemplo Basic Auth ESP32, header API key ESP32"
tags:
  - example
  - auth
  - bearer
  - basic
  - api-key
---
# Helpers de Autenticación

[:material-download: Instalar ESP32-HTTP-Client](../getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: Repositorio en GitHub](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

!!! tip "Guía completa de login REST + JWT"
    Consulta un flujo completo de inicio de sesión, extracción de `access_token` y renovación ante `401` en la [Guía Cliente API REST y Auth JWT en ESP32](../guides/esp32-rest-api-client.md).

Demuestra cómo autenticar peticiones usando tokens Bearer / JWT, HTTP Basic Auth y headers personalizados API Key.

**Código fuente:** [`examples/AuthHelpers/AuthHelpers.ino`](https://github.com/PedroFnseca/esp32-http-client/blob/main/examples/AuthHelpers/AuthHelpers.ino)

---

## Resumen

El cliente ofrece helpers dedicados que configuran headers de autorización persistentes para todas las peticiones posteriores:

| Método Helper | Header Generado | Descripción |
| :--- | :--- | :--- |
| `client.bearer(token)` | `Authorization: Bearer <token>` | Para tokens Bearer JWT y OAuth2. |
| `client.basic(user, pass)` | `Authorization: Basic <base64>` | Codifica automáticamente las credenciales en Base64. |
| `client.apiKey(name, key)` | `<name>: <key>` | Configura cualquier header API Key (ej. `X-API-Key`). |
| `client.cookie(name, value)` | `Cookie: <name>=<value>` | Define o agrega al header `Cookie` (encadenable). |
| `client.setHeader(name, val)` | `<name>: <val>` | Define cualquier header HTTP persistente genérico. |

---

## Sketch Completo

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";

ESP32HTTPClient client("https://httpbin.org");

void setup() {
    Serial.begin(115200);

    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println("\nConectado a WiFi");
}

void loop() {
    char authHeader[128] = {0};

    // 1. Autenticación con Bearer Token
    Serial.println("\n--- [1] Probando Bearer Token ---");
    client.bearer("eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9.sampleToken");
    client.get("/bearer").getBody("token", authHeader, sizeof(authHeader));

    if (client.isSuccess()) {
        Serial.printf("Bearer autenticado -> Token verificado por el servidor\n");
    }

    // 2. Autenticación HTTP Basic (Usuario + Contraseña)
    Serial.println("\n--- [2] Probando HTTP Basic Auth ---");
    client.basic("admin", "secret123");
    client.get("/basic-auth/admin/secret123");

    if (client.isSuccess()) {
        Serial.println("Basic Auth exitoso -> 200 OK");
    }

    // 3. Autenticación con Header API Key
    Serial.println("\n--- [3] Probando Header API Key ---");
    client.apiKey("X-API-KEY", "my-super-secret-api-key-9988");
    client.get("/headers").getBody("headers.X-Api-Key", authHeader, sizeof(authHeader));

    if (client.isSuccess()) {
        Serial.printf("API Key enviada -> El servidor recibió: %s\n", authHeader);
    }

    delay(15000);
}
```

---

## Salida Esperada en el Monitor Serial

```
Conectado a WiFi

--- [1] Probando Bearer Token ---
Bearer autenticado -> Token verificado por el servidor

--- [2] Probando HTTP Basic Auth ---
Basic Auth exitoso -> 200 OK

--- [3] Probando Header API Key ---
API Key enviada -> El servidor recibió: my-super-secret-api-key-9988
```

---

## Puntos Clave

- Los headers de autenticación configurados con `bearer()`, `basic()`, `apiKey()` o `setHeader()` **persisten** en todas las peticiones realizadas por esa instancia del cliente.
- `client.basic()` codifica el usuario y la contraseña sobre la marcha, eliminando la necesidad de codificar en Base64 manualmente.
