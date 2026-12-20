---
title: "Referencia ESP32HTTPClient: Métodos y Firmas C++"
description: "Documentación completa de la API para la clase ESP32HTTPClient: constructor, métodos HTTP, headers persistentes, autenticación, TLS y timeouts."
keywords: "clase ESP32HTTPClient, constructor ESP32HTTPClient, referencia librería HTTP ESP32 C++, métodos ESP32 HTTP client"
tags:
  - api
  - client
  - class
---
# ESP32HTTPClient

El punto de entrada principal de la librería. Crea una instancia por cada URL base de servidor y reutilízala en todas tus peticiones.

**Header:** `#include "ESP32HTTPClient.h"`

---

## Constructor

### `ESP32HTTPClient(baseUrl)`

Crea un cliente con selección automática de puerto (80 para HTTP, 443 para HTTPS).

```cpp
ESP32HTTPClient(const char* baseUrl);
```

**Parámetros:**

| Parámetro | Tipo | Descripción |
| :--- | :--- | :--- |
| `baseUrl` | `const char*` | La URL base incluyendo el protocolo (p. ej., `"https://api.example.com"`). No incluyas barra diagonal al final. |

**Ejemplo:**
```cpp
ESP32HTTPClient client("https://api.example.com");
```

---

### `ESP32HTTPClient(baseUrl, port)`

Crea un cliente apuntando a un puerto específico.

```cpp
ESP32HTTPClient(const char* baseUrl, int port);
```

**Parámetros:**

| Parámetro | Tipo | Descripción |
| :--- | :--- | :--- |
| `baseUrl` | `const char*` | La URL base incluyendo el protocolo. |
| `port` | `int` | El puerto TCP destino (p. ej., `8080`, `443`). |

**Ejemplo:**
```cpp
ESP32HTTPClient client("http://192.168.1.100", 8080);
```

---

## Métodos de Petición HTTP

Cada método devuelve un [`RestRequest`](restrequest.md) que se puede encadenar con `.query()`, `.body()` y `.getBody()`. La petición HTTP se envía cuando el objeto `RestRequest` sale de alcance o al añadir el primer `.getBody()`.

---

### `get(path)`

Envía una petición `GET` a `baseUrl + path`.

```cpp
RestRequest get(const char* path);
```

**Ejemplo:**
```cpp
client.get("/todos/1").getBody("title", title, sizeof(title));
```

---

### `post(path)`

Envía una petición `POST` a `baseUrl + path`.

```cpp
RestRequest post(const char* path);
```

**Ejemplo:**
```cpp
client.post("/users").body("name", "Pedro").body("age", 21).getBody("id", &newId);
```

---

### `put(path)`

Envía una petición `PUT` a `baseUrl + path`.

```cpp
RestRequest put(const char* path);
```

**Ejemplo:**
```cpp
client.put("/posts/1").body("title", "new title");
```

---

### `update(path)`

Alias semántico de `put()`. Envía una petición `HTTP PUT` idéntica.

```cpp
RestRequest update(const char* path);
```

**Ejemplo:**
```cpp
client.update("/lights/1").body("state", "OFF");
```

---

### `patch(path)`

Envía una petición `PATCH` a `baseUrl + path` para actualizaciones parciales.

```cpp
RestRequest patch(const char* path);
```

**Ejemplo:**
```cpp
client.patch("/config").body("timeout", 30);
```

---

### `del(path)`

Envía una petición `DELETE` a `baseUrl + path`.

```cpp
RestRequest del(const char* path);
```

**Ejemplo:**
```cpp
client.del("/users/15");
```

---

### `soap(path)`

Inicia una petición SOAP dirigida a `baseUrl + path` y devuelve un builder [`SoapRequest`](soaprequest.md).

```cpp
SoapRequest soap(const char* path = "");
```

