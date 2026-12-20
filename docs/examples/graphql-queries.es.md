---
title: "Queries y Mutations GraphQL en ESP32 (GET y POST)"
description: "Cómo ejecutar queries y mutations GraphQL sobre HTTP y HTTPS en ESP32 con cero asignaciones en el heap para los buffers del payload."
keywords: "GraphQL ESP32 query, GraphQL ESP32 mutation, GraphQL GET POST"
tags:
  - examples
  - graphql
  - queries
  - mutations
---
# Queries y Mutations GraphQL

`ESP32-HTTP-Client` ofrece una API dedicada y fluida para operaciones GraphQL con enlace directo de stream a variable y sobrecarga zero-heap.

---

## Query Básica (POST)

```cpp
#include <WiFi.h>
#include "ESP32HTTPClient.h"

ESP32HTTPClient client("https://api.example.com");

String name;
int id;

void setup() {
  Serial.begin(115200);

  client.graphql("/graphql")
      .query("query { user { id name } }")
      .getData("user.id", &id)
      .getData("user.name", &name);

  if (client.isSuccess()) {
    Serial.printf("Usuario: %s (ID: %d)\n", name.c_str(), id);
  }
}
```

---

## Query mediante HTTP GET

De acuerdo con la especificación GraphQL over HTTP, las queries de solo lectura pueden ejecutarse mediante HTTP GET:

```cpp
String status;

client.graphqlGet("/graphql")
    .query("{ systemHealth }")
    .getData("systemHealth", &status);
```

---

## Mutations GraphQL (POST)

Las mutations modifican datos en el servidor y se ejecutan mediante HTTP POST:

```cpp
int deviceId = 0;
String status;

client.graphql("/graphql")
    .mutation("mutation Register { registerNode(type: \"ESP32\") { id status } }")
    .getData("registerNode.id", &deviceId)
    .getData("registerNode.status", &status);
```
