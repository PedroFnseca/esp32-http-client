---
title: "Servicios Web JSON-RPC 2.0 en ESP32 (Ejemplo)"
description: "Guía completa y ejemplos de peticiones JSON-RPC 2.0, parámetros posicionales y nombrados, notificaciones y mapeo de structs en ESP32."
keywords: "JSON-RPC ESP32 ejemplo, JSON-RPC 2.0 Arduino, cliente JSON-RPC ESP32, JsonRpcRequest"
tags:
  - examples
  - jsonrpc
  - tutorial
---
# Consumir Servicios Web JSON-RPC 2.0

`ESP32-HTTP-Client` ofrece soporte nativo de streaming zero-heap para **JSON-RPC 2.0** sobre HTTP y HTTPS. Serializa automáticamente los envelopes de petición JSON-RPC 2.0, soporta parámetros posicionales y nombrados, gestiona notificaciones y extrae el payload de resultado directamente en variables C++ y structs mapeados.

---

## 1. Parámetros Posicionales (Array Params)

En JSON-RPC 2.0, cuando los parámetros se ordenan como un array (`"params": [15, 27]`), usa `.param(value)` o `.addParam(value)`:

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

ESP32HTTPClient client("https://api.example.com");

void setup() {
  Serial.begin(115200);
  WiFi.begin("SSID", "PASS");
  while (WiFi.status() != WL_CONNECTED) delay(500);

  int sum = 0;

  // Envía: {"jsonrpc":"2.0","method":"add","params":[15,27],"id":1}
  client.jsonRpc("/rpc")
        .method("add")
        .param(15)
        .param(27)
        .id(1)
        .getResult(&sum);

  if (client.isSuccess()) {
    Serial.printf("Resultado de la suma: %d\n", sum);
  }
}

void loop() {}
```

---

## 2. Parámetros Nombrados (Object Params)

Cuando el servidor espera parámetros nombrados (`"params": {"minuend": 42, "subtrahend": 23}`), usa `.param(key, value)` o `.setParam(key, value)`:

```cpp
int subResult = 0;

// Envía: {"jsonrpc":"2.0","method":"subtract","params":{"minuend":42,"subtrahend":23},"id":"sub-1"}
client.jsonRpc("/rpc")
      .method("subtract")
      .param("minuend", 42)
      .param("subtrahend", 23)
      .id("sub-1")
      .getResult(&subResult);

Serial.printf("Resultado de la resta: %d\n", subResult);
```

---

## 3. Notificaciones (Fire-and-Forget)

Según la especificación JSON-RPC 2.0, una **Notificación** es una petición sin miembro `id`. El cliente no espera ni aguarda para hacer parse de una respuesta:

```cpp
// Envía: {"jsonrpc":"2.0","method":"logTelemetry","params":{"node":"esp32","uptime":120000}}
client.jsonRpc("/rpc")
      .method("logTelemetry")
      .asNotification()
      .param("node", "esp32")
      .param("uptime", 120000);
```

---

## 4. Mapeo de Structs con `REST_JSON_MAP`

Puedes pasar `struct`s de C++ directamente como parámetros JSON-RPC o enlazar el objeto de resultado directamente a un struct sin documentos JSON dinámicos:

```cpp
struct SensorData {
  char sensor[32] = {0};
  float temperature = 0.0f;
  float humidity = 0.0f;

  REST_JSON_MAP(
    REST_FIELD(sensor),
    REST_FIELD(temperature),
    REST_FIELD(humidity)
  )
};

// 1. Enviar struct como objeto params:
SensorData report = {"DHT22", 24.5f, 55.0f};
client.jsonRpc("/rpc")
      .method("saveReading")
      .setParams(report)
      .id(101);

// 2. Deserializar resultado en un struct:
SensorData latestReading;
client.jsonRpc("/rpc")
      .method("getLatestReading")
      .param("sensorId", 1)
      .id(102)
      .getResult(&latestReading);

Serial.printf("Sensor: %s, Temp: %.1f C\n", latestReading.sensor, latestReading.temperature);
```

---

## 5. Manejo de Errores y Códigos Estándar

JSON-RPC 2.0 devuelve los errores dentro del objeto `error` (`{"code": -32601, "message": "Method not found"}`). La librería ofrece constantes para los códigos de error estándar e inspección de errores:

```cpp
JsonRpcError rpcError;
int output = 0;

client.jsonRpc("/rpc")
      .method("nonExistentMethod")
      .id(5)
      .getError(&rpcError)
      .onJsonRpcError([](const JsonRpcError& err) {
          Serial.printf("Error JSON-RPC [%d]: %s\n", err.code, err.message.c_str());
      })
      .getResult(&output);

if (rpcError.code == JSONRPC_ERR_METHOD_NOT_FOUND) {
  Serial.println("El método solicitado no existe en el servidor.");
}
```

### Códigos de Error Estándar de JSON-RPC

| Constante | Código | Significado |
| :--- | :--- | :--- |
| `JSONRPC_ERR_PARSE_ERROR` | `-32700` | El servidor recibió JSON inválido. |
| `JSONRPC_ERR_INVALID_REQUEST` | `-32600` | El JSON enviado no es un objeto Request válido. |
| `JSONRPC_ERR_METHOD_NOT_FOUND` | `-32601` | El método no existe o no está disponible. |
| `JSONRPC_ERR_INVALID_PARAMS` | `-32602` | Parámetro(s) de método inválido(s). |
| `JSONRPC_ERR_INTERNAL_ERROR` | `-32603` | Error interno JSON-RPC en el servidor. |
| `JSONRPC_ERR_SERVER_ERROR_START` a `END` | `-32099` a `-32000` | Reservado para errores de servidor definidos por la implementación. |

---

## 6. Extraer Campos Anidados y JSON Raw

Usa notación de puntos para enlazar propiedades anidadas del objeto `result`, o captura el string JSON raw:

```cpp
char city[64] = {0};
String rawResult;
String rawHttpBody;

client.jsonRpc("/rpc")
      .method("getUser")
      .param("id", 42)
      .id("u42")
      .getResult("address.city", city, sizeof(city)) // Extrae un campo anidado de result
      .getRawResult(&rawResult)                     // Extrae todo el objeto/array "result" como JSON raw
      .getRawResponse(&rawHttpBody);                 // Extrae el cuerpo HTTP completo de la respuesta
```

---

## 7. Sketch Completo Funcional

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";

ESP32HTTPClient client("https://api.example.com");

void setup() {
  Serial.begin(115200);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n¡WiFi conectado!");

  // Opcional: autenticación Bearer o headers personalizados
  client.bearer("your_api_token");

  // 1. Llamada con parámetros posicionales
  int sum = 0;
  client.jsonRpc("/rpc")
        .method("add")
        .param(15)
        .param(27)
        .id(1)
        .getResult(&sum);

  Serial.printf("add(15, 27) = %d\n", sum);

  // 2. Llamada con parámetros nombrados y manejo de errores
  int diff = 0;
  client.jsonRpc("/rpc")
        .method("subtract")
        .param("minuend", 50)
        .param("subtrahend", 12)
        .id("sub-1")
        .getResult(&diff)
        .onJsonRpcError([](const JsonRpcError& err) {
            Serial.printf("Error [%d]: %s\n", err.code, err.message.c_str());
        });

  Serial.printf("subtract(50, 12) = %d\n", diff);

  // 3. Notificación (sin id, fire-and-forget)
  client.jsonRpc("/rpc")
        .method("heartbeat")
        .asNotification()
        .param("node", "esp32");
}

void loop() {}
```
