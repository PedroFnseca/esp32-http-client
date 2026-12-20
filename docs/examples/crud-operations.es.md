---
title: "Ejemplo CRUD REST en ESP32 (GET, POST, PUT, PATCH, DELETE)"
description: "Sketch completo en C++ para Arduino que demuestra operaciones CRUD en APIs REST (GET, POST, PUT, PATCH, DELETE) en ESP32 sin asignación en el heap."
keywords: "ejemplo CRUD ESP32, API REST ESP32 GET POST PUT DELETE, sketch HTTP Arduino ESP32, CRUD HTTP client ESP32"
tags:
  - example
  - crud
  - get
  - post
  - put
  - patch
  - delete
  - http
---
# Operaciones CRUD

Demuestra los métodos principales de HTTP REST (`GET`, `POST`, `PUT`, `PATCH`, `DELETE`) en un único sketch consolidado.

**Código fuente:** [`examples/RestCrud/RestCrud.ino`](https://github.com/PedroFnseca/esp32-http-client/blob/main/examples/RestCrud/RestCrud.ino)

---

## Resumen

| Método | Función | Descripción |
| :--- | :--- | :--- |
| `GET` | `client.get(path)` | Obtiene y vincula datos de recursos remotos. |
| `POST` | `client.post(path)` | Envía un payload JSON para crear un nuevo recurso. |
| `PUT` | `client.put(path)` / `client.update(path)` | Reemplaza un recurso con un payload actualizado. |
| `PATCH` | `client.patch(path)` | Actualiza parcialmente campos de un recurso existente. |
| `DELETE` | `client.del(path)` | Elimina un recurso remoto. |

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
    // 1. GET: Leer recurso
    Serial.println("\n--- [GET] Leyendo Todo #1 ---");
    int id = 0;
    int userId = 0;
    char title[64] = {0};
    bool completed = false;

    client.get("/todos/1")
          .getBody("id", &id)
          .getBody("userId", &userId)
          .getBody("title", title, sizeof(title))
          .getBody("completed", &completed);

    if (client.isSuccess()) {
        Serial.printf("GET 200 OK -> ID: %d, Usuario: %d, Título: %s, Completado: %s\n",
                      id, userId, title, completed ? "true" : "false");
    }

    // 2. POST: Crear recurso
    Serial.println("\n--- [POST] Creando Post ---");
    int newId = 0;
    client.post("/posts")
          .body("title",  "ESP32 REST Client")
          .body("body",   "Fluent embedded HTTP client")
          .body("userId", 1)
          .getBody("id", &newId);

    if (client.isSuccess()) {
        Serial.printf("POST Creado -> Nuevo ID: %d\n", newId);
    }

    // 3. PUT: Actualización completa del recurso
    Serial.println("\n--- [PUT] Actualizando Post #1 ---");
    client.put("/posts/1")
          .body("id",     1)
          .body("title",  "Updated Title")
          .body("body",   "Updated Content")
          .body("userId", 1);

    if (client.isSuccess()) {
        Serial.println("PUT Actualizado -> Recurso actualizado correctamente");
    }

    // 4. PATCH: Actualización parcial
    Serial.println("\n--- [PATCH] Actualización parcial de Post #1 ---");
    client.patch("/posts/1")
          .body("title", "Patched Title Only");

    if (client.isSuccess()) {
        Serial.println("PATCH Éxito -> Campo título modificado");
    }

    // 5. DELETE: Eliminar recurso
    Serial.println("\n--- [DELETE] Eliminando Post #1 ---");
    client.del("/posts/1");

    if (client.isSuccess()) {
        Serial.println("DELETE Éxito -> Recurso eliminado");
    }

    delay(15000);
}
```

---

## Salida Esperada en el Monitor Serial

```
Conectado a WiFi

--- [GET] Leyendo Todo #1 ---
GET 200 OK -> ID: 1, Usuario: 1, Título: delectus aut autem, Completado: false

--- [POST] Creando Post ---
POST Creado -> Nuevo ID: 101

--- [PUT] Actualizando Post #1 ---
PUT Actualizado -> Recurso actualizado correctamente

--- [PATCH] Actualización parcial de Post #1 ---
PATCH Éxito -> Campo título modificado

--- [DELETE] Eliminando Post #1 ---
DELETE Éxito -> Recurso eliminado
```

---

## Puntos Clave

- Todos los métodos HTTP devuelven un objeto fluido [`RestRequest`](../api/restrequest.md) que se ejecuta al final de la sentencia o cuando se llama a `.getBody()`.
- `client.isSuccess()` comprueba cómodamente si el código de respuesta está dentro del rango `200..299`.
- `.body(key, value)` se puede encadenar varias veces para serializar cuerpos JSON directamente sin asignar documentos JSON en memoria.
