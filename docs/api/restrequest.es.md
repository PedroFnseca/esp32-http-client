---
title: "Referencia RestRequest: Builder Fluido C++ para ESP32"
description: "Referencia de la API de RestRequest: encadenamiento de métodos para query params, body JSON, binding de campos, callbacks y códigos de estado."
keywords: "clase RestRequest ESP32, builder HTTP fluido C++, getBody RestRequest, builder REST API ESP32"
tags:
  - api
  - request
  - class
---
# RestRequest

El builder fluido de peticiones devuelto por cada método HTTP en [`ESP32HTTPClient`](esp32httpclient.md). Todos los métodos del builder devuelven `RestRequest&`, lo que permite un encadenamiento fluido.

**La petición HTTP se envía automáticamente** cuando el objeto `RestRequest` sale de alcance (al final de la sentencia).

!!! note "Semántica de copia"
    `RestRequest` es **solo de movimiento (move-only)** — no se puede copiar. Está diseñado para usarse en una sola expresión encadenada.

---

## Construcción de la Petición

### `path(key, value)`

Reemplaza un placeholder (p. ej., `{id}` o `id`) en la ruta de la URL. Encadenable.

```cpp
template <typename T>
RestRequest& path(const char* key, T value);
```

**Tipos soportados para `value`:** `int`, `long`, `float`, `double`, `bool`, `const char*`, `char*`

**Ejemplo:**
```cpp
// Produce: GET /users/15
client.get("/users/{id}")
      .path("id", 15);
```

---

### `query(key, value)`

Añade un parámetro de consulta (query parameter) a la URL. Encadenable.

```cpp
template <typename T>
RestRequest& query(const char* key, T value);
```

**Tipos soportados para `value`:** `int`, `long`, `float`, `double`, `bool`, `const char*`, `char*`

**Ejemplo:**
```cpp
// Produce: GET /users?page=2&limit=20&search=pedro
client.get("/users")
      .query("page",   2)
      .query("limit",  20)
      .query("search", "pedro");
```

---

### `body(key, value)`

Añade un campo al body JSON de la petición. Establece automáticamente `Content-Type: application/json`. Encadenable.

```cpp
template <typename T>
RestRequest& body(const char* key, T value);
```

**Tipos soportados para `value`:** `int`, `long`, `float`, `double`, `bool`, `const char*`, `char*`

**Serialización por tipo:**

| Tipo C++ | Ejemplo de salida JSON |
| :--- | :--- |
| `const char*` / `char*` | `"string value"` |
| `int` | `42` |
| `long` | `1721156604` |
| `float` | `24.5` (hasta 5 dígitos significativos) |
| `double` | `3.14159265` (hasta 9 dígitos significativos) |
| `bool` | `true` o `false` |

> **Longitud de los valores:** los valores pasados a `path()`, `query()` y `body()` se almacenan en memoria asignada dinámicamente, por lo que no hay un límite de tamaño fijo y nunca se truncan; el único límite es el heap disponible. Esto solo aplica al almacenamiento: el tipo JSON sigue determinándose por el tipo C++, tal como muestra la tabla anterior (los números y booleanos se envían sin comillas, y el texto se envía como string).

**Ejemplo:**
```cpp
// Body: {"name":"Pedro","age":21,"active":true,"score":9.87}
client.post("/users")
      .body("name",   "Pedro")
      .body("age",    21)
      .body("active", true)
      .body("score",  9.87f);
```

---

### `body(struct)`

Serializa un struct C++ mapeado con `REST_JSON_MAP` y lo establece como el body JSON completo de la petición. Encadenable.

```cpp
template <typename T>
RestRequest& body(const T& obj);
```

**Ejemplo:**
```cpp
User user = {15, "Pedro", 9.8f, true};
client.post("/users").body(user);
```

---

### `timeout(timeoutMs)`

Establece un timeout de red por petición en milisegundos, sobrescribiendo el timeout predeterminado del cliente. Encadenable.

```cpp
RestRequest& timeout(uint16_t timeoutMs);
```

**Ejemplo:**
```cpp
client.get("/quick-data").timeout(1500);
```

---

### `retry(maxRetry)` / `maxRetry(maxRetry)`

Define el número máximo de reintentos automáticos ante fallos de red para esta petición específica, sobrescribiendo el valor predeterminado del cliente. Encadenable.

```cpp
RestRequest& retry(int maxRetry);
RestRequest& maxRetry(int maxRetry);
```

**Ejemplo:**
```cpp
client.get("/critical-data").retry(3);
```

---

### `onSuccess(callback)`

Registra un callback por petición que se ejecuta si el código de estado HTTP de la respuesta es 2xx (`200 <= code < 300`). Encadenable.

```cpp
RestRequest& onSuccess(HttpResponseCallback cb);
```

**Ejemplo:**
```cpp
client.get("/users")
      .onSuccess([](int code) {
          Serial.printf("Petición exitosa con HTTP %d\n", code);
      })
      .getBody("id", &id);
```

---

### `onError(callback)`

