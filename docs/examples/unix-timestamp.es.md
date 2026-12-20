---
title: "Obtener Unix Timestamps de 64 bits en ESP32 (Ejemplo)"
description: "Ejemplo que muestra cómo hacer parse de Unix timestamps de 64 bits desde una API REST de hora directamente a una variable long en ESP32."
keywords: "ESP32 Unix timestamp, ESP32 obtener hora API HTTP, Unix time 64 bits Arduino ESP32, sincronizar hora REST ESP32"
tags:
  - example
  - timestamp
  - time
---
# Unix Timestamp

Muestra cómo obtener un **Unix timestamp** (un entero grande de tipo `long`) desde una API pública de hora.

**Código fuente:** [`examples/UnixTimestamp/UnixTimestamp.ino`](https://github.com/PedroFnseca/esp32-http-client/blob/main/examples/UnixTimestamp/UnixTimestamp.ino)

---

## ¿Por Qué `long`?

Los Unix timestamps representan el número de segundos transcurridos desde el 1 de enero de 1970. Desde 2024, este valor supera `1,700,000,000`, lo que desborda un `int` de 32 bits en la mayoría de las plataformas. Usa siempre `long` para los timestamps.

```cpp
long timestamp = 0;
// ✅ Correcto: un número grande cabe en un long
client.get("/time").getBody("unix_timestamp", &timestamp);

int bad = 0;
// ❌ Evitar: se desbordará para fechas posteriores al 19 de enero de 2038
client.get("/time").getBody("unix_timestamp", &bad);
```

---

## API Utilizada

**Endpoint:** `GET https://timeapi.io/api/v1/time/current/unix`

**Respuesta:**
```json
{
  "unix_timestamp": 1721156604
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

ESP32HTTPClient client("https://timeapi.io", 443);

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
    long ts = 0;

    Serial.println("Obteniendo Unix timestamp...");

    client.get("/api/v1/time/current/unix")
          .getBody("unix_timestamp", &ts);

    if (client.getStatusCode() == 200) {
        Serial.printf("Unix timestamp: %ld\n", ts);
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
Obteniendo Unix timestamp...
Unix timestamp: 1721156604
```

---

## Puntos Clave

- Usa `%ld` (no `%d`) en `printf` para valores `long`.
- Se pasa el puerto explícito `443` al constructor: resulta útil al conectarse a APIs HTTPS que pueden no seguir la detección estándar.
- Los bindings `long` manejan valores de hasta `2^63 - 1` en ESP32 (`long` de 64 bits).
