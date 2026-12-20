---
title: "Entrega Incremental y Streaming GraphQL (@defer) en ESP32"
description: "Cómo consumir respuestas GraphQL con @defer y streaming multipart/mixed directamente en ESP32 sin almacenar en buffer todo el payload."
keywords: "GraphQL defer ESP32, streaming multipart mixed ESP32, GraphQL incremental"
tags:
  - examples
  - graphql
  - streaming
---
# Entrega Incremental y Streaming (`@defer`)

Los servidores GraphQL modernos pueden transmitir en streaming campos lentos o costosos de forma incremental usando la directiva `@defer` sobre una conexión HTTP `multipart/mixed`.

`ESP32-HTTP-Client` procesa cada fragmento directamente desde el stream de red entrante mediante `BufferedStreamReader`, manteniendo un uso mínimo de memoria incluso en respuestas grandes.

---

## Ejemplo con `@defer`

```cpp
const char* queryWithDefer =
    "query GetDashboard {\n"
    "  status\n"
    "  ... @defer {\n"
    "    heavyLogData { timestamp message }\n"
    "  }\n"
    "}";

String initialStatus;

client.graphql("/graphql")
    .query(queryWithDefer)
    .getData("status", &initialStatus)
    .onIncremental([](const GraphQLIncrementalPayload& payload) {
      Serial.printf("Fragmento recibido para la ruta '%s' (hasNext: %d)\n",
                    payload.path.c_str(),
                    payload.hasNext);
      Serial.printf("Datos: %s\n", payload.data.c_str());
    });
```