**Ejemplo:**
```cpp
client.soap("/ws")
      .soapAction("http://example.org/GetPrice")
      .body("<m:GetPrice xmlns:m=\"http://example.org\"><m:Item>Widget</m:Item></m:GetPrice>")
      .getBody("Price", &price);
```

---

### `graphql(path)` / `graphqlPost(path)`

Inicia una petición GraphQL dirigida a `baseUrl + path` (`POST` por defecto) y devuelve un builder [`GraphQLRequest`](graphqlrequest.md).

```cpp
GraphQLRequest graphql(const char* path = "/graphql");
GraphQLRequest graphqlPost(const char* path = "/graphql");
```

**Ejemplo:**
```cpp
client.graphql("/graphql")
      .query("query { user { id name } }")
      .getData("user.name", &name);
```

---

### `graphqlGet(path)`

Inicia una query de GraphQL dirigida a `baseUrl + path` mediante HTTP GET, formateando la query y las variables como parámetros de la URL.

```cpp
GraphQLRequest graphqlGet(const char* path = "/graphql");
```

**Ejemplo:**
```cpp
client.graphqlGet("/graphql")
      .query("{ systemStatus }")
      .getData("systemStatus", &status);
```


---

### `jsonRpc(path)` / `jsonrpc(path)`

Inicia una petición JSON-RPC 2.0 dirigida a `baseUrl + path` y devuelve un builder [`JsonRpcRequest`](jsonrpcrequest.md).

```cpp
JsonRpcRequest jsonRpc(const char* path = "");
JsonRpcRequest jsonrpc(const char* path = "");
```

**Ejemplo:**
```cpp
int sum = 0;
client.jsonRpc("/rpc")
      .method("add")
      .param(15)
      .param(27)
      .id(1)
      .getResult(&sum);
```

---

## Métodos de Configuración

---

### `setHeader(name, value)`

Registra un header HTTP personalizado que se envía en **todas las peticiones posteriores**.

```cpp
void setHeader(const char* name, const char* value);
```

| Parámetro | Límite |
| :--- | :--- |
| `name` | Hasta 63 caracteres |
| `value` | Hasta 255 caracteres |

**Ejemplo:**
```cpp
client.setHeader("Authorization", "Bearer my-token");
client.setHeader("X-Device-ID",   "ESP32-001");
```

!!! note
    Los headers persisten durante toda la vida útil de la instancia del cliente. Vuelve a llamar a `setHeader()` con el mismo nombre para sobrescribirlo.

