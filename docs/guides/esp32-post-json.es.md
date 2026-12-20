---
title: "Tutorial POST JSON en ESP32: Enviar Datos de Sensores"
description: "Envía payloads JSON con HTTP POST en ESP32. Ejemplos compilables de telemetría de sensores, lectura de respuestas, servidores LAN/HTTPS y auth Bearer."
keywords: "esp32 post json, enviar datos de sensores esp32, ejemplo http post json esp32, arduino esp32 post json, telemetria rest post esp32"
tags:
  - guide
  - post
  - json
  - iot
---

# Tutorial POST JSON en ESP32: Enviar Datos de Sensores a un Servidor

[:material-download: Instalar ESP32-HTTP-Client](../getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: Repositorio en GitHub](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

Para **enviar datos JSON por HTTP POST en ESP32**, encadena llamadas `.body(key, value)` sobre `client.post(path)` y vincula la respuesta JSON del servidor directamente con `.getBody(...)`. `ESP32-HTTP-Client` configura `Content-Type: application/json` automáticamente y hace parse de la respuesta directo hacia tus variables de C++ sin asignar un documento JSON en memoria.

---

## Respuesta Rápida: Sketch Completo de POST JSON en ESP32

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

ESP32HTTPClient client("https://jsonplaceholder.typicode.com");

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConectado al WiFi");
}

void loop() {
  int createdId = 0;
  char echoedTitle[64] = {0};

  // Envía: {"userId":1,"title":"esp32-temp-24.5","completed":false}
  client.post("/todos")
        .body("userId", 1)
        .body("title", "esp32-temp-24.5")
        .body("completed", false)
        .getBody("id", &createdId)
        .getBody("title", echoedTitle, sizeof(echoedTitle));

  if (client.isSuccess()) {
    Serial.printf("POST HTTP %d -> ID: %d | Título: %s\n",
                  client.getStatusCode(), createdId, echoedTitle);
  } else {
    Serial.printf("POST falló (%d): %s\n",
                  client.getStatusCode(),
                  client.getErrorMessage().c_str());
  }

  delay(15000);
}
```

**Salida Serial Esperada:**

```text
Conectado al WiFi
POST HTTP 201 -> ID: 201 | Título: esp32-temp-24.5
```

---

## 1. Telemetría Periódica de Sensores con un Struct Mapeado en C++

Para payloads estructurados (temperatura, humedad, voltaje de batería, ID del dispositivo), mapea un `struct` con `REST_JSON_MAP` y pásalo directamente a `.body(reading)`. Combínalo con un temporizador no bloqueante basado en `millis()` y `.retry(0)` cuando quieras evitar registros duplicados ante cortes transitorios de red:

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
const char* apiToken = "YOUR_DEVICE_TOKEN"; // Mantén esto fuera de git en proyectos reales

struct SensorReading {
  char device[24] = {0};
  float temperature = 0.0f;
  float humidity = 0.0f;
  int rssi = 0;
  bool online = true;

  REST_JSON_MAP(
    REST_FIELD(device),
    REST_FIELD(temperature),
    REST_FIELD(humidity),
    REST_FIELD(rssi),
    REST_FIELD(online)
  )
};

// Servidor en red local LAN (sin sobrecarga de heap por TLS):
ESP32HTTPClient client("http://192.168.1.50", 8080);

unsigned long lastSendMs = 0;
const unsigned long sendIntervalMs = 30000;

float readTemperature() { return 24.6f; } // Reemplaza con lectura real de BME280/DHT22
float readHumidity()    { return 58.2f; }

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  client.bearer(apiToken);
  client.setTimeout(10000);
}

void loop() {
  if (millis() - lastSendMs < sendIntervalMs) {
    return;
  }
  lastSendMs = millis();

  SensorReading reading;
  strncpy(reading.device, "esp32-lab-01", sizeof(reading.device) - 1);
  reading.temperature = readTemperature();
  reading.humidity    = readHumidity();
  reading.rssi        = WiFi.RSSI();
  reading.online      = true;

  int recordId = 0;
  char status[24] = {0};

  client.post("/api/v1/telemetry")
        .retry(0) // Evita inserciones duplicadas en POST no idempotentes
        .body(reading)
        .getBody("id", &recordId)
        .getBody("status", status, sizeof(status));

  if (client.isSuccess()) {
    Serial.printf("Guardado #%d (%s)\n", recordId, status);
  } else {
    Serial.printf("Error al enviar (%d): %s\n",
                  client.getStatusCode(),
                  client.getErrorMessage().c_str());
  }
}
```

