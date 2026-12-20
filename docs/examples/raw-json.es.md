---
title: "Capturar JSON Raw y Sub-Objetos en ESP32 (Ejemplo)"
description: "Ejemplo para capturar strings JSON sin parsear (raw) o sub-objetos completos en una variable String de Arduino en ESP32."
keywords: "ESP32 JSON raw string, capturar JSON raw ESP32, Arduino String payload JSON, respuesta HTTP raw ESP32"
tags:
  - example
  - json
  - raw
---
# Capturar Objetos y Arrays JSON Raw en ESP32

[:material-download: Instalar ESP32-HTTP-Client](../getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: Repositorio en GitHub](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

!!! tip "Guía completa de JSON"
    ¿Prefieres bindings directos zero-heap en lugar de capturar un `String` raw? Lee el [Tutorial de Parse de JSON en ESP32](../guides/esp32-json-parse.md).

Muestra cómo capturar un **objeto o array JSON completo** en un `String` de Arduino para procesarlo manualmente.

**Código fuente:** [`examples/RawArrayJSON/RawArrayJSON.ino`](https://github.com/PedroFnseca/esp32-http-client/blob/main/examples/RawArrayJSON/RawArrayJSON.ino)

---

## Cuándo Usar Esto

Usa la captura de JSON raw cuando:

- Necesitas pasar el string JSON a otra librería.
- Necesitas registrar (log) o mostrar la respuesta sin procesar.
- La estructura de la respuesta es dinámica y no se puede enlazar de forma estática.

Para la mayoría de los casos de uso, prefiere bindings directos con llamadas tipadas a `getBody()`: evitan por completo las asignaciones en el heap.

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
    String entireArray;
    String secondUser;

    client.get("/users")
          .getBody("",  &entireArray)  // captura todo el array raíz
          .getBody("1", &secondUser);  // captura el segundo objeto usuario

    if (client.getStatusCode() == 200) {
        Serial.printf("JSON del segundo usuario:\n%s\n", secondUser.c_str());
    } else {
        Serial.printf("Error: %d\n", client.getStatusCode());
    }

    delay(30000);
}
```

---

## Capturar la Respuesta Raíz

Pasa un **string vacío** `""` como clave para capturar el objeto o array completo en el nivel raíz:

```cpp
String raw;
client.get("/users").getBody("", &raw); // captura toda la respuesta JSON
```

## Capturar un Sub-Objeto o Sub-Array

Pasa la ruta hacia el objeto o array que deseas capturar:

```cpp
String addressObj;
client.get("/users/1").getBody("address", &addressObj);
// addressObj = {"street":"Kulas Light","suite":"Apt. 556","city":"Gwenborough",...}

String secondUser;
client.get("/users").getBody("1", &secondUser);
// secondUser = el segundo elemento completo del array
```

---

## Salida Esperada en el Monitor Serial

```json
JSON del segundo usuario:
{"id":2,"name":"Ervin Howell","username":"Antonette","email":"...","address":{...},...}
```

---

!!! warning "Impacto en memoria"
    Cada carácter del JSON capturado se agrega al `String` en el heap byte por byte, provocando reasignaciones repetidas. Evita este patrón con payloads mayores a unos pocos kilobytes en placas con memoria limitada.
