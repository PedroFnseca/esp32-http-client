---
title: "Parámetros de Ruta y Query String en URLs en ESP32"
description: "Aprende a definir parámetros de ruta (/users/{id}) y query strings (?key=val) dinámicamente en peticiones HTTP con ESP32HTTPClient."
keywords: "parámetro query URL ESP32, parámetro path ESP32, query string HTTP Arduino, parámetro REST ESP32"
tags:
  - example
  - url
  - query
  - path
  - parameters
---
# Parámetros de URL

Demuestra cómo usar parámetros de ruta (*path parameters*, ej. `/users/{id}`) y parámetros de consulta (*query parameters*, ej. `?page=2&limit=20`) de forma fluida.

**Código fuente:** [`examples/UrlParameters/UrlParameters.ino`](https://github.com/PedroFnseca/esp32-http-client/blob/main/examples/UrlParameters/UrlParameters.ino)

---

## Resumen

| Método | Sintaxis | Descripción |
| :--- | :--- | :--- |
| `.path(key, value)` | `client.get("/users/{id}").path("id", 15)` | Reemplaza marcadores en la ruta con valores formateados (`/users/15`). |
| `.query(key, value)` | `client.get("/users").query("page", 2)` | Agrega parámetros query string (`/users?page=2`). |

Ambos métodos soportan tipos de datos estándar de C/C++: `int`, `long`, `float`, `double`, `bool`, `const char*` y `char*`.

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
}

void loop() {
    // 1. Parámetros de ruta: GET /users/{id} -> GET /users/15
    Serial.println("\n--- [1] Ejemplo de Parámetros de Ruta ---");
    int userId = 15;
    char name[64] = {0};

    // Reemplaza {id} en la ruta con 15
    client.get("/users/{id}")
          .path("id", userId)
          .getBody("name", name, sizeof(name));

    if (client.isSuccess()) {
        Serial.printf("Parámetro de ruta resuelto -> Usuario: %s\n", name);
    }

    // 2. Parámetros query: GET /posts?userId=1&_limit=2
    Serial.println("\n--- [2] Ejemplo de Parámetros Query ---");
    char firstTitle[64] = {0};

    // Construye la URL: /posts?userId=1&_limit=2
    client.get("/posts")
          .query("userId", 1)
          .query("_limit", 2)
          .getBody("0.title", firstTitle, sizeof(firstTitle));

    if (client.isSuccess()) {
        Serial.printf("Parámetros query filtrados -> Título del primer post: %s\n", firstTitle);
    }

    // 3. Combinando parámetros de ruta y query
    Serial.println("\n--- [3] Path + Query Combinados ---");
    // Construye la URL: /users/1/posts?_limit=5&sort=desc
    client.get("/users/{userId}/posts")
          .path("userId", 1)
          .query("_limit", 5)
          .query("sort", "desc");

    if (client.isSuccess()) {
        Serial.println("¡Path y Query combinados ejecutados correctamente!");
    }

    delay(15000);
}
```

---

## Salida Esperada en el Monitor Serial

```
Conectado a WiFi

--- [1] Ejemplo de Parámetros de Ruta ---
Parámetro de ruta resuelto -> Usuario: Chelsey Dietrich

--- [2] Ejemplo de Parámetros Query ---
Parámetros query filtrados -> Título del primer post: sunt aut facere repellat provident occaecati excepturi optio reprehenderit

--- [3] Path + Query Combinados ---
¡Path y Query combinados ejecutados correctamente!
```

---

## Puntos Clave

- `.path("key", val)` reemplaza tanto `{key}` como `key` en la ruta de la URL.
- Múltiples llamadas a `.query("key", val)` gestionan automáticamente `?` para el primer parámetro y `&` para los siguientes.
- No se requieren asignaciones dinámicas de memoria ni código repetitivo de formateo de cadenas (`sprintf`, concatenación de `String`, etc.).
