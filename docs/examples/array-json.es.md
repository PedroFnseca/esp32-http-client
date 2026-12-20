---
title: "Ejemplo de Parse de Arrays JSON por Índice en ESP32"
description: "Aprende a acceder a elementos específicos de un array JSON por índice directamente en variables de C++ en ESP32 sin cargar todo el payload."
keywords: "array JSON ESP32, parse índice array JSON ESP32, elemento array JSON HTTP ESP32, binding array JSON Arduino"
tags:
  - example
  - json
  - array
---
# Hacer Parse de Arrays JSON por Índice en ESP32

[:material-download: Instalar ESP32-HTTP-Client](../getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: Repositorio en GitHub](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

!!! tip "Guía completa de JSON"
    ¿Buscas una guía completa que cubra primitivos, objetos anidados, arrays, filtrado, structs y HTTPS? Lee el [Tutorial de Parse JSON en ESP32](../guides/esp32-json-parse.md).

Demuestra cómo extraer elementos específicos de una respuesta **JSON array** usando **segmentos de ruta con índices numéricos**.

**Código fuente:** [`examples/ArrayJSON/ArrayJSON.ino`](https://github.com/PedroFnseca/esp32-http-client/blob/main/examples/ArrayJSON/ArrayJSON.ino)

---

## API Utilizada

**Endpoint:** `GET https://jsonplaceholder.typicode.com/users`

**Parte relevante de la respuesta (array de objetos):**
```json
[
  {
    "id": 1,
    "name": "Leanne Graham",
    "address": { "city": "Gwenborough" }
  },
  {
    "id": 2,
    "name": "Ervin Howell",
    "address": { "city": "Wisokyburgh" }
  }
]
```

---

## Sketch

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
    char firstUserName[64];
    char secondUserCity[64];

    Serial.println("Obteniendo array de usuarios...");

    client.get("/users")
          .getBody("0.name",         firstUserName,  sizeof(firstUserName))
          .getBody("1.address.city", secondUserCity, sizeof(secondUserCity));

    if (client.getStatusCode() == 200) {
        Serial.printf("Nombre del primer usuario  : %s\n", firstUserName);
        Serial.printf("Ciudad del segundo usuario : %s\n", secondUserCity);
    } else {
        Serial.printf("Error: %d\n", client.getStatusCode());
    }

    delay(10000);
}
```

---

## Salida Esperada en el Monitor Serial

```
Conectado a WiFi
Obteniendo array de usuarios...
Nombre del primer usuario  : Leanne Graham
Ciudad del segundo usuario : Wisokyburgh
```

---

## Referencia de Sintaxis de Rutas

| Ruta | Qué resuelve |
| :--- | :--- |
| `"0.name"` | Campo `name` del **primer** elemento (índice 0) |
| `"1.name"` | Campo `name` del **segundo** elemento (índice 1) |
| `"1.address.city"` | Campo anidado `city` dentro de `address` del segundo elemento |
| `"0"` (con `String*`) | El primer elemento completo como cadena JSON sin procesar |

!!! note "Indexación base cero"
    Los índices de arrays son **base cero**, siguiendo la convención estándar de C.
