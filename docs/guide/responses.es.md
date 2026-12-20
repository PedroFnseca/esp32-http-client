---
title: "Leer Respuestas HTTP y Parse JSON Zero-Heap en ESP32"
description: "Aprende a vincular campos JSON de respuestas HTTP directamente a tipos primitivos, structs y arrays en C++ sin asignación dinámica en ESP32."
keywords: "ESP32 JSON binding, parser JSON zero-heap ESP32, leer respuesta HTTP Arduino ESP32, getBody ESP32HTTPClient"
tags:
  - guide
  - response
  - json
---
# Leer Respuestas

El núcleo de ESP32-HTTP-Client es su sistema de **binding de respuestas**. En lugar de hacer parse manual de una cadena JSON, registras bindings que le indican a la librería exactamente qué variables debe llenar.

---

## Binding Básico con `getBody()`

`getBody()` está sobrecargado para cada tipo de C soportado. Registra un binding entre una **ruta de clave JSON** y un **puntero a la variable destino**.

```cpp
int count;
float temperature;
bool active;
char name[64];
long timestamp;

client.get("/sensor")
      .getBody("count",       &count)
      .getBody("temperature", &temperature)
      .getBody("active",      &active)
      .getBody("name",        name, sizeof(name))
      .getBody("timestamp",   &timestamp);
```

---

## Tipos Soportados

| Firma del método | Tipo JSON coincidente | Notas |
| :--- | :--- | :--- |
| `getBody(key, int* target)` | number | Se aplica truncamiento a entero |
| `getBody(key, float* target)` | number | Hasta 5 dígitos significativos. Soporta notación científica (ej. `6.02e+2`, `-2.5E-3`) |
| `getBody(key, double* target)` | number | Hasta 9 dígitos significativos. Soporta notación científica (ej. `6.02e+2`, `-2.5E-3`) |
| `getBody(key, long* target)` | number | Úsalo para timestamps Unix |
| `getBody(key, bool* target)` | boolean | Coincide con `true` / `false` |
| `getBody(key, char* target, size_t maxLen)` | string | Copia hasta `maxLen-1` bytes |
| `getBody(key, String* target)` | string / object / array | `String` de Arduino, ver abajo |

### Soporte de Notación Científica

Los números formateados en notación científica o exponencial se convierten directamente en variables `float` y `double`:

```cpp
float  positiveExp;
double negativeExp;

// Respuesta: { "positive_exp": 6.02e+2, "negative_exp": -2.5E-3 }
client.get("/sensor")
      .getBody("positive_exp", &positiveExp) // 602.0
      .getBody("negative_exp", &negativeExp); // -0.0025
```

Se soportan tanto `e` minúscula como `E` mayúscula, con exponentes opcionales positivos (`+`) o negativos (`-`).

---

## Notación de Punto para Campos Anidados

Usa `.` como separador de ruta para acceder a objetos JSON anidados:

```cpp
// Respuesta: { "address": { "city": "Gwenborough", "geo": { "lat": "-37.3159" } } }

char city[64];
char lat[32];

client.get("/users/1")
      .getBody("address.city",    city, sizeof(city))
      .getBody("address.geo.lat", lat,  sizeof(lat));
```

No existe un límite práctico para la profundidad de anidación.

---

## Índices Numéricos para Arrays

Usa un número entero como segmento de ruta para acceder a un elemento específico de un array JSON:

```cpp
// Respuesta: [{ "name": "Alice" }, { "name": "Bob" }]

char first[32], second[32];

client.get("/users")
      .getBody("0.name", first,  sizeof(first))   // primer elemento
      .getBody("1.name", second, sizeof(second));  // segundo elemento
```

Puedes combinar libremente índices de array con notación de punto:

```cpp
// Respuesta: [{ "address": { "city": "Gwenborough" } }, ...]
char city[64];
client.get("/users")
      .getBody("1.address.city", city, sizeof(city));
```

---