Registra un callback por petición que se ejecuta si la petición falla (`code < 200 || code >= 400`). Recibe el código de estado y un mensaje opcional con la descripción del error. Encadenable.

```cpp
RestRequest& onError(HttpErrorCallback cb);
RestRequest& onError(HttpResponseCallback cb);
```

**Ejemplo:**
```cpp
client.get("/users")
      .onError([](int code, const char* message) {
          Serial.printf("Petición fallida (%d): %s\n", code, message);
      })
      .getBody("id", &id);
```

---

### `onResponse(callback)`

Registra un callback por petición que se ejecuta cuando la petición finaliza, sin importar si tuvo éxito o falló. Encadenable.

```cpp
RestRequest& onResponse(HttpResponseCallback cb);
```

**Ejemplo:**
```cpp
client.get("/users")
      .onResponse([](int code) {
          Serial.printf("Finalizó con código %d\n", code);
      })
      .getBody("id", &id);
```

---
## Extracción de la Respuesta

`getBody()` registra un enlace (binding) entre una **ruta de clave JSON** y una **variable destino**. Si no se encuentra la clave, la variable destino **permanece sin cambios**. Todas las sobrecargas son encadenables.

---

### `getBody(key, target)`

Enlaza un campo de la respuesta JSON a una variable local mediante sobrecargas específicas por tipo:

```cpp
RestRequest& getBody(const char* key, int* target);
RestRequest& getBody(const char* key, long* target);
RestRequest& getBody(const char* key, float* target);
RestRequest& getBody(const char* key, double* target);
RestRequest& getBody(const char* key, bool* target);
RestRequest& getBody(const char* key, char* target, size_t maxLength);
template <size_t N> RestRequest& getBody(const char* key, char (&target)[N]);
RestRequest& getBody(const char* key, String* target);
```

**Tipos de destino soportados:**

| Tipo de variable | Tipo JSON esperado | Comportamiento |
| :--- | :--- | :--- |
| `int*` | Número entero | Trunca decimales si están presentes |
| `long*` | Número entero | Útil para timestamps Unix e IDs grandes |
| `float*` | Número de punto flotante | Hasta 5 dígitos significativos. Soporta notación científica (p. ej., `6.02e+2`, `-2.5E-3`) |
| `double*` | Número de punto flotante | Hasta 9 dígitos significativos. Soporta notación científica (p. ej., `6.02e+2`, `-2.5E-3`) |
| `bool*` | Booleano | `true` o `false` |
| `char*`, `size_t` / `char[N]` | String | Copia hasta `N-1` caracteres, terminado en nulo |
| `String*` | String / Object / Array | Copia el valor como texto o JSON crudo |

**Ejemplo:**
```cpp
int count;
float temp;
bool active;
char city[64];
long timestamp;

client.get("/sensor/data")
      .getBody("count",       &count)
      .getBody("temperature", &temp)
      .getBody("active",      &active)
      .getBody("location",    city)
      .getBody("timestamp",   &timestamp);
```

---

### Capturar JSON Crudo con `String`

Pasa un `String*` para capturar objetos completos, arreglos o toda la respuesta sin deserializar:

```cpp
String entireResponse;
String firstUser;

client.get("/users")
      .getBody("",  &entireResponse) // Captura toda la respuesta desde la raíz
      .getBody("0", &firstUser);     // Captura el primer elemento del arreglo como JSON crudo
```

!!! warning "Advertencia de memoria"
    Usar `String` con payloads grandes reserva memoria dinámicamente en el heap. Prefiere tipos primitivos o structs mapeados siempre que sea posible.

---

### Mapeo de Structs con `getBody(&struct)`

Enlaza y rellena un struct C++ mapeado con `REST_JSON_MAP` directamente desde la raíz o desde una ruta anidada:

```cpp
template <typename T> RestRequest& getBody(T* target);
template <typename T> RestRequest& getBody(const char* key, T* target);
```

**Ejemplo:**
```cpp
User user;
UserProfile profile;

client.get("/user/1").getBody(&user);
client.get("/dashboard").getBody("data.profile", &profile);
```

---

### Filtrado y recolección de arreglos

Usa `filterArray(path)` con `equals()` o `notEquals()` y `collect()` para conservar únicamente los objetos de un arreglo cuyo campo coincida. La ruta es relativa a cada elemento del arreglo y puede anidarse con puntos.

```cpp
std::vector<Weather> forecasts;

// Respuesta con forma [{"location": {"countryCode": "..."}}, {...}]
client.get("/forecast")
      .filterArray("location.countryCode").equals("CA")
      .collect(&forecasts);
```

`collect(&vector)` requiere un struct mapeado (`REST_JSON_MAP`) y añade únicamente los objetos que coinciden al vector destino. Los elementos que no son objetos se omiten.

`equals()` y `notEquals()` aceptan `bool`, `int`, `unsigned int`, `long`, `unsigned long`, `long long`, `unsigned long long`, `float`, `double`, `const char*` y `String`.

```cpp
.filterArray("storm").equals(true)
.filterArray("temperature").notEquals(0)
```

