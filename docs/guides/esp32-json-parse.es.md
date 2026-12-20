---
title: "Tutorial JSON Parse en ESP32: Leer JSON sin ArduinoJson"
description: "Aprende cómo hacer parse y deserializar JSON en ESP32 sin ArduinoJson. Ejemplos completos de objetos anidados, arrays, structs en C++, POST JSON y HTTPS."
keywords: "esp32 json parse, libreria json esp32, deserializar json esp32, esp32 post json, parse json anidado esp32, parse array json esp32, zero heap json esp32"
tags:
  - guide
  - json
  - rest
  - tutorial
---

# Tutorial JSON Parse en ESP32: Leer y Deserializar Respuestas de APIs

[:material-download: Instalar ESP32-HTTP-Client](../getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: Repositorio en GitHub](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

Con **ESP32-HTTP-Client**, puedes hacer parse y deserializar respuestas JSON **directamente desde el stream HTTP hacia variables y structs de C++** usando notación de punto — sin `http.getString()`, sin `DynamicJsonDocument` y sin depender de `ArduinoJson`.

En el benchmark documentado de la librería (100 peticiones HTTPS GET consecutivas a `jsonplaceholder.typicode.com/users` en un ESP32 real), este enfoque en streaming asignó **~15 bytes de heap por petición**, frente a **~58.2 KB** con `HTTPClient + ArduinoJson`.

---

## Respuesta Rápida: Sketch Completo para Hacer Parse de JSON en ESP32

Este sketch se conecta al WiFi, consulta una API JSON real por HTTPS y extrae campos simples, objetos anidados y elementos de un array directamente hacia variables preasignadas:

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

ESP32HTTPClient client("https://jsonplaceholder.typicode.com");

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConectado al WiFi");
}

void loop() {
  int userId = 0;
  char name[64] = {0};
  char city[64] = {0};
  char lat[24] = {0};

  client.get("/users/1")
        .getBody("id", &userId)
        .getBody("name", name, sizeof(name))
        .getBody("address.city", city, sizeof(city))
        .getBody("address.geo.lat", lat, sizeof(lat));

  if (client.isSuccess()) {
    Serial.printf("ID     : %d\n", userId);
    Serial.printf("Nombre : %s\n", name);
    Serial.printf("Ciudad : %s\n", city);
    Serial.printf("Lat    : %s\n", lat);
  } else {
    Serial.printf("HTTP %d: %s\n",
                  client.getStatusCode(),
                  client.getErrorMessage().c_str());
  }

  delay(15000);
}
```

**Salida Serial Esperada:**

```text
Conectado al WiFi
ID     : 1
Nombre : Leanne Graham
Ciudad : Gwenborough
Lat    : -37.3159
```

!!! tip "Agrega validación de Root CA en producción"
    El snippet anterior usa TLS por defecto sin un Root CA fijado para que puedas probarlo rápido. Para HTTPS en producción con `setCACert()` y sincronización de hora por NTP, consulta el [Tutorial HTTPS Request en ESP32](esp32-https-request.md).

---

## 1. Parse de Campos JSON Simples (Primitivos)

Vincula claves JSON directamente a tipos de C++ con `.getBody(key, pointer)`. Los tipos primitivos soportados son `int*`, `long*`, `float*`, `double*`, `bool*`, `char*` (con `size_t` o un arreglo fijo `char[N]`) y `String*`.

```cpp
int id = 0;
long timestamp = 0;
float temperature = 0.0f;
double voltage = 0.0;
bool active = false;
char status[32] = {0};

client.get("/sensor/latest")
      .getBody("id", &id)
      .getBody("timestamp", &timestamp)
      .getBody("temperature", &temperature)
      .getBody("voltage", &voltage)
      .getBody("active", &active)
      .getBody("status", status, sizeof(status));
