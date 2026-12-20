---
title: "Ejemplo de Parse de JSON Anidado en ESP32"
description: "Ejemplo que muestra cómo extraer campos JSON profundamente anidados con notación de punto sin asignaciones de memoria en ESP32."
keywords: "JSON anidado ESP32, notación de punto JSON ESP32, parse JSON complejo ESP32, parser JSON anidado zero-heap"
tags:
  - example
  - json
  - nested
---
# Hacer Parse de JSON Anidado en ESP32 con Notación de Punto

[:material-download: Instalar ESP32-HTTP-Client](../getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: Repositorio en GitHub](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

!!! tip "Guía completa de JSON"
    ¿Buscas una guía completa que cubra primitivos, arrays, structs, POST JSON y HTTPS? Lee el [Tutorial de Parse JSON en ESP32](../guides/esp32-json-parse.md).

Demuestra cómo extraer campos de objetos JSON profundamente anidados usando rutas con **notación de punto**.

**Código fuente:** [`examples/NestedJSON/NestedJSON.ino`](https://github.com/PedroFnseca/esp32-http-client/blob/main/examples/NestedJSON/NestedJSON.ino)

---

## API Utilizada

**Endpoint:** `GET https://jsonplaceholder.typicode.com/users/1`

**Parte relevante de la respuesta:**
```json
{
  "id": 1,
  "name": "Leanne Graham",
  "address": {
    "street": "Kulas Light",
    "suite": "Apt. 556",
    "city": "Gwenborough",
    "zipcode": "92998-3874",
    "geo": {
      "lat": "-37.3159",
      "lng": "81.1496"
    }
  }
}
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
    char street[64];
    char city[64];
    char lat[32];
    char lng[32];

    Serial.println("Obteniendo dirección anidada del usuario...");

    client.get("/users/1")
          .getBody("address.street",      street, sizeof(street))
          .getBody("address.city",        city,   sizeof(city))
          .getBody("address.geo.lat",     lat,    sizeof(lat))
          .getBody("address.geo.lng",     lng,    sizeof(lng));

    if (client.getStatusCode() == 200) {
        Serial.printf("Calle    : %s\n", street);
        Serial.printf("Ciudad   : %s\n", city);
        Serial.printf("Latitud  : %s\n", lat);
        Serial.printf("Longitud : %s\n", lng);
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
Obteniendo dirección anidada del usuario...
Calle    : Kulas Light
Ciudad   : Gwenborough
Latitud  : -37.3159
Longitud : 81.1496
```

---

## Puntos Clave

- Usa `.` como separador para recorrer objetos anidados: `"address.city"`.
- La anidación puede ser arbitrariamente profunda: `"address.geo.lat"` recorre dos niveles.
- La librería resuelve cada segmento de la ruta en orden durante el parse en streaming.
- No hay un límite práctico en la profundidad de anidación.
