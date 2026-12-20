---
title: "Cliente REST API en ESP32: JSON, JWT y Bearer Auth"
description: "Tutorial completo de cliente REST API para ESP32 con GET, POST, PUT, PATCH, DELETE, binding JSON directo, login/renovación JWT Bearer, Basic Auth y API keys."
keywords: "cliente rest api esp32, ejemplo rest api esp32, autenticacion jwt esp32, bearer token esp32, autenticacion api json esp32, cliente rest arduino esp32"
tags:
  - guide
  - rest
  - auth
  - jwt
---

# Ejemplo de Cliente REST API en ESP32 con JSON y Autenticación JWT

[:material-download: Instalar ESP32-HTTP-Client](../getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: Repositorio en GitHub](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

`ESP32-HTTP-Client` te ofrece un **cliente REST API para ESP32** completo con verbos fluidos (`get`, `post`, `put`, `patch`, `del`), constructores de parámetros de ruta y query string, binding JSON *zero-copy* y helpers de autenticación integrados (`bearer`, `basic`, `apiKey`, `cookie`).

---

## Respuesta Rápida: Sketch Completo de REST + Login JWT Bearer

Este sketch inicia sesión con `POST /auth/login`, extrae el `access_token` directamente en un buffer `char`, configura `client.bearer(token)` y ejecuta llamadas autenticadas `GET`, `PATCH` y `DELETE` con flujo de renovación ante `401 Unauthorized`:

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// Guarda tus credenciales en un secrets.h ignorado por git o en NVS en proyectos reales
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

  Serial.printf("Login falló (%d): %s\n",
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
    Serial.printf("Config -> interval=%ds, mode=%s\n", intervalSec, mode);
  } else {
    Serial.printf("GET falló (%d): %s\n",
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

  // En producción, llama a configTime() y client.setCACert(ROOT_CA_PEM) aquí.
  client.setTimeout(10000);

  if (loginAndStoreToken()) {
    fetchDeviceConfig(42);

    // Actualizar un recurso (PATCH)
    client.patch("/devices/{id}")
          .path("id", 42)
          .body("mode", "active");

    // Eliminar un recurso (DELETE)
    client.del("/devices/{id}/alerts/old")
          .path("id", 42);
  }

  client.end();
}

void loop() {}
```

**Salida Serial Esperada (contra una API REST/JWT compatible):**

```text
Config -> interval=60s, mode=active
```

---

## Métodos de Autenticación Soportados

Cada helper de la tabla guarda una cabecera persistente en la instancia de `ESP32HTTPClient` y la envía en todas las peticiones posteriores:

| Método | Cabecera Enviada | Caso de Uso Típico |
| :--- | :--- | :--- |
| `client.bearer(token)` | `Authorization: Bearer <token>` | Tokens de acceso JWT / OAuth2 |
| `client.basic(user, pass)` | `Authorization: Basic <base64>` | Usuario + contraseña (codificado en Base64 automáticamente) |
| `client.apiKey(name, key)` | `<name>: <key>` | Cabeceras personalizadas (ej. `X-API-Key`) |
| `client.cookie(name, val)` | `Cookie: <name>=<val>` | Cookies de sesión (encadenable para múltiples cookies) |
| `client.setHeader(name, val)` | `<name>: <val>` | Cualquier cabecera HTTP persistente personalizada |

!!! warning "Límite de longitud para JWT y cabeceras (256 bytes)"
    Internamente, `HttpHeader::value` es un arreglo fijo de `256` bytes (`255` caracteres + terminador nulo) y `bearer()` antepone `"Bearer "` (7 bytes). Esto significa que **`client.bearer()` soporta tokens de hasta ~248 caracteres**. Si tu proveedor de identidad emite JWTs RS256/ES256 más largos, usa tokens HS256 compactos, tokens opacos cortos o intercambia el JWT en un API gateway ligero.

---

## Parámetros de Ruta, Query Parameters y Verbos CRUD

- **Placeholders de ruta:** `.path("id", 42)` reemplaza `{id}` dentro de `"/devices/{id}"`.
- **Query string:** `.query("page", 2).query("limit", 10)` agrega `?page=2&limit=10`.
- **Verbos HTTP:** `client.get()`, `client.post()`, `client.put()` (alias `client.update()`), `client.patch()` y `client.del()`.

---

## Lista de Verificación de Seguridad para Clientes REST en ESP32

1. **Valida siempre los certificados TLS** con `setCACert()` o `setCACertBundle()` y sincronización NTP antes de enviar tokens Bearer o contraseñas — nunca combines credenciales reales con `setInsecure()`. Consulta el [Tutorial HTTPS Request en ESP32](esp32-https-request.md).
2. **Nunca subas credenciales ni secretos JWT** al control de versiones; usa un `secrets.h` ignorado por git en local o aprovisionamiento por NVS en producción.
3. **Maneja `401 Unauthorized` correctamente** volviendo a autenticarte una sola vez antes de reintentar (nunca hagas bucles infinitos ante credenciales inválidas).

---

## Siguientes Pasos

- [Ejemplo de Helpers de Autenticación](../examples/auth-helpers.md)
- [Ejemplo de Operaciones CRUD](../examples/crud-operations.md)
- [Tutorial JSON Parse en ESP32](esp32-json-parse.md)
- [Tutorial POST JSON en ESP32](esp32-post-json.md)
- [Tutorial HTTPS Request en ESP32](esp32-https-request.md)
