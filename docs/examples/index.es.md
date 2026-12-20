---
title: "Ejemplos ESP32 HTTP Client: REST, JSON, SOAP, GraphQL"
description: "Ejemplos compilables para ESP32 en Arduino IDE y PlatformIO: CRUD REST, parse de JSON, structs, arrays, autenticación, HTTPS, SOAP Faults, GraphQL y JSON-RPC 2.0."
keywords: "ejemplos ESP32 HTTP client, sketch HTTP Arduino ESP32, ejemplo API REST C++ ESP32, código ejemplo PlatformIO ESP32"
tags:
  - example
  - overview
---
# Ejemplos de ESP32 HTTP Client: REST, JSON, SOAP y GraphQL

[:material-download: Instalar ESP32-HTTP-Client](../getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: Repositorio en GitHub](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

Todos los ejemplos están disponibles en el directorio [`examples/`](https://github.com/PedroFnseca/esp32-http-client/tree/main/examples) y se pueden abrir directamente desde el Arduino IDE en **Archivo → Ejemplos → ESP32-HTTP-Client**.

## Guías Paso a Paso

| Guía | Qué Vas a Construir |
| :--- | :--- |
| [Tutorial de Parse JSON en ESP32](../guides/esp32-json-parse.md) | Hacer parse de campos simples, objetos anidados, arrays y structs sin ArduinoJson. |
| [Tutorial POST JSON en ESP32](../guides/esp32-post-json.md) | Enviar telemetría periódica de sensores por HTTP/HTTPS POST con autenticación Bearer. |
| [Tutorial de Peticiones HTTPS en ESP32](../guides/esp32-https-request.md) | Usar `setCACert`, bundles CA, mTLS, `setInsecure` y diagnósticos TLS. |
| [Cliente API REST y Auth JWT en ESP32](../guides/esp32-rest-api-client.md) | Flujo completo de login REST, manejo de token JWT Bearer y renovación ante `401`. |
| [Errores de Timeout y Callback](../guides/esp32-http-timeout-callback-errors.md) | Diagnosticar `-11` Read Timeout, HTTP `408`/`504`, reintentos y callbacks bloqueantes. |
| [vs HTTPClient + ArduinoJson](../guides/esp32-httpclient-vs-arduinojson.md) | Comparativa honesta con benchmarks documentados y cuándo elegir cada opción. |

## Ejemplos de Sketches

| Ejemplo | Descripción |
| :--- | :--- |
| [Operaciones CRUD](crud-operations.md) | Suite completa de métodos REST (`GET`, `POST`, `PUT`, `PATCH`, `DELETE`) en un solo sketch. |
| [Struct <-> JSON](struct-json.md) | Serialización y deserialización bidireccional entre `struct`s de C++ y JSON. |
| [Parámetros de URL](url-parameters.md) | Reemplazo dinámico de parámetros de ruta (`/users/{id}`) y parámetros query. |
| [Autenticación](auth-helpers.md) | Autenticación de peticiones con Bearer / JWT, HTTP Basic Auth y headers API Key. |
| [Callbacks y Errores](callbacks-and-errors.md) | Callbacks de petición, timeouts, reintentos automáticos, manejo de errores y cambio de URL en ejecución. |
| [JSON Anidado](nested-json.md) | Extracción de campos profundamente anidados usando rutas con notación de punto. |
| [Arrays JSON](array-json.md) | Acceso a elementos específicos de un array JSON por índice. |
| [JSON Sin Procesar](raw-json.md) | Captura de objetos o sub-arrays completos en un `String` de Arduino. |
| [Timestamp Unix](unix-timestamp.md) | Obtención de un timestamp Unix `long` desde una API de hora. |
| [Puerto Personalizado](port-selection.md) | Conexión a un servidor que escucha en un puerto no estándar. |
| [Servicios Web SOAP](soap-requests.md) | Consumo de servicios SOAP 1.1 y SOAP 1.2 con respuestas XML en streaming. |
| [SOAP Faults](soap-faults.md) | Inspección de códigos, razones, detalles y callbacks de SOAP Fault. |
| [Consultas GraphQL](graphql-queries.md) | Ejecución de queries y mutations GraphQL con binding directo de campos de respuesta. |
| [Variables GraphQL](graphql-variables.md) | Parametrización de operaciones GraphQL con variables tipadas y mapeo de structs. |
| [Errores GraphQL](graphql-errors.md) | Inspección de errores, ubicaciones, rutas y extensiones de GraphQL conservando los datos. |
| [Streaming GraphQL](graphql-streaming.md) | Consumo de streams incrementales diferidos (`multipart/mixed`, `@defer`). |
| [Servicios Web JSON-RPC](jsonrpc-requests.md) | Peticiones JSON-RPC 2.0, parámetros posicionales/nombrados, notificaciones y mapeo de structs. |
