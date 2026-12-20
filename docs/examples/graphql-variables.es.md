---
title: "Variables GraphQL y Selección de Operación en ESP32"
description: "Cómo usar variables GraphQL con tipos primitivos y structs, y seleccionar operaciones desde documentos con múltiples operaciones en ESP32."
keywords: "variables GraphQL ESP32, operationName GraphQL, struct variables ESP32"
tags:
  - examples
  - graphql
  - variables
---
# Variables GraphQL y Selección de Operación

---

## Pasar Variables Escalares

Las variables evitan la concatenación de strings y protegen contra problemas de inyección:

```cpp
String userName;
bool active = false;

client.graphql("/graphql")
    .query("query GetUser($id: ID!, $online: Boolean) { user(id: $id, online: $online) { name } }")
    .variable("id", "usr_9912")
    .variable("online", true)
    .getData("user.name", &userName);
```

---

## Variables `struct` con `REST_JSON_MAP`

Los structs personalizados de C++ se pueden pasar directamente como variables:

```cpp
struct SensorTelemetry {
  float temp;
  float pressure;
  int battery;

  REST_JSON_MAP(
    REST_FIELD(temp),
    REST_FIELD(pressure),
    REST_FIELD(battery)
  )
};

SensorTelemetry data{24.2f, 1013.25f, 98};

client.graphql("/graphql")
    .mutation("mutation Log($input: TelemetryInput!) { record(data: $input) { id } }")
    .variable("input", data);
```

---

## Documentos con Múltiples Operaciones y `operationName`

Cuando un mismo documento de query contiene múltiples operaciones, selecciona cuál ejecutar:

```cpp
const char* doc =
    "query GetProfile { profile { name } }\n"
    "query GetConfig { config { refreshRate } }";

int rate = 0;

client.graphql("/graphql")
    .document(doc)
    .operationName("GetConfig")
    .getData("config.refreshRate", &rate);
```
