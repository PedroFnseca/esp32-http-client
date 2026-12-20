---
title: "Peticiones HTTP GET, POST, PUT, PATCH y DELETE en ESP32"
description: "Guía completa para enviar peticiones REST con ESP32HTTPClient: parámetros query, payloads JSON, encadenamiento y métodos HTTP."
keywords: "ESP32 HTTP GET POST, peticiones API REST ESP32, enviar payload JSON ESP32, RestRequest C++ ESP32"
tags:
  - guide
  - request
  - http
---
# Realizar Peticiones

Cada método HTTP de `ESP32HTTPClient` devuelve un objeto `RestRequest`. Puedes encadenar llamadas a `.query()`, `.body()` y `.getBody()` sobre él. La petición se envía automáticamente cuando la cadena sale de ámbito (es decir, al final de la sentencia).

---

## GET

```cpp
client.get("/todos/1");
```

### Parámetros de Ruta (`path`)

Usa `.path(key, value)` para sustituir dinámicamente marcadores `{placeholder}` en la ruta de la URL. Soporta `int`, `float`, `double`, `long`, `bool` y `const char*`.

```cpp
// Produce: GET /users/15
client.get("/users/{id}")
      .path("id", 15);
```

### Parámetros Query (`query`)

Usa `.query(key, value)` para agregar parámetros a la URL. Soporta `int`, `float`, `double`, `long`, `bool` y `const char*`.

```cpp
// Produce: GET /users?page=2&limit=20&search=pedro
client.get("/users")
      .query("page", 2)
      .query("limit", 20)
      .query("search", "pedro");
```

---

## POST

Usa `.body(key, value)` para construir el cuerpo JSON. El header `Content-Type` se establece automáticamente en `application/json`.

```cpp
// Cuerpo: {"title": "foo", "body": "bar", "userId": 1}
int newId;

client.post("/posts")
      .body("title", "foo")
      .body("body", "bar")
      .body("userId", 1)
      .getBody("id", &newId);

// Verificar estado de creación
if (client.getStatusCode() == 201) {
    Serial.printf("Creado con ID: %d\n", newId);
}
```

---

## PUT / update

`put()` y `update()` son alias para el mismo método `HTTP PUT`:

```cpp
client.put("/lights/1").body("state", "OFF");
// o equivalentemente:
client.update("/lights/1").body("state", "OFF");
```

---

## PATCH

```cpp
client.patch("/config/wifi")
      .body("ssid", "NewNetwork")
      .body("password", "secret");
```

---

## DELETE

```cpp
client.del("/logs/old.log");
```

Las peticiones DELETE pueden incluir opcionalmente un cuerpo (`body`):

```cpp
client.del("/sessions")
      .body("userId", 42);
```

---

## Seguir Redirecciones

Las redirecciones están deshabilitadas por defecto. Configura el comportamiento en el cliente antes de enviar una petición:

```cpp
client.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
client.setRedirectLimit(5);

client.get("/redirect");
```

`setFollowRedirects()` acepta los siguientes modos:

| Modo | Comportamiento |
| :--- | :--- |
| `HTTPC_DISABLE_FOLLOW_REDIRECTS` | No seguir redirecciones (por defecto). |
| `HTTPC_STRICT_FOLLOW_REDIRECTS` | Seguir solo redirecciones de `GET` y `HEAD`, usando el mismo método. |
| `HTTPC_FORCE_FOLLOW_REDIRECTS` | Seguir redirecciones para todos los métodos, conservando método, cuerpo y headers. |

Usa `setRedirectLimit()` para limitar la cantidad de redirecciones que sigue una petición. El límite por defecto es `10`.

---

## Tipos de Valor Soportados para `.path()`, `.query()` y `.body()`

| Tipo en C | Salida JSON | Ejemplo |
| :--- | :--- | :--- |
| `const char*` / `char*` | `"string"` (entre comillas) | `.body("name", "Pedro")` |
| `String` | `"string"` (entre comillas) | `.body("title", title)` |
| `int` / `unsigned int` | `42` | `.body("age", 21)` |
| `long` / `unsigned long` | `1721000000` | `.body("ts", unixTime)` |
| `long long` / `uint64_t` | `12345678901234` | `.body("id", largeId)` |
| `float` | `24.5` | `.body("temp", 24.5f)` |
| `double` | `3.14159265` | `.body("pi", 3.14159265)` |
| `bool` | `true` / `false` | `.body("active", true)` |

---

## Peticiones JSON-RPC 2.0

Para APIs JSON-RPC 2.0 sobre HTTP/HTTPS, usa `client.jsonRpc(path)`. Soporta parámetros posicionales (array), parámetros nombrados (objeto), IDs de petición, notificaciones y manejo de errores:

```cpp
int sum = 0;
client.jsonRpc("/rpc")
      .method("add")
      .param(15)
      .param(27)
      .id(1)
      .getResult(&sum);
```

Para enviar notificaciones (sin esperar respuesta):

```cpp
client.jsonRpc("/rpc")
      .method("logEvent")
      .asNotification()
      .param("event", "boot");
```

---

## Verificar el Código de Estado HTTP

Después de cualquier petición, usa `getStatusCode()` para inspeccionar el resultado:

```cpp
client.get("/api/status");

int code = client.getStatusCode();
if (code == 200) {
    Serial.println("OK");
} else if (code < 0) {
    Serial.println("Error de conexión");
} else {
    Serial.printf("Error HTTP: %d\n", code);
}
```

!!! note "Disponibilidad del código de estado"
    `getStatusCode()` siempre devuelve el código de la **última petición completada**. Los valores negativos indican un error a nivel de red (por ejemplo, sin conexión).

---

## Siguiente Paso

→ [Leer Respuestas](responses.md)
