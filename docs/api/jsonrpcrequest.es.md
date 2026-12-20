---
title: "Referencia JsonRpcRequest: Cliente JSON-RPC 2.0 ESP32"
description: "Referencia de la API de JsonRpcRequest: encadenamiento para llamadas JSON-RPC 2.0, parámetros posicionales y nombrados, IDs, notificaciones y errores."
keywords: "clase JsonRpcRequest ESP32, cliente JSON-RPC 2.0 ESP32, JSON-RPC HTTP, notificaciones JSON-RPC, manejo de errores JSON-RPC"
tags:
  - api
  - jsonrpc
  - request
  - class
---
# JsonRpcRequest

El builder fluido de peticiones devuelto por `.jsonRpc(path)` y `.jsonrpc(path)` en [`ESP32HTTPClient`](esp32httpclient.md). Todos los métodos del builder devuelven `JsonRpcRequest&`, lo que permite un encadenamiento fluido y limpio.

**La petición JSON-RPC se envía automáticamente** cuando el objeto `JsonRpcRequest` sale de alcance (al final de la sentencia) o al llamar explícitamente a `.execute()`.

!!! note "Semántica de copia"
    `JsonRpcRequest` es **solo de movimiento (move-only)** — no se puede copiar. Está diseñado para usarse en una sola expresión encadenada o moverse de forma segura.

---

## Resumen de Encadenamiento de Métodos

```cpp
ESP32HTTPClient client("https://api.example.com");

int sum = 0;
client.jsonRpc("/rpc")
    .method("add")
    .param(15)
    .param(27)
    .id(1)
    .getResult(&sum);
```

---

## Configuración del Método e ID

### `method(name)`
Define el nombre del método remoto a invocar.
```cpp
JsonRpcRequest& method(const char* methodName);
JsonRpcRequest& method(const String& methodName);
```

### `id(reqId)`
Define un ID de petición configurable (entero o string).
```cpp
JsonRpcRequest& id(int reqId);
JsonRpcRequest& id(long reqId);
JsonRpcRequest& id(const char* reqId);
JsonRpcRequest& id(const String& reqId);
```

### `nullId()`
Establece explícitamente el campo `"id"` como `null`.
```cpp
JsonRpcRequest& nullId();
```

### `notification()` / `asNotification()`
Configura la petición como una notificación JSON-RPC 2.0. El campo `"id"` se omite por completo del payload según la especificación JSON-RPC 2.0 y no se espera body de respuesta del servidor.
```cpp
JsonRpcRequest& notification(bool enable = true);
JsonRpcRequest& asNotification();
```

---

## Parámetros

Soporta tanto parámetros posicionales (arreglo) como nombrados (objeto), JSON crudo y structs C++ decorados con `REST_JSON_MAP`.

### Parámetros Posicionales (Arreglo)
Llamar a `.param(val)` o `.positionalParam(val)` añade valores a una lista de parámetros en arreglo JSON:
```cpp
client.jsonRpc("/rpc")
    .method("subtract")
    .param(42)
    .param(23);
// Payload JSON: {"jsonrpc":"2.0","method":"subtract","params":[42,23],"id":1}
```

### Parámetros Nombrados (Objeto)
Llamar a `.param(name, val)` o `.namedParam(name, val)` construye un objeto JSON clave-valor:
```cpp
client.jsonRpc("/rpc")
    .method("subtract")
    .param("minuend", 42)
    .param("subtrahend", 23);
// Payload JSON: {"jsonrpc":"2.0","method":"subtract","params":{"minuend":42,"subtrahend":23},"id":1}
```

Tipos de parámetros soportados:
* `int`, `unsigned int`, `long`, `unsigned long`, `long long`, `unsigned long long`
* `float`, `double`
* `bool`
* `const char*`, `String`

### Parámetros tipo Struct
Los structs C++ decorados con `REST_JSON_MAP` pueden pasarse directamente como el objeto de parámetros o como un parámetro nombrado:
```cpp
struct SensorData {
  float temp;
  int humidity;
  REST_JSON_MAP(REST_FIELD(temp), REST_FIELD(humidity))
};

SensorData data{24.5f, 60};
client.jsonRpc("/rpc").method("report").params(data);
```

