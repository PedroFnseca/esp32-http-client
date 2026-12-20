---
title: "Referencia GraphQLRequest: Cliente GraphQL para ESP32"
description: "Referencia de la API de GraphQLRequest: encadenamiento para queries GraphQL, mutations, variables, operationName, datos parciales y errores."
keywords: "clase GraphQLRequest ESP32, cliente GraphQL ESP32, GraphQL HTTP, variables GraphQL, errores GraphQL, streaming GraphQL"
tags:
  - api
  - graphql
  - request
  - class
---
# GraphQLRequest

El builder fluido de peticiones devuelto por `.graphql(path)`, `.graphqlGet(path)` y `.graphqlPost(path)` en [`ESP32HTTPClient`](esp32httpclient.md). Todos los métodos del builder devuelven `GraphQLRequest&`, lo que permite un encadenamiento fluido.

**La petición GraphQL se envía automáticamente** cuando el objeto `GraphQLRequest` sale de alcance (al final de la sentencia) o al llamar explícitamente a `.execute()`.

!!! note "Semántica de copia"
    `GraphQLRequest` es **solo de movimiento (move-only)** — no se puede copiar. Está diseñado para usarse en una sola expresión encadenada.

---

## Resumen de Encadenamiento de Métodos

```cpp
client.graphql("/graphql")
    .query("query GetUser($id: ID!) { user(id: $id) { name email } }")
    .operationName("GetUser")
    .variable("id", "usr_100")
    .getData("user.name", &name)
    .getData("user.email", &email);
```

---

## Construcción de Operaciones

### `query(doc)` / `document(doc)`
Establece la cadena del documento de la query GraphQL. Encadenable.
```cpp
GraphQLRequest& query(const char* queryDocument);
GraphQLRequest& query(const String& queryDocument);
GraphQLRequest& document(const char* document);
GraphQLRequest& document(const String& document);
```

### `mutation(doc)`
Establece la cadena del documento de la mutation GraphQL y fija el método HTTP en POST. Encadenable.
```cpp
GraphQLRequest& mutation(const char* mutationDocument);
GraphQLRequest& mutation(const String& mutationDocument);
```

### `operationName(name)`
Define el nombre de la operación a ejecutar cuando un documento contiene múltiples operaciones. Encadenable.
```cpp
GraphQLRequest& operationName(const char* name);
GraphQLRequest& operationName(const String& name);
```

---

## Transporte y Métodos HTTP

### `asGet()` / `get()`
Configura la petición para ejecutarse como HTTP GET. La query, el nombre de la operación y las variables se formatean como parámetros de URL codificados según la especificación GraphQL over HTTP.
```cpp
GraphQLRequest& asGet();
GraphQLRequest& get();
```

### `asPost()` / `post()`
Configura la petición para ejecutarse como HTTP POST (por defecto). El body de la petición se construye como JSON:
`{"query": "...", "operationName": "...", "variables": {...}}`.
```cpp
GraphQLRequest& asPost();
GraphQLRequest& post();
```

---

## Variables

Soporta tipos escalares, `String` de Arduino, cadenas JSON personalizadas y structs C++ decorados con `REST_JSON_MAP`:

```cpp
client.graphql("/graphql")
    .query("query Q($id: Int!, $active: Boolean!, $name: String!) { ... }")
    .variable("id", 10)
    .variable("active", true)
    .variable("name", "Alice");
```

Ejemplo de variable tipo struct:
```cpp
struct Settings {
  int brightness;
  bool nightMode;
  REST_JSON_MAP(
    REST_FIELD(brightness),
    REST_FIELD(nightMode)
  )
};

Settings cfg{80, true};
client.graphql("/graphql")
    .mutation("mutation SetConfig($cfg: ConfigInput!) { updateConfig(input: $cfg) { ok } }")
    .variable("cfg", cfg);
```

Cadena de variables en JSON crudo:
```cpp
client.graphql("/graphql").rawVariables("{\"id\": 123, \"active\": true}");
```

---

## Data Bindings

Enlaza campos JSON directamente a variables locales. Las rutas son relativas al campo `"data"` en la respuesta (p. ej., `"user.name"` mapea a `"data.user.name"`).

```cpp
int id;
String name;
bool active;
float rating;

client.graphql("/graphql")
    .query("{ user { id name active rating } }")
    .getData("user.id", &id)
    .getData("user.name", &name)
    .getData("user.active", &active)
    .getData("user.rating", &rating);
```

Captura de datos en JSON crudo:
```cpp
String rawData;
client.graphql("/graphql").query("{ user { id name } }").getRawData(&rawData);
```

Mapeo de struct:
```cpp
struct User {
  int id;
  String name;
  REST_JSON_MAP(REST_FIELD(id), REST_FIELD(name))
};

User user;
client.graphql("/graphql").query("{ user { id name } }").getData("user", &user);
```

---

## Manejo de Errores y Datos Parciales

Las respuestas GraphQL pueden contener tanto `"data"` como `"errors"`. `GraphQLRequest` parsea los errores en estructuras `GraphQLError` mientras **preserva todos los bindings de datos parciales resueltos**.

```cpp
GraphQLError error;
std::vector<GraphQLError> allErrors;
String errorMsg;

client.graphql("/graphql")
    .query("{ user { id name restrictedField } }")
    .getData("user.id", &id)
    .getData("user.name", &name)
    .getError(&error)
    .getErrors(&allErrors)
    .getErrorMessage(&errorMsg)
    .onGraphQLError([](const std::vector<GraphQLError>& errors) {
      for (const auto& err : errors) {
        Serial.printf("Error: %s\n", err.message.c_str());
      }
    });
```

### Estructura `GraphQLError`
```cpp
struct GraphQLLocation {
  int line;
  int column;
};

struct GraphQLError {
  String message;
  std::vector<GraphQLLocation> locations;
  std::vector<String> path;
  String extensions;
};
```

---

## Streaming y Entrega Incremental (`@defer` / `multipart/mixed`)

Al consumir endpoints que soportan `@defer` o `@stream`, la respuesta se parsea como un stream `multipart/mixed` directamente desde el buffer de red sin almacenar toda la respuesta en el heap:

```cpp
client.graphql("/graphql")
    .query("query { user { name ... @defer { bio } } }")
    .getData("user.name", &initialName)
    .onIncremental([](const GraphQLIncrementalPayload& payload) {
      Serial.printf("Chunk recibido para la ruta: %s (hasNext: %d)\n",
                    payload.path.c_str(), payload.hasNext);
    });
```