```

Prefiere buffers fijos `char[N]` en lugar de `String` para textos cortos si quieres evitar asignaciones dinámicas en el heap. Si un número JSON viene en notación científica (por ejemplo, `6.02e+2` o `-2.5E-3`), los enlaces `float*` y `double*` lo interpretan automáticamente.

---

## 2. Parse de Objetos JSON Anidados con Notación de Punto

Separa los niveles del objeto con un punto (`.`). El parser en streaming solo desciende por las ramas que coinciden con alguno de tus bindings registrados y salta todo lo demás byte por byte.

Dada esta respuesta de `GET /users/1`:

```json
{
  "id": 1,
  "address": {
    "street": "Kulas Light",
    "city": "Gwenborough",
    "geo": {
      "lat": "-37.3159",
      "lng": "81.1496"
    }
  }
}
```

Extrae valores profundos en una sola pasada HTTP:

```cpp
char street[64] = {0};
char city[64] = {0};
char lat[24] = {0};
char lng[24] = {0};

client.get("/users/1")
      .getBody("address.street", street, sizeof(street))
      .getBody("address.city", city, sizeof(city))
      .getBody("address.geo.lat", lat, sizeof(lat))
      .getBody("address.geo.lng", lng, sizeof(lng));
```

Para un sketch enfocado y listo para ejecutar, revisa [Parse de JSON Anidado en ESP32](../examples/nested-json.md).

---

## 3. Parse y Filtrado de Arrays JSON

Usa segmentos numéricos basados en cero para acceder a elementos dentro de un array JSON:

```cpp
char firstName[64] = {0};
char secondCity[64] = {0};

client.get("/users")
      .getBody("0.name", firstName, sizeof(firstName))
      .getBody("1.address.city", secondCity, sizeof(secondCity));
```

Cuando no conoces de antemano el índice del elemento, filtra objetos dentro de un array con `.filterArray(field, arrayPath)`, `.equals(...)` / `.notEquals(...)` y `.collect(...)`:

```cpp
struct MatchedUser {
  int id = 0;
  char name[64] = {0};

  REST_JSON_MAP(
    REST_FIELD(id),
    REST_FIELD(name)
  )
};

std::vector<MatchedUser> matches;

client.get("/users")
      .filterArray("username", "")
      .equals("Bret")
      .collect(&matches);

if (client.isSuccess() && !matches.empty()) {
  Serial.printf("Encontrado #%d: %s\n", matches[0].id, matches[0].name);
}
```

También puedes capturar un elemento o array completo en un `String` crudo con `.getBody("", &rawJson)` o `.getBody("1", &secondUserJson)`. Consulta [Parse de Arrays JSON por Índice en ESP32](../examples/array-json.md) y [Capturar Objetos y Arrays JSON Crudos en ESP32](../examples/raw-json.md).

---

## 4. Deserializar JSON en Structs de C++

Define `REST_JSON_MAP` dentro de un `struct` para mapear claves JSON de forma bidireccional — sin repetir líneas de `getBody()` por cada campo:

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

struct Todo {
  int id = 0;
  int userId = 0;
  char title[64] = {0};
  bool completed = false;

  REST_JSON_MAP(
    REST_FIELD(id),
    REST_FIELD(userId),
    REST_FIELD(title),
    REST_FIELD(completed)
  )
};

ESP32HTTPClient client("https://jsonplaceholder.typicode.com");

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  // 1. Deserializar directamente desde el stream de respuesta HTTP
  Todo todo;
  client.get("/todos/1").getBody(&todo);

  if (client.isSuccess()) {
    Serial.printf("HTTP -> #%d: %s (completed=%s)\n",
                  todo.id, todo.title, todo.completed ? "true" : "false");
  }

  // 2. Deserializar una cadena JSON local sin conexión
  const char* localJson = "{\"id\":7,\"userId\":2,\"title\":\"Check sensor\",\"completed\":true}";
  Todo parsed;
  ESP32HTTPClient::fromJson(localJson, &parsed);
  Serial.printf("Local -> #%d: %s\n", parsed.id, parsed.title);

  // 3. Serializar el struct de vuelta a una cadena JSON
  String serialized = ESP32HTTPClient::toJson(parsed);
  Serial.println(serialized);
}

void loop() {}
```

**Salida Serial Esperada:**

```text
HTTP -> #1: delectus aut autem (completed=false)
Local -> #7: Check sensor
{"id":7,"userId":2,"title":"Check sensor","completed":true}
```

