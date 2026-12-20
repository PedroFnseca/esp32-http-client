---
title: "Manejo de Errores GraphQL y Respuestas Parciales en ESP32"
description: "Cómo manejar errores GraphQL, inspeccionar mensajes, ubicaciones, rutas y extensiones preservando los datos parciales en ESP32."
keywords: "errores GraphQL ESP32, datos parciales GraphQL, GraphQLError"
tags:
  - examples
  - graphql
  - errors
---
# Manejo de Errores GraphQL y Respuestas Parciales

En GraphQL, los errores a nivel de campo no cancelan necesariamente toda la petición. Los servidores suelen devolver tanto `"data"` (con los campos resueltos) como `"errors"` en la misma respuesta.

`ESP32-HTTP-Client` **preserva todos los bindings de datos resueltos correctamente** mientras deja disponibles los objetos de error para su inspección.

---

## Acceder a Errores y Datos Parciales

```cpp
int userId = 0;
String userName;
GraphQLError error;

client.graphql("/graphql")
    .query("query { user { id name restrictedProfile } }")
    .getData("user.id", &userId)
    .getData("user.name", &userName)
    .getError(&error)
    .onGraphQLError([](const std::vector<GraphQLError>& errors) {
      for (const auto& err : errors) {
        Serial.printf("Error: %s\n", err.message.c_str());
        for (const auto& loc : err.locations) {
          Serial.printf("  en línea %d, col %d\n", loc.line, loc.column);
        }
        if (!err.extensions.isEmpty()) {
          Serial.printf("  extensions: %s\n", err.extensions.c_str());
        }
      }
    });

// ¡Los datos parciales se conservan y se llenan!
if (userId > 0) {
  Serial.printf("ID de usuario: %d, Nombre: %s\n", userId, userName.c_str());
}
```

---

## Manejo de Códigos de Estado HTTP

Bajo la especificación GraphQL over HTTP, los errores de validación o sintaxis devuelven HTTP 400 con un cuerpo de respuesta GraphQL que contiene `"errors"`. `GraphQLRequest` hace parse de los errores sin importar los códigos de estado 4xx/5xx:

```cpp
String errorMessage;

client.graphql("/graphql")
    .query("query { syntaxError ")
    .getErrorMessage(&errorMessage);

if (!errorMessage.isEmpty()) {
  Serial.printf("Error parseado: %s\n", errorMessage.c_str());
}
```
