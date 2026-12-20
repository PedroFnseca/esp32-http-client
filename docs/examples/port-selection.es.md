---
title: "Conectar a Puertos HTTP/HTTPS Personalizados en ESP32"
description: "Ejemplo que muestra cómo configurar puertos personalizados del servidor (p. ej., :8080, :3000) para peticiones con ESP32HTTPClient."
keywords: "ESP32 puerto HTTP personalizado, ESP32 puerto 8080 3000, conectar puerto personalizado Arduino ESP32, seleccion puerto HTTP ESP32"
tags:
  - example
  - port
  - network
---
# Puerto Personalizado

Muestra cómo conectarse a un servidor que se ejecuta en un **puerto no estándar** (cualquiera distinto de 80 para HTTP o 443 para HTTPS).

**Código fuente:** [`examples/PortSelection/PortSelection.ino`](https://github.com/PedroFnseca/esp32-http-client/blob/main/examples/PortSelection/PortSelection.ino)

---

## ¿Cuándo Necesitas Esto?

- Servidores locales de desarrollo (p. ej., `http://192.168.1.100:8080`)
- Contenedores Docker que exponen puertos mapeados
- Backends personalizados para gateways IoT
- APIs alojadas en puertos no estándar

---

## Uso

Pasa el puerto como segundo argumento al constructor de `ESP32HTTPClient`:

```cpp
// Servidor HTTP en el puerto 8080
ESP32HTTPClient client("http://192.168.1.100", 8080);

// Servidor HTTPS en el puerto 8443
ESP32HTTPClient client("https://my-server.local", 8443);

// Puerto HTTPS estándar explícito (opcional, pero explícito)
ESP32HTTPClient client("https://timeapi.io", 443);
```

---

## Sketch

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";

// Conectar a un servidor local en el puerto 8080
ESP32HTTPClient client("http://192.168.1.100", 8080);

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
    float sensorValue;

    client.get("/api/sensor")
          .getBody("value", &sensorValue);

    if (client.getStatusCode() == 200) {
        Serial.printf("Valor del sensor: %.2f\n", sensorValue);
    } else {
        Serial.printf("Error: %d\n", client.getStatusCode());
    }

    delay(5000);
}
```

---

## Puntos Clave

- El puerto `0` (el valor por defecto cuando no se especifica ninguno) significa "usar el puerto estándar del protocolo": 80 para HTTP y 443 para HTTPS.
- Una vez establecido en el constructor, el puerto se aplica a **todas las peticiones** realizadas por esa instancia del cliente.
- La URL pasada al constructor **no** debe incluir el puerto; usa el segundo argumento del constructor en su lugar.