Usa `REST_FIELD_NAMED("snake_case", camelCase)` cuando los nombres de las claves JSON difieren de los miembros de tu struct en C++, o `REST_JSON_MAP_EXT(Type, ...)` para structs que no puedes modificar. Más detalles en [Deserializar JSON en Structs de C++ en ESP32](../examples/struct-json.md).

---

## 5. Enviar POST JSON y Hacer Parse de la Respuesta

Encadena `.body(key, value)` (o `.body(mappedStruct)`) con `.getBody(...)` para enviar JSON y leer la respuesta JSON del servidor en una sola sentencia:

```cpp
int createdId = 0;
char savedTitle[64] = {0};

client.post("/todos")
      .body("userId", 1)
      .body("title", "Read DHT22")
      .body("completed", false)
      .getBody("id", &createdId)
      .getBody("title", savedTitle, sizeof(savedTitle));
```

Para envío periódico de telemetría de sensores, endpoints locales vs. en la nube y autenticación Bearer, lee el [Tutorial POST JSON en ESP32](esp32-post-json.md).

---

## 6. Hacer Parse de JSON sobre HTTPS Validado

Antes de realizar peticiones `https://` validadas, sincroniza el reloj del ESP32 vía NTP (`configTime`) y configura un Root CA con `setCACert()` (o un CA bundle con `setCACertBundle()`):

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// Reemplaza con el Root CA PEM obtenido mediante:
// openssl s_client -showcerts -servername api.example.com -connect api.example.com:443 </dev/null
static const char* ROOT_CA_PEM =
  "-----BEGIN CERTIFICATE-----\n"
  "...\n"
  "-----END CERTIFICATE-----\n";

ESP32HTTPClient client("https://api.example.com");

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  while (time(nullptr) < 1672531200) {
    delay(250);
  }

  client.setCACert(ROOT_CA_PEM);
  client.requireValidatedTls(true);

  float temp = 0.0f;
  client.get("/sensor/1").getBody("temperature", &temp);
  if (client.isSuccess()) {
    Serial.printf("Temp: %.2f C\n", temp);
  } else {
    Serial.printf("Error (%d): %s\n",
                  client.getStatusCode(),
                  client.getErrorMessage().c_str());
  }
  client.end();
}

void loop() {}
```

Consulta el [Tutorial HTTPS Request en ESP32](esp32-https-request.md) para ver CA bundles, mTLS, los riesgos de `setInsecure()` y diagnóstico de errores de mbedTLS.

---

## Errores Comunes al Hacer Parse de JSON y Soluciones

| Síntoma / Error | Causa | Cómo Solucionarlo |
| :--- | :--- | :--- |
| **La variable mantiene su valor inicial** | La clave falta, está mal escrita, la ruta anidada es incorrecta o el cuerpo/`Content-Type` no es JSON válido. | Inicializa siempre tus variables (`= 0`, `= {0}`). Verifica la ortografía exacta de la clave y la ruta con puntos (los arrays empiezan en 0). |
| **El campo numérico queda en `0` o el texto queda en `""`** | El valor JSON es `null`. | Por diseño, `null` reinicia `int`/`long`/`float`/`double` a `0`, `bool` a `false` y `char[]`/`String` a vacío. |
| **Tipo incorrecto (ej. string `"42"` o `"abc"` en un `int*`)** | El servidor devolvió un texto entre comillas o un valor no numérico. | Los strings numéricos se convierten con `atoi`/`strtof`; el texto no numérico evalúa a `0`. Usa `char[]` si el formato varía. |
| **El texto se corta a mitad de palabra** | El buffer `char[N]` es demasiado pequeño para la cadena. | Aumenta `N` (se reserva un byte para el terminador nulo `\0`). Los destinos `String*` usan un buffer temporal de 256 bytes para strings primitivos. |
| **La petición falla con `-11` (`Read Timeout`)** | El servidor tardó más que `setTimeout()` o se detuvo a mitad del stream. | Aumenta el timeout con `.timeout(15000)` o `client.setTimeout(15000)`. Consulta [Errores de Timeout y Callbacks](esp32-http-timeout-callback-errors.md). |
| **El heap baja o se fragmenta con `getBody("", &raw)`** | La captura en `String` crudo guarda todo el payload JSON en el heap carácter por carácter. | Prefiere `.getBody("path", ...)` tipado o bindings de structs. Reserva la captura en `String` crudo para payloads pequeños (< unos pocos KB). |

---

## ESP32-HTTP-Client vs. ArduinoJson (Resumen Honesto)

En el benchmark documentado del repositorio (**100 peticiones HTTPS GET consecutivas** a `https://jsonplaceholder.typicode.com/users` en un ESP32 real, código fuente en [`bench/`](https://github.com/PedroFnseca/esp32-http-client/tree/main/bench)):

