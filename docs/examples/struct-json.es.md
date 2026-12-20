---
title: "Ejemplo Struct a JSON en ESP32 (Serialización Directa)"
description: "Aprende a mapear structs de C++ directamente a payloads JSON y hacer parse de respuestas HTTP en campos de struct en ESP32 sin usar heap."
keywords: "mapeo struct JSON ESP32, serialización struct C++ ESP32, deserialización JSON ESP32, payload HTTP struct Arduino"
tags:
  - example
  - struct
  - json
  - serialization
  - deserialization
---
# Deserializar JSON en Structs de C++ en ESP32

[:material-download: Instalar ESP32-HTTP-Client](../getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: Repositorio en GitHub](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

!!! tip "Guía completa de JSON"
    ¿Buscas una guía completa que cubra primitivos, objetos anidados, arrays, POST JSON y HTTPS? Lee el [Tutorial de Parse JSON en ESP32](../guides/esp32-json-parse.md).

Demuestra la serialización y deserialización bidireccional entre `struct`s de C++ y payloads JSON con cero asignaciones dinámicas de documentos.

**Código fuente:** [`examples/StructJson/StructJson.ino`](https://github.com/PedroFnseca/esp32-http-client/blob/main/examples/StructJson/StructJson.ino)

---

## Resumen

Al agregar la macro `REST_JSON_MAP` dentro de la definición de tu `struct`, puedes:
1. **Enviar structs directamente en el cuerpo de la petición:** `client.post("/todos").body(newTodo);`
2. **Llenar structs directamente desde respuestas HTTP:** `client.get("/todos/1").getBody(&todo);`
3. **Convertir fuera de peticiones HTTP:** `ESP32HTTPClient::toJson(obj)` y `ESP32HTTPClient::fromJson(json, &obj)`.

---

## Sketch Completo

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";

ESP32HTTPClient client("https://jsonplaceholder.typicode.com");

// Declarar struct mapeado
struct Todo {
    int id = 0;
    int userId = 0;
    char title[64] = {0};
    bool completed = false;

    REST_JSON_MAP(
        REST_FIELD(id),
        REST_FIELD(userId),
        REST_FIELD(title),
        REST_FIELD(completed)
    )
};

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
    Todo todo;

    // 1. Obtener JSON remoto directamente en un struct
    Serial.println("\n--- [1] Obteniendo Todo como Struct ---");
    client.get("/todos/1").getBody(&todo);

    if (client.isSuccess()) {
        Serial.printf("Struct llenado -> ID: %d, Usuario: %d, Título: %s, Completado: %s\n",
                      todo.id, todo.userId, todo.title, todo.completed ? "true" : "false");
    }

    // 2. Enviar un struct como cuerpo JSON de la petición
    Serial.println("\n--- [2] Enviando Todo desde Struct ---");
    Todo newTodo;
    newTodo.userId = 1;
    newTodo.id = 101;
    strncpy(newTodo.title, "Build awesome IoT device", sizeof(newTodo.title));
    newTodo.completed = false;

    Todo responseTodo;
    client.post("/todos")
          .body(newTodo)
          .getBody(&responseTodo);

    if (client.isSuccess()) {
        Serial.printf("Struct enviado -> ID de recurso creado: %d\n", responseTodo.id);
    }

    // 3. Conversión JSON independiente
    Serial.println("\n--- [3] Conversión Independiente de Struct a JSON String ---");
    String jsonString = ESP32HTTPClient::toJson(newTodo);
    Serial.printf("JSON serializado: %s\n", jsonString.c_str());

    delay(15000);
}
```

---

## Salida Esperada en el Monitor Serial

```
Conectado a WiFi

--- [1] Obteniendo Todo como Struct ---
Struct llenado -> ID: 1, Usuario: 1, Título: delectus aut autem, Completado: false

--- [2] Enviando Todo desde Struct ---
Struct enviado -> ID de recurso creado: 101

--- [3] Conversión Independiente de Struct a JSON String ---
JSON serializado: {"id":101,"userId":1,"title":"Build awesome IoT device","completed":false}
```

---

## Puntos Clave

- Los campos ausentes en las respuestas JSON dejan intactos los valores por defecto de los miembros del `struct`.
- Los valores `null` en JSON se manejan automáticamente sin fallos ni corrupción de memoria.
- Los campos adicionales desconocidos en el JSON se ignoran de forma segura.