**Salida Serial Esperada (contra un servidor compatible que devuelva `{"id":42,"status":"ok"}`):**

```text
Guardado #42 (ok)
```

---

## 2. Servidor Local LAN vs. Servidor HTTPS en la Nube

| Destino | Constructor | Notas de TLS / Memoria |
| :--- | :--- | :--- |
| **LAN local (Node.js, FastAPI, Home Assistant)** | `ESP32HTTPClient("http://192.168.1.50", 8080)` | HTTP plano — cero sobrecarga de heap TLS (~45 KB ahorrados). |
| **API HTTPS en la nube** | `ESP32HTTPClient("https://api.example.com")` | Llama a `configTime(...)` para NTP, `client.setCACert(ROOT_CA_PEM)` y `client.requireValidatedTls(true)`. Llama a `client.end()` antes de *deep sleep*. |

Para configurar TLS validado y extraer tu Root CA, consulta el [Tutorial HTTPS Request en ESP32](esp32-https-request.md).

---

## 3. Autenticación de Peticiones POST con Bearer Token

`client.bearer(token)` agrega `Authorization: Bearer <token>` a cada petición enviada por esa instancia del cliente. También puedes usar `client.apiKey("X-API-Key", key)` o `client.basic(user, password)`.

!!! warning "Evita subir tokens reales a git"
    Guarda contraseñas de WiFi y tokens de API en un archivo `secrets.h` ignorado por git durante el desarrollo, o aprovisiónalos mediante NVS en dispositivos desplegados.

---

## 4. Errores Comunes de POST JSON y Soluciones

| Código | Significado | Causa Típica y Solución |
| :--- | :--- | :--- |
| **`400`** | Bad Request | El servidor rechazó un nombre de campo o tipo de dato. Revisa las claves JSON, evita comillas sin escapar en strings y verifica el payload con `ESP32HTTPClient::toJson(reading)`. |
| **`401`** | Unauthorized | Falta la cabecera Bearer/API key, venció o es inválida. Renueva el token antes de reintentar. |
| **`415`** | Unsupported Media Type | El endpoint espera otro `Content-Type` (por defecto es `application/json`). Sobrescríbelo con `client.setContentType(...)` si hace falta. |
| **`-1`** | Connection Refused | IP/puerto incorrectos, firewall bloqueando el puerto `8080`, o servidor escuchando solo en `127.0.0.1` en vez de `0.0.0.0`. |
| **`-3`** | Send Payload Failed | El socket se cerró mientras se enviaba el cuerpo de la petición. Revisa el tamaño máximo del body en el servidor y la estabilidad del WiFi. |
| **`-11`** | Read Timeout | El servidor aceptó la conexión pero no respondió dentro de `setTimeout()`. Aumenta el timeout o revisa la latencia del backend. |

---

## Siguientes Pasos

- [Tutorial JSON Parse en ESP32: Leer JSON sin ArduinoJson](esp32-json-parse.md)
- [Tutorial HTTPS Request en ESP32: Con y Sin Certificado](esp32-https-request.md)
- [Cliente REST API en ESP32: JSON, JWT y Bearer Auth](esp32-rest-api-client.md)
- [Deserializar JSON en Structs de C++ en ESP32](../examples/struct-json.md)