`filterArray()` es opcional. Sin él, `collect()` añade todos los elementos del arreglo:

```cpp
// Respuesta con forma [{...}, {...}]
client.get("/forecast")
      .collect(&forecasts);
```

Para capturar los objetos coincidentes como JSON crudo en su lugar, pasa un destino `String`:

!!! warning "Advertencia de memoria"
    Usar `String` con payloads grandes reserva memoria dinámicamente en el heap. Prefiere tipos primitivos o structs mapeados siempre que sea posible.

```cpp
String forecast;

client.get("/forecast")
      .filterArray("location.countryCode").equals("CA")
      .collect(&forecast);
```

El destino contiene todos los objetos que coinciden como un arreglo JSON, incluso cuando la raíz de la respuesta es un solo objeto.

**Notas y limitaciones**

- Un campo ausente o `null` nunca coincide, ni siquiera con `notEquals()`.
- Los valores de filtro de tipo string están limitados a 63 caracteres.
- Un valor de filtro `float` se redondea a 5 dígitos significativos antes de la comparación, y el número JSON se compara como `double`. Usa `double` para una comparación exacta.
- Si nada coincide, o si la respuesta no tiene la forma esperada (por ejemplo, la ruta del arreglo no existe o apunta a un string o número), el destino permanece sin cambios y no se reporta ningún error.

---

### Arreglos dentro de un objeto

`filterArray(key, arrayPath)` acepta la ruta del arreglo que contiene los objetos, `arrayPath`, como segundo argumento opcional. Si se omite, el arreglo es la raíz de la respuesta. La ruta puede anidarse con puntos e índices de arreglo, igual que la clave de `getBody()`.

```cpp
// Respuesta con forma {"apiType": "rest", "data": [...]}
client.get("/forecast")
      .filterArray("location.countryCode", "data").equals("CA")
      .collect(&forecasts);
```

Para recolectar todos los elementos de un arreglo anidado sin filtrar, usa una clave vacía:

```cpp
client.get("/forecast")
      .filterArray("", "data")
      .collect(&forecasts);
```

Si la raíz de la respuesta (o el objeto en `arrayPath`) es un objeto en lugar de un arreglo, ese objeto se trata como un único elemento.

```cpp
// Respuesta con forma {"location": {"countryCode": "CA"}, "temperature": -2}
client.get("/forecast")
      .filterArray("location.countryCode").equals("CA")
      .collect(&forecasts);   // forecasts.size() == 1
```

---

## Extracción de Headers de Respuesta {: #extracting-response-headers }

`getHeader()` registra la extracción de headers HTTP de la respuesta. La búsqueda **no distingue entre mayúsculas y minúsculas** (`case-insensitive`, p. ej., `"token"`, `"TOKEN"` y `"Token"` son equivalentes). Si el header no está presente en la respuesta, la variable destino **permanece sin cambios**. Todas las sobrecargas son encadenables.

### `getHeader(name, target)`

```cpp
RestRequest& getHeader(const char* name, String* target);
RestRequest& getHeader(const char* name, char* target, size_t maxLength);
template <size_t N> RestRequest& getHeader(const char* name, char (&target)[N]);
RestRequest& getHeader(const char* name, int* target);
RestRequest& getHeader(const char* name, long* target);
RestRequest& getHeader(const char* name, float* target);
RestRequest& getHeader(const char* name, double* target);
RestRequest& getHeader(const char* name, bool* target);
```

**Tipos de destino soportados:**

| Tipo de variable | Formato del header | Conversión / Comportamiento |
| :--- | :--- | :--- |
| `String*` | Texto | Copia el valor completo del header |
| `char*`, `size_t` / `char[N]` | Texto | Copia hasta `N-1` caracteres, terminado en nulo |
| `int*` | Numérico | Se parsea con `atoi` (p. ej., `Content-Length`) |
| `long*` | Numérico | Se parsea con `atol` (p. ej., `X-Timestamp`) |
| `float*` | Numérico | Se parsea con `strtof` (p. ej., `X-Rate-Limit`) |
| `double*` | Numérico | Se parsea con `strtod` |
| `bool*` | Texto / Booleano | `true` para `"true"` o `"1"`, `false` en cualquier otro caso |

**Ejemplo:**
```cpp
String token;
char contentType[64];
int contentLength;
bool isCached;

client.get("/auth")
      .getHeader("token",          &token)
      .getHeader("Content-Type",   contentType)
      .getHeader("Content-Length", &contentLength)
      .getHeader("X-Cache-Hit",    &isCached)
      .getBody("id", &id);
```

---

## Referencia de Notación de Rutas

| Cadena de ruta | A qué apunta |
| :--- | :--- |
| `"name"` | Campo `name` en la raíz |
| `"address.city"` | Campo anidado: `address` → `city` |
| `"address.geo.lat"` | Anidación profunda: `address` → `geo` → `lat` |
| `"0.name"` | Campo `name` del primer elemento del arreglo |
| `"1.address.city"` | Campo anidado `city` del segundo elemento del arreglo |
| `""` | El objeto o arreglo raíz completo (usar con `String*`) |