| Métrica | Estándar (`HTTPClient + ArduinoJson`) | `ESP32-HTTP-Client` |
| :--- | :---: | :---: |
| **Asignación de heap por petición** | ~58.2 KB | **~15 bytes** |
| **Uso promedio de RAM** | 34.2% | **24.3%** |
| **Heap libre mínimo** | 114.3 KB | **128.6 KB** |
| **Tiempo promedio de ejecución** | ~750 ms | **~59 ms** |

**Cuándo elegir `ESP32-HTTP-Client`:** Cuando consumes o envías JSON por HTTP/HTTPS y conoces de antemano los campos que necesitas — especialmente en placas ESP32 con poca RAM que hacen polling frecuente.

**Cuándo elegir `ArduinoJson`:** Cuando haces parse de JSON offline (LittleFS, tarjeta SD, Serial, BLE), recorres esquemas totalmente desconocidos o dinámicos, modificas un documento JSON en memoria o construyes árboles JSON salientes muy anidados (como arrays de mensajes para chats de LLM).

Lee el desglose completo y la metodología del benchmark (incluyendo Keep-Alive y diferencias de alcance del parser) en [ESP32-HTTP-Client vs HTTPClient + ArduinoJson](esp32-httpclient-vs-arduinojson.md).

---

## Preguntas Frecuentes (FAQ)

### ¿ESP32-HTTP-Client requiere ArduinoJson?
No. La librería tiene **cero dependencias externas** e incluye su propio parser JSON en streaming (`BufferedStreamReader` + `RestRequest::parseJsonWithBindings`).

### ¿Cómo evita la librería la fragmentación del heap al leer respuestas JSON grandes?
En lugar de llamar a `http.getString()` y crear un árbol DOM en RAM, lee el stream del socket byte por byte y escribe los campos coincidentes directamente en tus variables o structs predeclarados, saltando los objetos y arrays que no necesitas.

### ¿Qué pasa si el servidor devuelve campos que mi código no vincula?
Se descartan de forma segura durante el streaming sin asignar memoria ni provocar errores.

### ¿Puedo hacer parse de respuestas JSON que usan `Transfer-Encoding: chunked`?
Sí. `BufferedStreamReader` detecta la codificación por bloques (`http.getSize() == -1`) y decodifica cada chunk sobre la marcha.

### ¿Puedo combinar ESP32-HTTP-Client con ArduinoJson?
Sí. Captura un objeto o sub-array crudo con `.getBody("key", &rawString)` y pásale `rawString` a `deserializeJson()` únicamente cuando necesites inspección dinámica del DOM.

### ¿Cómo instalo ESP32-HTTP-Client en Arduino IDE o PlatformIO?
Busca **ESP32-HTTP-Client** en el gestor de librerías de Arduino o agrega `PedroFnseca/ESP32-HTTP-Client@^1.10.0` en `lib_deps` dentro de `platformio.ini`. Sigue la [Guía de Instalación](../getting-started/installation.md).

---

## Siguientes Pasos

- [Tutorial POST JSON en ESP32: Enviar Datos de Sensores](esp32-post-json.md)
- [Tutorial HTTPS Request en ESP32: Con y Sin Certificado](esp32-https-request.md)
- [Cliente REST API en ESP32: JSON, JWT y Bearer Auth](esp32-rest-api-client.md)
- [Parse de JSON Anidado en ESP32](../examples/nested-json.md) | [Parse de Arrays JSON](../examples/array-json.md) | [Mapeo de Structs](../examples/struct-json.md) | [JSON Crudo](../examples/raw-json.md)