### Parámetros en JSON Crudo
Para parámetros JSON preformateados:
```cpp
client.jsonRpc("/rpc")
    .method("complex")
    .rawParams("[{\"nested\": true}]");
```

---

## Binding y Parse de Resultados

Los resultados pueden enlazarse directamente a variables, procesándose en streaming sin almacenar toda la respuesta en el heap.

### Binding de Resultado Primitivo
```cpp
int result = 0;
client.jsonRpc("/rpc").method("add").param(10).param(5).getResult(&result);
```

### Binding de Subruta de Objeto
Cuando el resultado es un objeto JSON, extrae subcampos mediante su ruta:
```cpp
float temp = 0.0f;
String unit = "";
client.jsonRpc("/rpc")
    .method("getWeather")
    .getResult("temperature", &temp)
    .getResult("unit", &unit);
```

### Binding de Resultado a Struct
Deserializa directamente el objeto resultado en un struct:
```cpp
struct Weather {
  float temperature;
  String unit;
  REST_JSON_MAP(REST_FIELD(temperature), REST_FIELD(unit))
};

Weather w;
client.jsonRpc("/rpc").method("getWeather").getResult(&w);
```

### Binding de Elemento de Arreglo
```cpp
int first = 0, second = 0;
client.jsonRpc("/rpc")
    .method("getNumbers")
    .getResult("[0]", &first)
    .getResult("[1]", &second);
```

### Resultado y Respuesta Crudos
```cpp
String rawResult;
String rawResponse;
client.jsonRpc("/rpc")
    .method("getData")
    .getRawResult(&rawResult)
    .getRawResponse(&rawResponse);
```

---

## Manejo de Errores

Las respuestas de error JSON-RPC 2.0 (`"error": {"code": -32601, "message": "...", "data": "..."}`) se parsean y exponen automáticamente.

### Callback
```cpp
client.jsonRpc("/rpc")
    .method("invalidMethod")
    .onJsonRpcError([](const JsonRpcError& err) {
      Serial.printf("Error JSON-RPC %d: %s\n", err.code, err.message.c_str());
      if (!err.data.isEmpty()) {
        Serial.printf("Detalles: %s\n", err.data.c_str());
      }
    });
```

### Inspección Directa
```cpp
JsonRpcError err;
auto req = client.jsonRpc("/rpc");
req.method("compute").getError(&err);
req.execute();

if (req.hasJsonRpcError()) {
  Serial.printf("Código: %d, Mensaje: %s\n", err.code, err.message.c_str());
}
```

### Constantes Estándar de Error
| Constante | Valor | Descripción |
|---|---|---|
| `JSONRPC_PARSE_ERROR` | `-32700` | JSON inválido recibido por el servidor |
| `JSONRPC_INVALID_REQUEST` | `-32600` | El payload no es una petición JSON-RPC 2.0 válida |
| `JSONRPC_METHOD_NOT_FOUND` | `-32601` | El método no existe |
| `JSONRPC_INVALID_PARAMS` | `-32602` | Parámetros inválidos |
| `JSONRPC_INTERNAL_ERROR` | `-32603` | Error interno del servidor JSON-RPC |
| `JSONRPC_SERVER_ERROR_START` | `-32099` | Inicio del rango de errores reservado para el servidor |
| `JSONRPC_SERVER_ERROR_END` | `-32000` | Fin del rango de errores reservado para el servidor |

---

## Configuración HTTP

* `header(name, value)`: Añade un header HTTP personalizado para esta petición.
* `contentType(type)`: Sobrescribe el `Content-Type` predeterminado (`application/json`).
* `timeout(ms)`: Establece un timeout personalizado para la petición.
* `maxRetry(count)`: Define el número máximo de reintentos ante fallos de conexión.
* `path(param, value)`: Resuelve `{param}` en la ruta de la URL.
* `queryParam(key, value)`: Añade query parameters a la URL.