!!! tip "Leer headers de respuesta"
    `setHeader()` define los headers que se envían en la **petición**. Para leer los headers que devuelve el servidor en la **respuesta**, usa [RestRequest::getHeader](restrequest.md#extracting-response-headers).

---

### `bearer(token)`

Define el header `Authorization: Bearer <token>` que se envía en **todas las peticiones posteriores**.

```cpp
void bearer(const char* token);
```

| Parámetro | Tipo | Descripción |
| :--- | :--- | :--- |
| `token` | `const char*` | La cadena del token Bearer / JWT. |

**Ejemplo:**
```cpp
client.bearer("eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9...");
```

---

### `basic(user, password)`

Codifica las credenciales en Base64 y define el header `Authorization: Basic <base64>` que se envía en **todas las peticiones posteriores**.

```cpp
void basic(const char* user, const char* password);
```

| Parámetro | Tipo | Descripción |
| :--- | :--- | :--- |
| `user` | `const char*` | Nombre de usuario. |
| `password` | `const char*` | Contraseña. |

**Ejemplo:**
```cpp
client.basic("admin", "secret123");
```

---

### `apiKey(name, key)`

Define un header de API key (p. ej., `X-API-Key`) que se envía en **todas las peticiones posteriores**.

```cpp
void apiKey(const char* name, const char* key);
```

| Parámetro | Tipo | Descripción |
| :--- | :--- | :--- |
| `name` | `const char*` | Nombre del header (p. ej., `"X-API-Key"` o `"x-api-key"`). |
| `key` | `const char*` | Cadena de la API key. |

**Ejemplo:**
```cpp
client.apiKey("x-api-key", "my-secret-api-key");
```

---

### `cookie(name, value)`

Añade o crea un header `Cookie` en el cliente. Devuelve una referencia a `ESP32HTTPClient`, permitiéndote encadenar `.get()`, `.post()` o incluso otras llamadas a `.cookie()` directamente en el cliente.

```cpp
ESP32HTTPClient& cookie(const char* name, const char* value);
```

**Parámetros:**
*   `name`: El nombre de la cookie (p. ej., `"session_id"`).
*   `value`: El valor de la cookie (p. ej., `"abc1234"`).

**Ejemplo:**
```cpp
client.cookie("session_id", "abc1234")
      .cookie("device_id", "esp32-01")
      .get("/profile");
```

---

### `setBaseUrl(baseUrl, port)`

Cambia la URL base y el puerto destino en tiempo de ejecución para las peticiones posteriores.

```cpp
void setBaseUrl(const char* baseUrl, int port = 0);
```

**Ejemplo:**
```cpp
client.setBaseUrl("https://api.v2.example.com", 443);
```

---

### `setUrl(baseUrl)`

Alias de conveniencia para actualizar únicamente la URL base en tiempo de ejecución.

```cpp
void setUrl(const char* baseUrl);
```

---

### `setPort(port)`

Actualiza el puerto TCP destino en tiempo de ejecución.

```cpp
void setPort(int port);
```

---

### `getBaseUrl()`

Devuelve la cadena de la URL base actual.

```cpp
const char* getBaseUrl() const;
```

---

### `getPort()`

Devuelve el puerto TCP destino actual (o `0` si es el predeterminado).

```cpp
int getPort() const;
```

---

### `setFollowRedirects(follow)`

Configura si se siguen las redirecciones HTTP. Las redirecciones están deshabilitadas por defecto.

```cpp
void setFollowRedirects(followRedirects_t follow);
```

Los modos soportados son:

- `HTTPC_DISABLE_FOLLOW_REDIRECTS`: no seguir redirecciones.
- `HTTPC_STRICT_FOLLOW_REDIRECTS`: seguir redirecciones solo para peticiones `GET` y `HEAD`, usando el mismo método.
- `HTTPC_FORCE_FOLLOW_REDIRECTS`: seguir redirecciones para cualquier método HTTP, preservando el método, el body de la petición y los headers.

**Ejemplo:**
```cpp
client.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
```

---

### `setRedirectLimit(limit)`

Define el número máximo de redirecciones a seguir por petición. El valor predeterminado es `10`.

```cpp
void setRedirectLimit(uint16_t limit);
```

**Ejemplo:**
```cpp
client.setRedirectLimit(5);
```

---

### `getRedirectLimit()`

Devuelve el número máximo de redirecciones configurado.

```cpp
uint16_t getRedirectLimit() const;
```

---

### `setTimeout(timeoutMs)`

Configura el timeout de red predeterminado en milisegundos para todas las peticiones realizadas por este cliente. El valor predeterminado es `60000` ms (1 minuto).

```cpp
void setTimeout(uint16_t timeoutMs);
```

**Ejemplo:**
```cpp
client.setTimeout(10000); // 10 segundos
```

---

### `getTimeout()`

Devuelve el timeout predeterminado configurado en milisegundos.

```cpp
uint16_t getTimeout() const;
```

---

### `setMaxRetry(maxRetry)`

Configura el número máximo predeterminado de reintentos automáticos ante fallos de red. El valor predeterminado es `1` reintento.

```cpp
void setMaxRetry(int maxRetry);
```

**Ejemplo:**
```cpp
client.setMaxRetry(3); // Hasta 3 reintentos
```

---

### `getMaxRetry()`

Devuelve el número máximo predeterminado de reintentos configurado.

```cpp
int getMaxRetry() const;
```

---

### `setContentType(contentType)`

Sobrescribe el header `Content-Type` utilizado para el body de las peticiones. Por defecto es `application/json`.

```cpp
void setContentType(const char* contentType);
```

**Ejemplo:**
```cpp
client.setContentType("application/x-www-form-urlencoded");
```

---

## Configuración TLS / HTTPS

La librería ofrece soporte robusto para TLS/HTTPS basado en el stack mbedTLS subyacente del ESP32 (`NetworkClientSecure` en core 3.x, `WiFiClientSecure` en core 2.x).

> [!IMPORTANT]
> **Ciclo de vida de los punteros:** Los certificados y llaves se almacenan como **punteros**, no se copian a memoria interna. Los buffers DEBEN permanecer válidos durante toda la vida útil de la instancia `ESP32HTTPClient` (p. ej., declarados como `static const char*`, constantes globales o almacenados en PROGMEM).
>
> **Sincronización de hora con NTP:** La validación de certificados TLS verifica el periodo de validez (`notBefore` y `notAfter`). Si el reloj del sistema no está sincronizado mediante NTP (arranca en Unix epoch 0, año 1970), la validación del certificado **fallará**. Sincroniza la hora con `configTime(0, 0, "pool.ntp.org")` después de conectar el WiFi.
>
> **Impacto en memoria:** Las conexiones TLS reservan buffers de mbedTLS (~45 KB de heap) bajo demanda durante el primer handshake. Las peticiones `http://` en texto plano o los clientes sin configurar no consumen heap de TLS. Llama a `client.end()` cuando termines para cerrar el socket inmediatamente y liberar los buffers de mbedTLS.

---

### `setCACert(rootCA)`

Configura un certificado Root CA personalizado en formato PEM para validar la cadena de certificados del servidor.

```cpp
void setCACert(const char* rootCA);
```

**Parámetros:**

| Parámetro | Tipo | Descripción |
| :--- | :--- | :--- |
| `rootCA` | `const char*` | Cadena terminada en nulo con el certificado Root CA en formato PEM (`"-----BEGIN CERTIFICATE-----\n..."`). Se almacena el puntero, no se copia. |

**Ejemplo:**
```cpp
static const char* isrg_root_x1 = "-----BEGIN CERTIFICATE-----\n...\n-----END CERTIFICATE-----\n";
client.setCACert(isrg_root_x1);
```

---

### `setCACertBundle(bundle, size)`

Configura un bundle de certificados X.509 (formato `esp_crt_bundle` de ESP-IDF).

```cpp
void setCACertBundle(const uint8_t* bundle, size_t size = 0);
```

**Parámetros:**

| Parámetro | Tipo | Descripción |
| :--- | :--- | :--- |
| `bundle` | `const uint8_t*` | Puntero a los datos del bundle de certificados. |
| `size` | `size_t` | Tamaño opcional del buffer del bundle en bytes (usado en arduino-esp32 >= 3.0.4). |

---

### `setClientCert(cert, key)`

Configura el certificado de cliente y la llave privada para TLS mutuo (mTLS).

```cpp
void setClientCert(const char* cert, const char* key);
```

**Parámetros:**

| Parámetro | Tipo | Descripción |
| :--- | :--- | :--- |
| `cert` | `const char*` | Certificado del cliente en formato PEM. Se almacena por puntero. |
| `key` | `const char*` | Llave privada del cliente en formato PEM. Se almacena por puntero. |

---

### `setInsecure()`

Deshabilita explícitamente la verificación del certificado y del hostname del servidor, y emite un log de advertencia de seguridad (`log_w`).

> [!WARNING]
> Llamar a `setInsecure()` deshabilita la autenticación TLS y expone toda la comunicación a ataques Man-in-the-Middle (MITM). Úsalo solo en desarrollo local, pruebas o entornos donde sea imposible validar el certificado. Si `requireValidatedTls(true)` está activo, las peticiones HTTPS serán rechazadas (`-12`) incluso si se llamó a `setInsecure()`.

```cpp
void setInsecure();
```

---

### `requireValidatedTls(require)`

Habilita o deshabilita el **modo TLS fail-closed**. Cuando está activo (`true`), cualquier petición `https://` realizada sin un Root CA (`setCACert`) o bundle de CA (`setCACertBundle`) configurado, o mientras `setInsecure()` esté activo, se rechaza de inmediato antes de abrir un socket y establece el código de estado `HTTPC_ERROR_TLS_NOT_VALIDATED` (`-12`).

También puede habilitarse globalmente en tiempo de compilación mediante `-DESP32HTTPCLIENT_REQUIRE_VALIDATED_TLS=1`.

```cpp
void requireValidatedTls(bool require = true);
```

**Parámetros:**

| Parámetro | Tipo | Descripción |
| :--- | :--- | :--- |
| `require` | `bool` | `true` (por defecto) para exigir TLS validado en todas las peticiones `https://`; `false` para permitir fallback con un log de advertencia. |

**Ejemplo:**
```cpp
client.requireValidatedTls(true);
client.setCACert(root_ca_pem);
```

---

### `isValidatedTlsRequired()`

Devuelve `true` si el modo de validación TLS fail-closed está habilitado en esta instancia del cliente.

```cpp
bool isValidatedTlsRequired() const;
```

---

### `hasValidatedTlsConfig()`

Devuelve `true` si hay un Root CA (`setCACert`) o un bundle de CA (`setCACertBundle`) no vacío configurado y `setInsecure()` no está activo.

```cpp
bool hasValidatedTlsConfig() const;
```

---

### `end()`

Cierra la conexión activa y libera los recursos asociados. En conexiones TLS, esto cierra el socket seguro y libera los buffers internos de mbedTLS (~45 KB). El cliente sigue siendo válido y puede abrir una nueva conexión en la siguiente petición.

```cpp
void end();
```

---

### `getTlsError()`

Devuelve el código de error de mbedTLS subyacente (`int`) del último handshake TLS o intento de conexión (p. ej., valores negativos como `MBEDTLS_ERR_X509_CERT_VERIFY_FAILED`). Devuelve `0` si no ocurrió ningún error TLS.

```cpp
int getTlsError() const;
```

---

### `getTlsErrorMessage()`

Devuelve una descripción legible del último código de error de mbedTLS, formateada con su representación hexadecimal.

```cpp
String getTlsErrorMessage() const;
```

---

### `getTlsErrorHint()`

Devuelve una pista de solución de problemas accionable para el último fallo de handshake TLS (o rechazo fail-closed), inspeccionando tanto el código de error de mbedTLS como el reloj actual del sistema (`time(nullptr)`). Por ejemplo, si el reloj del sistema es anterior a 2023, recomienda sincronizar la hora vía NTP (`configTime()`). Devuelve `""` si no aplica ninguna pista.

```cpp
String getTlsErrorHint() const;
```

**Ejemplo:**
```cpp
if (client.hasError() && client.getTlsError() != 0) {
    Serial.printf("Sugerencia TLS: %s\n", client.getTlsErrorHint().c_str());
}
```

---

### `tlsErrorToHint(tlsError, currentEpoch)`

Helper estático que mapea un código de error de mbedTLS (y un timestamp Unix opcional `currentEpoch`; pasa `-1` para consultar `time(nullptr)` automáticamente) a una cadena con una sugerencia de diagnóstico.

```cpp
static String tlsErrorToHint(int tlsError, long currentEpoch = -1);
```

## Inspección de Respuesta y Errores

---

### `getStatusCode()`

Devuelve el código de estado HTTP de la **última petición completada**.

```cpp
int getStatusCode() const;
```

**Valores de retorno:**

| Valor | Significado |
| :--- | :--- |
| `> 0` | Código de estado HTTP estándar (200, 201, 404, 500…) |
| `< 0` | Error a nivel de red (sin conexión, timeout, etc.) |
| `0` | Aún no se ha realizado ninguna petición |

---

### `isSuccess()`

Devuelve `true` si la última petición finalizó con un código de estado HTTP 2xx (`200 <= code < 300`).

```cpp
bool isSuccess() const;
```

**Ejemplo:**
```cpp
client.get("/data").getBody("val", &val);
if (client.isSuccess()) {
    Serial.println("¡Petición exitosa!");
}
```

---

### `hasError()`

Devuelve `true` si la última petición falló por un error de red (`code < 0`) o por un error HTTP de cliente/servidor (`code >= 400`).

```cpp
bool hasError() const;
```

**Ejemplo:**
```cpp
client.get("/data").getBody("val", &val);
if (client.hasError()) {
    Serial.printf("Error (%d): %s\n", client.getStatusCode(), client.getErrorMessage().c_str());
}
```

---

### `getErrorMessage()`

Devuelve una descripción legible del último código de estado o error. Cuando una petición HTTPS falla con un código de estado negativo, `getErrorMessage()` añade automáticamente el mensaje de error de mbedTLS, el código hexadecimal y la sugerencia de diagnóstico (`getTlsErrorHint()`).

```cpp
String getErrorMessage() const;
```

---

### `errorToString(code)`

Helper estático que convierte cualquier código de estado HTTP o código de error negativo del cliente en una cadena descriptiva.

```cpp
static String errorToString(int code);
```

---

## Serialización y Deserialización de Structs

Métodos utilitarios estáticos para convertir structs C++ mapeados hacia y desde cadenas JSON.

---

### `toJson(struct)`

Serializa un struct mapeado con `REST_JSON_MAP` en una cadena JSON.

```cpp
template <typename T>
static String toJson(const T& obj);
```

**Ejemplo:**
```cpp
User user = {15, "Pedro", 9.5f, true};
String json = ESP32HTTPClient::toJson(user);
```

---

### `fromJson(json, struct)`

Deserializa una cadena JSON en un struct destino mapeado con `REST_JSON_MAP`.

```cpp
template <typename T>
static void fromJson(const String& json, T* target);
template <typename T>
static void fromJson(const char* json, T* target);
```

**Ejemplo:**
```cpp
User user;
ESP32HTTPClient::fromJson("{\"id\":15,\"name\":\"Pedro\"}", &user);
```

---

## Callbacks

Puedes registrar callbacks globales en la instancia del cliente que se ejecutan cada vez que se completa cualquier petición.

---

### `onSuccess(callback)`

Registra un callback que se ejecuta cuando cualquier petición termina con un código de estado HTTP 2xx (`200 <= code < 300`).

```cpp
void onSuccess(HttpResponseCallback cb);
```

**Ejemplo:**
```cpp
client.onSuccess([](int code) {
    Serial.printf("Petición del cliente exitosa con estado %d\n", code);
});
```

---

### `onError(callback)`

Registra un callback que se ejecuta cuando cualquier petición falla con un error (`code < 200 || code >= 400`).

```cpp
void onError(HttpErrorCallback cb);
void onError(HttpResponseCallback cb);
```

**Ejemplo:**
```cpp
client.onError([](int code, const char* message) {
    Serial.printf("Petición del cliente fallida (%d): %s\n", code, message);
});
```

---

### `onResponse(cb)`

Registra un callback global que se invoca después de finalizar cualquier petición, proporcionando el código de estado HTTP.

```cpp
void onResponse(HttpResponseCallback cb);
```

**Ejemplo:**
```cpp
client.onResponse([](int code) {
    Serial.printf("Petición completada con estado: %d\n", code);
});
```

---

### `onObservability(cb)`

Registra un callback global que se invoca al finalizar cada petición, proporcionando métricas de rendimiento (tiempos, tamaños de payload, uso de heap).

```cpp
void onObservability(ObservabilityCallback cb);
```

**Definición del Struct (`ObservabilityMetrics`):**
```cpp
struct ObservabilityMetrics {
    unsigned long totalTimeMs;
    unsigned long ttfbMs;
    size_t txBytes;
    size_t rxBytes;
    int retries;
    uint32_t freeHeapBefore;
    uint32_t freeHeapAfter;
};
```

**Ejemplo:**
```cpp
client.onObservability([](const ObservabilityMetrics& m) {
    Serial.printf("TTFB: %lu ms | TX: %d | RX: %d\n", m.ttfbMs, m.txBytes, m.rxBytes);
});
```

---

## Gestión de Conexiones

---

### `end()`

Cierra la conexión TCP/TLS Keep-Alive persistente y libera sus buffers de memoria.

```cpp
void end();
```

Llama a este método después de una ráfaga de peticiones para recuperar ~45 KB de memoria TLS durante un periodo largo de inactividad. La siguiente petición restablecerá la conexión automáticamente.

**Ejemplo:**
```cpp
client.get("/data1").getBody("v", &v1);
client.get("/data2").getBody("v", &v2);

client.end(); // liberar memoria TLS
delay(60000);

client.get("/data3").getBody("v", &v3); // se reconecta automáticamente
```

---

## Códigos de Error y Códigos de Estado HTTP

| Código | Significado | Categoría |
| :--- | :--- | :--- |
| `-1` | Connection Refused | Error del cliente |
| `-2` | Send Header Failed | Error del cliente |
| `-3` | Send Payload Failed | Error del cliente |
| `-4` | Not Connected | Error del cliente |
| `-5` | Connection Lost | Error del cliente |
| `-6` | No Stream | Error del cliente |
| `-7` | No HTTP Server | Error del cliente |
| `-8` | Too Less RAM | Error del cliente |
| `-9` | Encoding Error | Error del cliente |
| `-10` | Stream Write Error | Error del cliente |
| `-11` | Read Timeout | Error del cliente |
| `-12` | TLS Validation Required | Error del cliente (TLS fail-closed) |
| `200` | OK | Éxito HTTP |
| `201` | Created | Éxito HTTP |
| `202` | Accepted | Éxito HTTP |
| `204` | No Content | Éxito HTTP |
| `400` | Bad Request | Error de cliente HTTP |
| `401` | Unauthorized | Error de cliente HTTP |
| `403` | Forbidden | Error de cliente HTTP |
| `404` | Not Found | Error de cliente HTTP |
| `405` | Method Not Allowed | Error de cliente HTTP |
| `408` | Request Timeout | Error de cliente HTTP |
| `409` | Conflict | Error de cliente HTTP |
| `429` | Too Many Requests | Error de cliente HTTP |
| `500` | Internal Server Error | Error de servidor HTTP |
| `501` | Not Implemented | Error de servidor HTTP |
| `502` | Bad Gateway | Error de servidor HTTP |
| `503` | Service Unavailable | Error de servidor HTTP |
| `504` | Gateway Timeout | Error de servidor HTTP |
| `0` | Not Executed | Estado interno |

### Comportamiento Genérico de Fallback

- **Códigos negativos desconocidos** → Error desconocido del cliente
- **200–299** → Éxito
- **300–399** → Redirección
- **400–499** → Error del cliente
- **500–599** → Error del servidor
- **Otros valores** → Estado HTTP desconocido

### Ejemplo

Un ejemplo breve que muestra cómo las aplicaciones pueden manejar tanto errores de transporte como errores HTTP:

```cpp
int status = client.get("/api/data").getStatusCode();

if (client.isSuccess()) {
    // Manejar respuesta exitosa
} else {
    Serial.println(client.getErrorMessage());
}
```
