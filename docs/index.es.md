---
title: "ESP32 HTTP Client: REST y JSON Zero-Heap (Arduino y PIO)"
description: "Cliente HTTP/HTTPS ligero y zero-heap para ESP32 (Arduino y PlatformIO). Haz parse de JSON directo en variables y structs de C++ con ~15 B de heap por request."
keywords: "ESP32 HTTP client, cliente REST ESP32, cliente SOAP ESP32, cliente GraphQL ESP32, cliente JSON-RPC ESP32, Arduino ESP32 HTTP GET POST SOAP GraphQL JSON-RPC, cliente API ESP32, PlatformIO ESP32, cliente HTTP zero heap"
tags:
  - home
  - overview
---
# Biblioteca ESP32 HTTP Client

> Una biblioteca de cliente HTTP ligera, de baja asignación de memoria y alto rendimiento para ESP32 que **enlaza los datos de la respuesta directamente en tus variables**, con motores de streaming nativos zero-heap para **APIs REST**, **Web Services SOAP 1.1 / 1.2**, **servicios GraphQL**, **JSON-RPC 2.0** y comunicación HTTP extensible.

[![Arduino Library](https://img.shields.io/github/v/release/PedroFnseca/esp32-http-client?color=00979D&label=Arduino&logo=arduino&logoColor=white){: width="120" height="20" loading="lazy" decoding="async" }](https://github.com/PedroFnseca/esp32-http-client)
[![PlatformIO Registry](https://img.shields.io/github/v/release/PedroFnseca/esp32-http-client?color=f58220&label=PlatformIO&logo=platformio&logoColor=white){: width="130" height="20" loading="lazy" decoding="async" }](https://github.com/PedroFnseca/esp32-http-client)
[![Language](https://img.shields.io/github/languages/top/PedroFnseca/esp32-http-client){: width="80" height="20" loading="lazy" decoding="async" }](https://github.com/PedroFnseca/esp32-http-client)
[![Coverage](https://img.shields.io/badge/Coverage-97.2%25-brightgreen){: width="116" height="20" loading="lazy" decoding="async" }](https://github.com/PedroFnseca/esp32-http-client)
[![License](https://img.shields.io/github/license/PedroFnseca/esp32-http-client){: width="80" height="20" loading="lazy" decoding="async" }](https://github.com/PedroFnseca/esp32-http-client/blob/main/LICENSE)
[![Stars](https://img.shields.io/github/stars/PedroFnseca/esp32-http-client?style=social){: width="80" height="20" loading="lazy" decoding="async" }](https://github.com/PedroFnseca/esp32-http-client/stargazers)
[![Downloads](https://img.shields.io/endpoint?url=https://esp32-http-stats.esp32httpclient.com/downloads)](https://github.com/PedroFnseca/esp32-http-client)

---

## ¿Qué es?

**ESP32-HTTP-Client** es un cliente HTTP moderno y modular para ESP32 diseñado para conectar servicios web y la memoria del dispositivo de forma eficiente. En lugar de tratar la comunicación HTTP como manipulación de strings sin procesar seguida de un pesado parseo DOM, procesa la respuesta en streaming y extrae los campos directamente en tus variables de C++ al vuelo.

Construida sobre un núcleo de transporte compartido de alta eficiencia (TLS, reutilización de conexiones, autenticación, timeouts y reintentos), la biblioteca ofrece builders dedicados y fluidos adaptados a los patrones de comunicación web más comunes:

=== "REST (JSON)"

    Consume endpoints RESTful modernos con métodos intuitivos (`get`, `post`, `put`, `patch`, `del`), parámetros de ruta/query y extracción JSON sin asignación en heap o mapeo bidireccional de structs:

    ```cpp
    int userId;
    float temperature;
    char city[32];

    client.get("/report")
          .query("format", "compact")
          .getBody("userId", &userId)
          .getBody("sensor.temp", &temperature)
          .getBody("0.address.city", city, sizeof(city));
    ```

=== "JSON-RPC 2.0 (Métodos y Notificaciones)"

    Invoca APIs JSON-RPC 2.0 con parámetros posicionales o nombrados, notificaciones, binding de structs y códigos de error estándar:

    ```cpp
    int sum = 0;

    client.jsonRpc("/rpc")
          .method("add")
          .param(15)
          .param(27)
          .id(1)
          .getResult(&sum);
    ```

=== "GraphQL (Queries y Mutations)"

    Ejecuta operaciones GraphQL con variables tipadas, selección de operación, preservación de datos parciales y streaming `@defer`:

    ```cpp
    String name;
    int id = 0;

    client.graphql("/graphql")
          .query("query GetUser($id: ID!) { user(id: $id) { id name } }")
          .variable("id", 101)
          .getData("user.id", &id)
          .getData("user.name", &name);
    ```

=== "SOAP (XML 1.1 / 1.2)"

    Conéctate a web services SOAP empresariales con generación automática de envelope, manejo de `SOAPAction` / `Content-Type`, parseo XML por tokens en streaming e inspección nativa de SOAP Fault:

    ```cpp
    float price = 0.0f;
    SoapFault fault;

    client.soap("/ws")
          .soapAction("http://example.org/GetPrice")
          .body("<m:GetPrice xmlns:m=\"http://example.org\"><m:Item>ESP32</m:Item></m:GetPrice>")
          .getFault(&fault)
          .getBody("Price", &price);
    ```

=== "Núcleo Extensible"

    Una instancia unificada del cliente gestiona la configuración persistente en todas las solicitudes — incluyendo seguridad TLS, headers personalizados, autenticación (Bearer, Basic, API Key, Cookies), reintentos de red y observabilidad de telemetría:

    ```cpp
    ESP32HTTPClient client("https://api.example.com");
    client.bearer("token_xyz");
    client.setTimeout(5000);
    client.setMaxRetry(2);

    // Reutiliza el cliente sin esfuerzo para endpoints REST, SOAP, GraphQL o JSON-RPC
    client.get("/api/v1/health");
    client.soap("/ws/service");
    client.graphql("/graphql");
    client.jsonRpc("/rpc");
    ```

Un solo cliente unificado. Binding directo a memoria. Consumo mínimo de RAM.

---

## Rendimiento de un Vistazo

Medido en un benchmark de **100 solicitudes HTTP GET consecutivas** con payloads JSON en un dispositivo ESP32 real:

| Métrica | Estándar (HTTPClient + ArduinoJson) | ESP32-HTTP-Client |
| :--- | :---: | :---: |
| **Asignación de heap por request** | ~58.2 KB | **~15 bytes** |
| **Consumo promedio de RAM** | 34.2% | **24.3%** |
| **Heap libre mínimo** | 114.3 KB | **128.6 KB** |
| **Tiempo promedio de ejecución** | ~750 ms | **~59 ms** |

→ [Ver el análisis completo de rendimiento](performance.md)

---

## Instalación Rápida

=== "Arduino Library Manager"

    Busca **ESP32-HTTP-Client** en el Library Manager de Arduino IDE y haz clic en **Install**.

=== "PlatformIO"

    Agrega `ESP32-HTTP-Client` a tu archivo `platformio.ini`:
    ```ini
    lib_deps =
        PedroFnseca/ESP32-HTTP-Client@^1.10.0
    ```

=== "Manual"

    Descarga la [última versión](https://github.com/PedroFnseca/esp32-http-client/releases) y coloca la carpeta dentro de tu directorio `Arduino/libraries/`.

→ [Guía completa de instalación](getting-started/installation.md)

---

## Inicio Rápido en 30 Segundos

=== "API REST (JSON)"

    ```cpp
    #include <WiFi.h>
    #include "ESP32HTTPClient.h"

    ESP32HTTPClient client("https://jsonplaceholder.typicode.com");

    void setup() {
        Serial.begin(115200);
        WiFi.begin("TU_SSID", "TU_PASSWORD");
        while (WiFi.status() != WL_CONNECTED) delay(100);

        int userId = 0;

        // La API devuelve: { "userId": 1, "id": 1, "title": "...", "completed": false }
        client.get("/todos/1").getBody("userId", &userId);

        Serial.printf("User ID: %d\n", userId);
    }

    void loop() {}
    ```

=== "Web Service SOAP (XML)"

    ```cpp
    #include <WiFi.h>
    #include "ESP32HTTPClient.h"

    ESP32HTTPClient client("https://www.dataaccess.com");

    void setup() {
        Serial.begin(115200);
        WiFi.begin("TU_SSID", "TU_PASSWORD");
        while (WiFi.status() != WL_CONNECTED) delay(100);

        char result[64] = {0};

        // Envía una solicitud SOAP 1.1 y extrae el tag <m:NumberToWordsResult> directamente
        client.soap("/webservicesserver/NumberConversion.wso")
              .soapAction("http://www.dataaccess.com/webservicesserver/NumberToWords")
              .body("<NumberToWords xmlns=\"http://www.dataaccess.com/webservicesserver/\">"
                    "<ubiNum>500</ubiNum>"
                    "</NumberToWords>")
              .getBody("NumberToWordsResult", result, sizeof(result));

        Serial.printf("Resultado: %s\n", result);
    }

    void loop() {}
    ```

=== "API GraphQL"

    ```cpp
    #include <WiFi.h>
    #include "ESP32HTTPClient.h"

    ESP32HTTPClient client("https://countries.trevorblades.com");

    void setup() {
        Serial.begin(115200);
        WiFi.begin("TU_SSID", "TU_PASSWORD");
        while (WiFi.status() != WL_CONNECTED) delay(100);

        char countryName[64] = {0};

        // Consulta datos del país con variables y los enlaza directamente a la variable
        client.graphql("/graphql")
              .query("query GetCountry($code: ID!) { country(code: $code) { name } }")
              .variable("code", "BR")
              .getData("country.name", countryName, sizeof(countryName));

        Serial.printf("País: %s\n", countryName);
    }

    void loop() {}
    ```

=== "API JSON-RPC 2.0"

    ```cpp
    #include <WiFi.h>
    #include "ESP32HTTPClient.h"

    ESP32HTTPClient client("https://api.example.com");

    void setup() {
        Serial.begin(115200);
        WiFi.begin("TU_SSID", "TU_PASSWORD");
        while (WiFi.status() != WL_CONNECTED) delay(100);

        int sum = 0;

        // Envía la llamada JSON-RPC 2.0 y enlaza el resultado directamente a la variable
        client.jsonRpc("/rpc")
              .method("add")
              .param(15)
              .param(27)
              .id(1)
              .getResult(&sum);

        Serial.printf("Resultado: %d\n", sum);
    }

    void loop() {}
    ```

→ [Ver todos los ejemplos](examples/index.md)

---

## Guías Populares

- [Tutorial de Parse de JSON en ESP32: Leer JSON sin ArduinoJson](guides/esp32-json-parse.md)
- [Tutorial de POST JSON en ESP32: Enviar Datos de Sensores a un Servidor](guides/esp32-post-json.md)
- [Tutorial de Request HTTPS en ESP32: Con y sin Certificado](guides/esp32-https-request.md)
- [Cliente REST API en ESP32: JSON, JWT y Autenticación Bearer](guides/esp32-rest-api-client.md)
- [Cliente MCP y LLM en ESP32: OpenAI, Ollama y APIs de IA](ai-integrations.md)
- [ESP32-HTTP-Client vs HTTPClient + ArduinoJson](guides/esp32-httpclient-vs-arduinojson.md)

---

## Bibliotecas Relacionadas

¿Buscas más herramientas embebidas sin asignación en heap?

- [:material-robot-industrial: **ESP32-MCP**](related-libraries.md#esp32-mcp): Servidor ligero de Model Context Protocol (MCP) para ESP32. Expone control de hardware y herramientas de sensores directamente a Claude Desktop, Cursor y agentes de IA sobre HTTP.

---

<p align="center">
  Si esta biblioteca te ahorró tiempo, considera dejar una ⭐ en <a href="https://github.com/PedroFnseca/esp32-http-client">GitHub</a>.
</p>
