---
title: "Inicio Rápido ESP32-HTTP-Client: Primer Request en 2 Min"
description: "Envía tus primeros requests HTTP GET y POST JSON en ESP32 en menos de dos minutos con ESP32-HTTP-Client en Arduino IDE o PlatformIO."
keywords: "esp32 http client inicio rapido, primer request http esp32, arduino esp32 json quickstart"
tags:
  - getting-started
  - quickstart
  - tutorial
---
# Inicio Rápido

Esta guía te lleva paso a paso por tu primera solicitud HTTP con **ESP32-HTTP-Client** en menos de 2 minutos.

---

## Paso 1: Incluye la biblioteca

```cpp
#include <WiFi.h>
#include "ESP32HTTPClient.h"
```

## Paso 2: Conéctate a WiFi

```cpp
WiFi.begin("TU_SSID", "TU_PASSWORD");
while (WiFi.status() != WL_CONNECTED) delay(100);
```

## Paso 3: Crea el cliente

```cpp
// Pasa la URL base de tu servidor (con protocolo)
ESP32HTTPClient client("https://jsonplaceholder.typicode.com");
```

## Paso 4: Haz un request

=== "API REST (JSON)"

    ```cpp
    int userId = 0;
    char title[64];
    bool completed;

    // GET https://jsonplaceholder.typicode.com/todos/1
    // Respuesta: { "userId": 1, "id": 1, "title": "...", "completed": false }
    client.get("/todos/1")
          .getBody("userId", &userId)
          .getBody("title", title, sizeof(title))
          .getBody("completed", &completed);
    ```

=== "Web Service SOAP (XML)"

    ```cpp
    char result[64] = {0};

    // Solicitud SOAP 1.1
    client.soap("/webservicesserver/NumberConversion.wso")
          .soapAction("http://www.dataaccess.com/webservicesserver/NumberToWords")
          .body("<NumberToWords xmlns=\"http://www.dataaccess.com/webservicesserver/\">"
                "<ubiNum>500</ubiNum>"
                "</NumberToWords>")
          .getBody("NumberToWordsResult", result, sizeof(result));
    ```

=== "API GraphQL"

    ```cpp
    String countryName;

    // Consulta GraphQL
    client.graphql("/graphql")
          .query("query GetCountry($code: ID!) { country(code: $code) { name } }")
          .variable("code", "BR")
          .getData("country.name", &countryName);
    ```

=== "API JSON-RPC 2.0"

    ```cpp
    int sum = 0;

    // Llamada JSON-RPC 2.0 con parámetros posicionales
    client.jsonRpc("/rpc")
          .method("add")
          .param(15)
          .param(27)
          .id(1)
          .getResult(&sum);
    ```

## Sketch Completo

=== "API REST"

    ```cpp
    #include <Arduino.h>
    #include <WiFi.h>
    #include "ESP32HTTPClient.h"

    const char* ssid     = "TU_SSID";
    const char* password = "TU_PASSWORD";

    ESP32HTTPClient client("https://jsonplaceholder.typicode.com");

    void setup() {
        Serial.begin(115200);

        WiFi.begin(ssid, password);
        while (WiFi.status() != WL_CONNECTED) {
            delay(500);
            Serial.print(".");
        }
        Serial.println("\n¡Conectado!");
    }

    void loop() {
        int userId = 0;
        char title[64];
        bool completed;

        client.get("/todos/1")
              .getBody("userId", &userId)
              .getBody("title", title, sizeof(title))
              .getBody("completed", &completed);

        if (client.getStatusCode() == 200) {
            Serial.printf("User ID : %d\n", userId);
            Serial.printf("Título  : %s\n", title);
            Serial.printf("Listo   : %s\n", completed ? "sí" : "no");
        } else {
            Serial.printf("Error HTTP: %d\n", client.getStatusCode());
        }

        delay(10000);
    }
    ```

=== "Web Service SOAP"

    ```cpp
    #include <Arduino.h>
    #include <WiFi.h>
    #include "ESP32HTTPClient.h"

    const char* ssid     = "TU_SSID";
    const char* password = "TU_PASSWORD";

    ESP32HTTPClient client("https://www.dataaccess.com");

    void setup() {
        Serial.begin(115200);

        WiFi.begin(ssid, password);
        while (WiFi.status() != WL_CONNECTED) {
            delay(500);
            Serial.print(".");
        }
        Serial.println("\n¡Conectado!");
    }

    void loop() {
        char result[64] = {0};

        client.soap("/webservicesserver/NumberConversion.wso")
              .soapAction("http://www.dataaccess.com/webservicesserver/NumberToWords")
              .body("<NumberToWords xmlns=\"http://www.dataaccess.com/webservicesserver/\">"
                    "<ubiNum>500</ubiNum>"
                    "</NumberToWords>")
              .getBody("NumberToWordsResult", result, sizeof(result));

        if (client.getStatusCode() == 200) {
            Serial.printf("Resultado SOAP: %s\n", result);
        } else {
            Serial.printf("Error HTTP: %d\n", client.getStatusCode());
        }

        delay(10000);
    }
    ```

=== "API JSON-RPC 2.0"

    ```cpp
    #include <Arduino.h>
    #include <WiFi.h>
    #include "ESP32HTTPClient.h"

    const char* ssid     = "TU_SSID";
    const char* password = "TU_PASSWORD";

    ESP32HTTPClient client("https://api.example.com");

    void setup() {
        Serial.begin(115200);

        WiFi.begin(ssid, password);
        while (WiFi.status() != WL_CONNECTED) {
            delay(500);
            Serial.print(".");
        }
        Serial.println("\n¡Conectado!");
    }

    void loop() {
        int sum = 0;

        client.jsonRpc("/rpc")
              .method("add")
              .param(15)
              .param(27)
              .id(1)
              .getResult(&sum);

        if (client.getStatusCode() == 200) {
            Serial.printf("Resultado de la suma: %d\n", sum);
        } else {
            Serial.printf("Error HTTP: %d\n", client.getStatusCode());
        }

        delay(10000);
    }
    ```

---

## ¿Qué acaba de ocurrir?

1. Creaste un `ESP32HTTPClient` apuntando a una URL base.
2. Llamaste a `.get("/todos/1")` para iniciar un request GET.
3. Encadenaste llamadas a `.getBody()` para indicar _dónde_ debe guardarse cada campo JSON.
4. Cuando la cadena salió de ámbito (scope), la biblioteca envió automáticamente la solicitud, procesó el stream y escribió los valores directamente en tus variables.

!!! tip "Sin strings intermedios"
    El cuerpo de la respuesta **nunca se almacena completo en memoria**. La biblioteca hace parse del stream JSON byte por byte conforme llega desde la red, escribiendo cada valor coincidente directamente en la variable destino.

---

## Siguientes Pasos

- [Guía: Realizar Requests](../guide/requests.md)
- [Guía: Leer Respuestas](../guide/responses.md)
- [Todos los Ejemplos](../examples/index.md)