## Capturar JSON Sin Procesar con `String`

Vincula un puntero `String*` para capturar un objeto o array JSON completo como cadena sin procesar y procesarlo manualmente:

```cpp
String entireResponse;
String secondUser;

client.get("/users")
      .getBody("",  &entireResponse) // captura el array raíz
      .getBody("1", &secondUser);    // captura el segundo objeto de usuario
```

!!! warning "Advertencia de memoria"
    Capturar objetos o arrays completos en un `String` de Arduino provoca asignación dinámica en el heap. Evita este patrón con payloads grandes, ya que puede fragmentar o agotar el heap del dispositivo. Usa bindings tipados siempre que sea posible.

---

## Leer Headers de Respuesta con `getHeader()` {: #reading-response-headers-with-getheader }

Además de los campos del cuerpo JSON, puedes extraer headers HTTP de la respuesta directamente usando `getHeader()`.

```cpp
String token;
char contentType[64];
int contentLength;

client.get("/auth")
      .getHeader("token",          &token)
      .getHeader("Content-Type",   contentType)
      .getHeader("Content-Length", &contentLength)
      .getBody("id", &id);
```

Las búsquedas de headers **no distinguen entre mayúsculas y minúsculas**, por lo que `"token"`, `"TOKEN"` y `"Token"` funcionan de forma idéntica.

---

## Leer Respuestas JSON-RPC 2.0 con `getResult()`

Al trabajar con peticiones JSON-RPC 2.0, el resultado se extrae con `.getResult()` en lugar de `.getBody()`. Esto soporta tipos primitivos en la raíz, campos anidados, structs mapeados y extracción de JSON sin procesar directamente:

```cpp
// 1. Binding primitivo a la raíz "result"
int sum = 0;
client.jsonRpc("/rpc").method("add").param(10).param(20).getResult(&sum);

// 2. Campo anidado dentro del objeto "result"
char city[32] = {0};
client.jsonRpc("/rpc").method("getUser").param("id", 1).getResult("address.city", city, sizeof(city));

// 3. Binding a un struct mapeado
User profile;
client.jsonRpc("/rpc").method("getUser").param("id", 1).getResult(&profile);

// 4. Cadena JSON sin procesar de "result"
String rawResult;
client.jsonRpc("/rpc").method("getMetrics").getRawResult(&rawResult);
```

### Inspeccionar Errores JSON-RPC

Si el servidor devuelve un objeto de error JSON-RPC 2.0 (`{"error": {"code": -32601, "message": "Method not found"}}`), el código de estado HTTP podría seguir siendo `200 OK`. Puedes detectar e inspeccionar errores JSON-RPC usando `.getError()` o `.onJsonRpcError()`:

```cpp
JsonRpcError error;
client.jsonRpc("/rpc")
      .method("unknownMethod")
      .getError(&error)
      .onJsonRpcError([](const JsonRpcError& err) {
          Serial.printf("Código de error: %d, Mensaje: %s\n", err.code, err.message.c_str());
      });

if (error.code != 0) {
    Serial.printf("Error JSON-RPC encontrado: %s\n", error.message.c_str());
}
```

---

## Garantías de Seguridad

!!! note "Las claves y headers ausentes son seguros"
    Si una ruta de clave JSON o un header de respuesta no existe en la respuesta, está mal escrito o el tipo no coincide, la variable destino se **deja sin cambios**. No se lanza ninguna excepción, no ocurre ningún fallo y la librería continúa procesando el resto de la respuesta.

Esto permite agregar campos o headers opcionales a tus bindings sin comprobaciones defensivas:

```cpp
int optionalField = -1; // valor por defecto
String optionalToken = "";

client.get("/data")
      .getHeader("token",         &optionalToken)
      .getBody("requiredField",   &myVar)
      .getBody("optionalField",   &optionalField); // sin cambios si no existe
```

---

## Siguiente Paso

→ [Uso Avanzado](advanced.md)
