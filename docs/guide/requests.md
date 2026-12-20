---
title: "Making HTTP GET, POST, PUT, PATCH & DELETE Requests on ESP32"
description: "Complete guide to sending REST API requests with ESP32HTTPClient: query parameters, JSON payloads, request chaining, and HTTP methods."
keywords: "ESP32 HTTP GET POST, ESP32 REST API request, ESP32 send JSON payload, RestRequest C++ ESP32"
tags:
  - guide
  - request
  - http
---
# Making Requests

Every HTTP method on `ESP32HTTPClient` returns a `RestRequest` object. You can chain `.query()`, `.body()`, and `.getBody()` calls on it. The request is dispatched automatically when the chain goes out of scope (i.e., at the end of the statement).

---

## GET

```cpp
client.get("/todos/1");
```

### Path Parameters

Use `.path(key, value)` to dynamically substitute `{placeholder}` parameters in the URL path. Supports `int`, `float`, `double`, `long`, `bool`, and `const char*`.

```cpp
// Produces: GET /users/15
client.get("/users/{id}")
      .path("id", 15);
```

### Query Parameters

Use `.query(key, value)` to append URL parameters. Supports `int`, `float`, `double`, `long`, `bool`, and `const char*`.

```cpp
// Produces: GET /users?page=2&limit=20&search=pedro
client.get("/users")
      .query("page", 2)
      .query("limit", 20)
      .query("search", "pedro");
```

---

## POST

Use `.body(key, value)` to build the JSON body. The `Content-Type` is automatically set to `application/json`.

```cpp
// Body: {"title": "foo", "body": "bar", "userId": 1}
int newId;

client.post("/posts")
      .body("title", "foo")
      .body("body", "bar")
      .body("userId", 1)
      .getBody("id", &newId);

// Check creation status
if (client.getStatusCode() == 201) {
    Serial.printf("Created with ID: %d\n", newId);
}
```

---

## PUT / update

`put()` and `update()` are aliases for the same `HTTP PUT` method:

```cpp
client.put("/lights/1").body("state", "OFF");
// or equivalently:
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

DELETE requests can optionally include a body:

```cpp
client.del("/sessions")
      .body("userId", 42);
```

---

## Following Redirects

Redirects are disabled by default. Configure the behavior on the client before sending a request:

```cpp
client.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
client.setRedirectLimit(5);

client.get("/redirect");
```

`setFollowRedirects()` accepts the following modes:

| Mode | Behavior |
| :--- | :--- |
| `HTTPC_DISABLE_FOLLOW_REDIRECTS` | Do not follow redirects (default). |
| `HTTPC_STRICT_FOLLOW_REDIRECTS` | Follow only `GET` and `HEAD` redirects, using the same method. |
| `HTTPC_FORCE_FOLLOW_REDIRECTS` | Follow redirects for every method, preserving the method, body, and headers. |

Use `setRedirectLimit()` to limit the number of redirects followed by a
request. The default limit is `10`.

---

## Supported Value Types for `.path()`, `.query()`, and `.body()`

| C Type | JSON output | Example |
| :--- | :--- | :--- |
| `const char*` / `char*` | `"string"` (quoted) | `.body("name", "Pedro")` |
| `String` | `"string"` (quoted) | `.body("title", title)` |
| `int` / `unsigned int` | `42` | `.body("age", 21)` |
| `long` / `unsigned long` | `1721000000` | `.body("ts", unixTime)` |
| `long long` / `uint64_t` | `12345678901234` | `.body("id", largeId)` |
| `float` | `24.5` | `.body("temp", 24.5f)` |
| `double` | `3.14159265` | `.body("pi", 3.14159265)` |
| `bool` | `true` / `false` | `.body("active", true)` |

---

## JSON-RPC 2.0 Requests

For JSON-RPC 2.0 APIs over HTTP/HTTPS, use `client.jsonRpc(path)`. Supports positional parameters (array), named parameters (object), request IDs, notifications, and error handling:

```cpp
int sum = 0;
client.jsonRpc("/rpc")
      .method("add")
      .param(15)
      .param(27)
      .id(1)
      .getResult(&sum);
```

For sending notifications (no response expected):

```cpp
client.jsonRpc("/rpc")
      .method("logEvent")
      .asNotification()
      .param("event", "boot");
```

---

## Checking the HTTP Status Code

After any request, use `getStatusCode()` to inspect the result:

```cpp
client.get("/api/status");

int code = client.getStatusCode();
if (code == 200) {
    Serial.println("OK");
} else if (code < 0) {
    Serial.println("Connection error");
} else {
    Serial.printf("HTTP error: %d\n", code);
}
```

!!! note "Status code availability"
    `getStatusCode()` always returns the code from the **last completed request**. Negative values indicate a network-level error (e.g., no connection).

---

## Next Step

→ [Reading Responses](responses.md)
