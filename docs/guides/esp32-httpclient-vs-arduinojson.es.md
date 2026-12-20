---
title: "ESP32-HTTP-Client vs HTTPClient + ArduinoJson: Guía"
description: "Compara ESP32-HTTP-Client vs HTTPClient + ArduinoJson en ESP32: benchmarks documentados de heap y velocidad, legibilidad, memoria TLS y cuándo elegir cada uno."
keywords: "esp32 httpclient vs arduinojson, comparacion libreria json esp32, alternativa arduinojson esp32, benchmark zero heap json esp32"
tags:
  - guide
  - comparison
  - performance
  - json
---

# ESP32-HTTP-Client vs HTTPClient + ArduinoJson

[:material-download: Instalar ESP32-HTTP-Client](../getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: Repositorio en GitHub](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

Tanto **ESP32-HTTP-Client** como **`HTTPClient + ArduinoJson`** son excelentes herramientas para firmware ESP32 — simplemente resuelven partes distintas del problema. Esta página compara cifras documentadas, ergonomía de código, compromisos técnicos y **en qué casos ArduinoJson sigue siendo la mejor opción**.

---

## Resumen (TL;DR): ¿Cuál Deberías Elegir?

| Caso de Uso | Mejor Opción | Por Qué |
| :--- | :--- | :--- |
| Leer campos conocidos de APIs JSON HTTP/HTTPS | **ESP32-HTTP-Client** | Lee en streaming desde el socket hacia variables C++ (~15 B de heap por petición, Keep-Alive integrado). |
| Polling frecuente por HTTPS con poca RAM | **ESP32-HTTP-Client** | Reutiliza la sesión TLS automáticamente y evita guardar el cuerpo completo en memoria. |
| Consumir REST, SOAP 1.1/1.2, GraphQL y JSON-RPC desde un mismo cliente | **ESP32-HTTP-Client** | Núcleo unificado con parsers en streaming para los cuatro protocolos. |
| Parse de JSON desde LittleFS, tarjeta SD, Serial, MQTT o BLE | **ArduinoJson** | `ESP32-HTTP-Client` es un cliente HTTP (solo cuenta con `fromJson()` para structs planos mapeados). |
| Esquemas dinámicos/desconocidos o modificar árboles JSON en RAM | **ArduinoJson** | API DOM completa para inspeccionar claves arbitrarias, arrays anidados y mutar documentos. |
| Construir payloads JSON salientes muy anidados (ej. `messages[]` de chats) | **ArduinoJson** | `RestRequest::body()` solo arma objetos planos clave/valor o structs planos mapeados. |

---

## Benchmark Documentado y Metodología Transparente

Todas las cifras provienen directamente de los sketches en [`bench/`](https://github.com/PedroFnseca/esp32-http-client/tree/main/bench) y de [`docs/performance.md`](../performance.md):

- **Objetivo:** `https://jsonplaceholder.typicode.com/users` (100 peticiones HTTPS GET consecutivas en un ESP32 real con el WiFi previamente conectado).
- **Diferencia metodológica importante:**
  - `bench_httpclient_arduinojson.ino` crea un `WiFiClientSecure` (`setInsecure()`) + `HTTPClient` nuevo en cada petición, guarda toda la respuesta con `http.getString()`, asigna `DynamicJsonDocument doc(16384)` y recorre los 10 usuarios del array.
  - `bench_esp32_http_client.ino` reutiliza la sesión TLS persistente Keep-Alive entre peticiones y vincula campos específicos (`0.id`, `0.name`, `0.address.*`, `0.company.*`) directamente desde el stream de red hacia buffers estáticos `char[]`, sin asignar un documento ni un `String` de respuesta.

| Métrica | `HTTPClient + ArduinoJson` (sketch documentado) | `ESP32-HTTP-Client` (sketch documentado) |
| :--- | :---: | :---: |
| **Asignación de heap por petición** | ~58.2 KB | **~15 bytes** |
| **Uso promedio de RAM** | 34.2% | **24.3%** |
| **Heap libre mínimo** | 114.3 KB | **128.6 KB** |
| **Tiempo promedio de ejecución** | ~750 ms | **~59 ms** |
| **Buffers TLS activos (mientras está abierto)** | Se asignan y liberan en cada petición | **~45 KB** (se liberan con `client.end()`) |
| **Dependencias externas** | `ArduinoJson` | **Ninguna** |

> Como Keep-Alive evita repetir el handshake TLS completo (~700–800 ms en WiFi) y el streaming omite `getString()` + la asignación del DOM, la brecha de velocidad y heap es mayor en **peticiones repetidas al mismo host HTTPS** cuando solo extraes un subconjunto de campos. Si únicamente haces una petición fría por hora o necesitas cargar en RAM todos los objetos de un array dinámico grande, la diferencia será menor.

---

## Comparación de Código

=== "ESP32-HTTP-Client"

    ```cpp
    char city[32] = {0};
    char name[64] = {0};

    client.get("/users/1")
          .getBody("name", name, sizeof(name))
          .getBody("address.city", city, sizeof(city));
    ```

=== "HTTPClient + ArduinoJson (estilo v6 de bench/)"

    ```cpp
    HTTPClient http;
    http.begin(tls, "https://jsonplaceholder.typicode.com/users/1");
    int code = http.GET();
    if (code == 200) {
      DynamicJsonDocument doc(4096);
      String payload = http.getString();
      if (!deserializeJson(doc, payload)) {
        strlcpy(name, doc["name"] | "", sizeof(name));
        strlcpy(city, doc["address"]["city"] | "", sizeof(city));
      }
    }
    http.end();
    ```

---

## Usar Ambas Librerías Juntas

No tienes que elegir una de forma exclusiva. Si una API usa principalmente campos simples excepto por un sub-objeto dinámico, lee los campos simples en streaming con `ESP32-HTTP-Client` y captura únicamente ese sub-objeto en un `String` para `ArduinoJson`:

```cpp
String metadataRaw;
int deviceId = 0;

client.get("/device/info")
      .getBody("id", &deviceId)
      .getBody("metadata", &metadataRaw);
// Pasa metadataRaw a deserializeJson() de ArduinoJson solo para la sección dinámica
```

---

## Documentación Relacionada

- [Benchmarks de Rendimiento y Memoria](../performance.md)
- [Tutorial JSON Parse en ESP32: Leer JSON sin ArduinoJson](esp32-json-parse.md)
- [Inicio de ESP32-HTTP-Client](../index.md)
- [Instalar ESP32-HTTP-Client](../getting-started/installation.md)
