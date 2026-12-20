---
title: "ESP32 HTTP Client: Auth, Callbacks, Retries, Structs y TLS"
description: "Configura Bearer JWT, Basic Auth, API keys, Keep-Alive, timeouts, retries, callbacks, mapeo de structs a JSON y TLS/HTTPS validado en ESP32."
keywords: "autenticación HTTP ESP32, Bearer token ESP32, headers HTTP ESP32, Keep-Alive ESP32, callbacks peticiones ESP32"
tags:
  - guide
  - advanced
---
# Autenticación, Callbacks, Retries, Mapeo de Structs y TLS

!!! tip "¿Buscas tutoriales paso a paso?"
    Profundiza en [Cliente API REST y Auth JWT en ESP32](../guides/esp32-rest-api-client.md), [Tutorial de Peticiones HTTPS en ESP32](../guides/esp32-https-request.md) y [Solucionar Errores de Timeout y Callback](../guides/esp32-http-timeout-callback-errors.md).

## Helpers de Autenticación

`ESP32HTTPClient` ofrece métodos helper dedicados para los esquemas de autenticación más comunes. Al igual que `setHeader()`, estos helpers configuran headers persistentes que se envían en **todas las peticiones posteriores**.

### Bearer Token (JWT / OAuth)

```cpp
client.bearer("eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9...");
client.get("/api/profile").getBody("username", username, sizeof(username));
```

### HTTP Basic Auth

Pasa tu usuario y contraseña; la librería formatea y codifica automáticamente las credenciales en Base64:

```cpp
client.basic("admin", "secret123");
client.get("/admin/metrics").getBody("uptime", &uptime);
```

### API Key

Pasa el nombre del header y tu clave API:

```cpp
client.apiKey("x-api-key", "my-secret-api-key");
client.get("/v1/sensors").getBody("temperature", &temp);
```

---

## Headers HTTP Personalizados

Usa `setHeader()` para registrar cualquier header persistente arbitrario que se enviará en **todas las peticiones posteriores** de esa instancia del cliente:

```cpp
// Headers personalizados
client.setHeader("X-Device-ID", "ESP32-001");
client.setHeader("X-Custom-Header", "custom-value");

// Los headers personalizados se envían en todas las peticiones posteriores
client.get("/protected/resource").getBody("data", &myVar);
```

!!! note "Persistencia de headers"
    Los headers registrados con `setHeader()`, `bearer()`, `basic()` o `apiKey()` persisten durante todo el ciclo de vida del objeto cliente. Se envían en cada petición. Para cambiar un header, vuelve a llamar al método con el nuevo valor.

!!! tip "Leer headers de respuesta"
    `setHeader()` define los headers que se envían en la petición. Para leer o recopilar headers devueltos por el servidor en la respuesta (como `token`, `Content-Length`, `Date`, etc.), usa el método `.getHeader()` de `RestRequest`. Consulta cómo obtenerlos en la guía [Leer Headers de Respuesta](responses.md#reading-response-headers-with-getheader) o en la referencia de API [RestRequest::getHeader](../api/restrequest.md#extracting-response-headers).

---

## Content-Type Personalizado

Por defecto, el header `Content-Type` se establece en `application/json` para todas las peticiones con cuerpo (`body`). Sobrescríbelo con `setContentType()`:

```cpp
client.setContentType("application/x-www-form-urlencoded");
client.post("/form").body("field", "value");
```

---

## Gestión de Conexiones Keep-Alive

Por defecto, `ESP32HTTPClient` habilita HTTP **Keep-Alive**, reutilizando la conexión TCP/TLS subyacente entre peticiones. Esta es la razón principal por la que la librería es **~12x más rápida** que el enfoque estándar, ya que los costosos handshakes TLS ocurren solo una vez.

### Cuándo llamar a `end()`

Después de una ráfaga de peticiones, si tu sketch entra en un periodo largo de inactividad o quieres liberar los buffers de memoria TLS (~45 KB para una conexión activa), llama a `end()`:

```cpp
// Realizar varias peticiones
client.get("/data1").getBody("val", &v1);
client.get("/data2").getBody("val", &v2);
client.get("/data3").getBody("val", &v3);

// Listo por ahora — liberar la memoria TLS
client.end();

delay(60000); // esperar 60 segundos

// La siguiente petición restablecerá la conexión automáticamente
client.get("/data4").getBody("val", &v4);
```

!!! tip "No necesitas llamar a `end()` entre peticiones"
    Keep-Alive es automático. Llama a `end()` solo cuando quieras liberar explícitamente la memoria de conexión tras un periodo de inactividad.

---

## Cambiar la URL del Servidor en Tiempo de Ejecución

Puedes cambiar la URL o el puerto del host destino sobre la marcha sin recrear la instancia de `ESP32HTTPClient`:

```cpp
ESP32HTTPClient client("https://api.v1.example.com");

// Cambiar al endpoint v2 o a un servidor de staging local
client.setBaseUrl("https://api.v2.example.com", 443);

// O cambiar el puerto de forma independiente
client.setUrl("http://192.168.1.100");
client.setPort(8080);
```

---

## Configuración de Timeout

Por defecto, el cliente usa un `timeout` de **60000 ms** (1 minuto / 60 segundos). Puedes configurar el valor global por defecto o sobrescribirlo en peticiones individuales:

### Timeout Global

```cpp
// Establecer timeout por defecto en 10 segundos para todas las futuras peticiones
client.setTimeout(10000);
```

### Timeout por Petición

```cpp
// Ping rápido con timeout de 1.5 s
client.get("/quick-ping")
      .timeout(1500)
      .getBody("ok", &isOk);
```

---

## Retries y Recuperación de Red

`ESP32HTTPClient` gestiona automáticamente caídas de red y conexiones Keep-Alive obsoletas reintentando las peticiones fallidas hasta un límite configurado. El valor por defecto es `1` reintento.

### Máximo de Retries Global

```cpp
// Permitir hasta 3 reintentos ante fallos de conexión
client.setMaxRetry(3);
```

### Retry por Petición

```cpp
// Deshabilitar reintentos para una operación no idempotente
client.post("/payment/charge")
      .retry(0)
      .body("amount", 100);
```

---

## Callbacks (`onSuccess`, `onError`, `onResponse`)

Los `callback`s te permiten adjuntar manejadores limpios a tus peticiones o a nivel de cliente.

### Callbacks por Petición

```cpp
client.get("/sensors/temp")
      .onSuccess([](int code) {
          Serial.printf("Éxito: HTTP %d\n", code);
      })
      .onError([](int code, const char* message) {
          Serial.printf("Petición fallida (%d): %s\n", code, message);
      })
      .onResponse([](int code) {
          Serial.printf("Completada con código %d\n", code);
      })
      .getBody("temperature", &temp);
```

### Callbacks a Nivel de Cliente

Los callbacks a nivel de cliente se ejecutan en cada petición realizada por esa instancia:

```cpp
client.onError([](int code, const char* message) {
    Serial.printf("[Manejador Global de Errores] Código %d: %s\n", code, message);
});
```

---

## Manejo e Inspección de Errores

Puedes inspeccionar el resultado de cualquier petición usando los métodos helper integrados:

```cpp
client.get("/users/1").getBody("name", name, sizeof(name));

if (client.isSuccess()) {
    Serial.println("Usuario cargado correctamente");
} else if (client.hasError()) {
    int code = client.getStatusCode();
    String errorMsg = client.getErrorMessage();
    Serial.printf("Falló con código %d: %s\n", code, errorMsg.c_str());
}
```

### Tabla de Referencia de Códigos de Error

#### Errores de Red / Cliente (`code < 0`)

| Código | Constante | Descripción |
| :--- | :--- | :--- |
| `-1` | `HTTPC_ERROR_CONNECTION_REFUSED` | El host destino rechazó la conexión. |
| `-2` | `HTTPC_ERROR_SEND_HEADER_FAILED` | Error al escribir los headers HTTP en el socket. |
| `-3` | `HTTPC_ERROR_SEND_PAYLOAD_FAILED` | Error al enviar el payload del cuerpo de la petición. |
| `-4` | `HTTPC_ERROR_NOT_CONNECTED` | No hay conexión a la red o al socket. |
| `-5` | `HTTPC_ERROR_CONNECTION_LOST` | La conexión TCP terminó inesperadamente. |
| `-6` | `HTTPC_ERROR_NO_STREAM` | No hay stream de respuesta disponible. |
| `-7` | `HTTPC_ERROR_NO_HTTP_SERVER` | El servidor no respondió con HTTP válido. |
| `-8` | `HTTPC_ERROR_TOO_LESS_RAM` | Memoria RAM libre insuficiente en el ESP32. |
| `-9` | `HTTPC_ERROR_ENCODING` | Error en la codificación de transferencia. |
| `-10` | `HTTPC_ERROR_STREAM_WRITE` | Falló la escritura en el stream. |
| `-11` | `HTTPC_ERROR_READ_TIMEOUT` | Tiempo agotado esperando datos de respuesta del servidor. |
| `-12` | `HTTPC_ERROR_TLS_NOT_VALIDATED` | Petición HTTPS rechazada por el modo fail-closed (`requireValidatedTls`) porque no hay Root CA ni CA bundle configurado. |

#### Códigos de Estado HTTP (`code > 0`)

| Código | Estado | Descripción |
| :--- | :--- | :--- |
| `200` | OK | La petición tuvo éxito normalmente. |
| `201` | Created | Recurso creado correctamente. |
| `202` | Accepted | Petición aceptada para procesamiento. |
| `204` | No Content | Éxito, el servidor devolvió una respuesta vacía. |
| `400` | Bad Request | Parámetros o payload de la petición inválidos. |
| `401` | Unauthorized | Credenciales de autenticación ausentes o inválidas. |
| `403` | Forbidden | Permisos insuficientes para acceder al recurso. |
| `404` | Not Found | La ruta del endpoint solicitado no existe. |
| `408` | Request Timeout | El servidor agotó el tiempo esperando la petición. |
| `429` | Too Many Requests | Se excedió el límite de peticiones (rate limit). |
| `500` | Internal Server Error | Error genérico del lado del servidor. |
| `502` | Bad Gateway | Respuesta inválida del servidor upstream. |
| `503` | Service Unavailable | Servidor sobrecargado o en mantenimiento. |
| `504` | Gateway Timeout | El gateway upstream agotó el tiempo de espera. |

---

## Timestamps Unix Largos

Para timestamps Unix y otros enteros grandes (mayores que `2^31 - 1`), usa un binding de tipo `long`:

```cpp
long unixTimestamp = 0;

client.get("/api/v1/time/current/unix")
      .getBody("unix_timestamp", &unixTimestamp);

Serial.printf("Tiempo Unix: %ld\n", unixTimestamp);
```

---

## Mapeo Struct <-> JSON

`ESP32-HTTP-Client` ofrece mapeo bidireccional directo entre `struct`s de C++ y payloads JSON sin asignaciones dinámicas de documentos, sobrecarga de reflexión ni dependencias externas.

### Declarar Structs Mapeables

Usa la macro `REST_JSON_MAP` dentro de tu `struct` para definir sus campos JSON:

```cpp
struct User {
    int id = 0;
    char name[32] = {0};
    float score = 0.0f;
    bool active = false;
    String email = "";

    REST_JSON_MAP(
        REST_FIELD(id),
        REST_FIELD(name),
        REST_FIELD(score),
        REST_FIELD(active),
        REST_FIELD(email)
    )
};
```

Si las claves JSON difieren de los nombres de los miembros en C++, usa `REST_FIELD_NAMED`:

```cpp
struct Profile {
    int userId = 0;
    char fullName[32] = {0};

    REST_JSON_MAP(
        REST_FIELD_NAMED("user_id", userId),
        REST_FIELD_NAMED("full_name", fullName)
    )
};
```

Para structs definidos en librerías externas o de terceros, usa `REST_JSON_MAP_EXT`:

```cpp
struct ExternalDevice {
    int deviceId;
    String status;
};

REST_JSON_MAP_EXT(ExternalDevice,
    REST_FIELD_EXT(deviceId),
    REST_FIELD_EXT(status)
)
```

### Enviar Structs en el Cuerpo de la Petición

Pasa el `struct` directamente a `.body()`:

```cpp
User user;
user.id = 15;
strncpy(user.name, "Pedro", sizeof(user.name));
user.score = 9.8f;
user.active = true;
user.email = "pedro@example.com";

// Serializado automáticamente a JSON: {"id":15,"name":"Pedro","score":9.8,"active":true,"email":"pedro@example.com"}
client.post("/users").body(user);
```

### Recibir Structs desde el Cuerpo de la Respuesta

Llena tu `struct` directamente desde el stream de la respuesta HTTP:

```cpp
User user;
// Vincula y llena el struct directamente desde la raíz JSON de la respuesta
client.get("/users/15").getBody(&user);

Serial.printf("Usuario: ID=%d, Nombre=%s, Activo=%d\n", user.id, user.name, user.active);
```

También puedes vincular objetos anidados dentro de la respuesta JSON:

```cpp
User nestedUser;
// Vincula campos a "data.user.id", "data.user.name", etc.
client.get("/profile").getBody("data.user", &nestedUser);
```

### Manejo de Campos Ausentes y Nulos

- Si a la respuesta JSON le **faltan** campos que existen en el `struct`, esos miembros conservan sus valores por defecto.
- Si el JSON contiene campos **extra** que no están en el `struct`, se ignoran de forma segura.
- Si un campo JSON tiene valor `null`, los números primitivos se reinician a `0`, los booleanos a `false`, los buffers `char` a `""` y los `String` a `""`.

### Serialización y Deserialización Independiente (`RestJson` / `toJson` / `fromJson`)

También puedes convertir structs hacia y desde cadenas JSON independientemente de peticiones HTTP:

```cpp
User user;
user.id = 42;
strncpy(user.name, "Ana", sizeof(user.name));

// Struct -> JSON String
String jsonStr = ESP32HTTPClient::toJson(user);
// O: String jsonStr = RestJson::toJson(user);

// JSON String -> Struct
User parsedUser;
ESP32HTTPClient::fromJson(jsonStr, &parsedUser);
// O: RestJson::fromJson(jsonStr, &parsedUser);
```

---

## Seguridad TLS / HTTPS y Certificados

`ESP32HTTPClient` incluye soporte integrado para conexiones HTTPS cifradas con validación de certificados X.509, autenticación por certificado de cliente (`mTLS`), bundles de certificados, modo fail-closed y diagnósticos accionables de errores `mbedTLS`.

### Cómo Obtener la Root CA Correcta (`openssl s_client`)

**No** fijes (pinning) el certificado hoja (*leaf certificate*) del servidor en tu firmware: los certificados hoja expiran cada 60 a 90 días (ej. Let's Encrypt), lo que rompería tus dispositivos en cuanto el servidor renueve su certificado. En su lugar, fija siempre la **Root CA** (el ancla de confianza en la cima de la cadena de certificados).

Ejecuta `openssl s_client` en tu computadora para inspeccionar la cadena completa de certificados presentada por el servidor destino:

```bash
openssl s_client -showcerts -servername api.example.com -connect api.example.com:443 </dev/null
```

Observa el **último certificado** en la salida (o revisa su campo `i:` / `Issuer`). Copia ese bloque PEM de Root CA (`-----BEGIN CERTIFICATE----- ... -----END CERTIFICATE-----`) o descarga el PEM de la Root CA correspondiente directamente desde el repositorio oficial de la Autoridad Certificadora (como **ISRG Root X1** para Let's Encrypt, **DigiCert Global Root G2** o **Amazon Root CA 1**).

### Cuándo Usar una Sola Root CA vs. un Bundle de Certificados

| Enfoque | API | Costo en Flash | Cuándo Usarlo |
| :--- | :--- | :--- | :--- |
| **Root CA única** | `client.setCACert(root_ca_pem)` | **~1.5 – 2 KB** por PEM | **Recomendado para dispositivos IoT de un solo backend.** Úsalo cuando tu dispositivo se comunica con un backend fijo, API en la nube o broker MQTT/HTTPS cuya PKI controlas o conoces de antemano. |
| **Bundle de Certificados** | `client.setCACertBundle(bundle, size)` | **~25 – 65 KB** | **Recomendado para múltiples dominios / URLs configurables por el usuario.** Úsalo al conectarte a webhooks arbitrarios, APIs públicas o CDNs (ej. Cloudflare, AWS CloudFront) que pueden cambiar dinámicamente entre distintas Autoridades Certificadoras (Let's Encrypt, Google Trust Services, DigiCert). |

### Expiración de Certificados y Root CA (Actualizaciones de Firmware / OTA)

- **Certificados Hoja (Leaf)**: Se renuevan con frecuencia en los servidores (60–90 días). Como el ESP32 valida la cadena contra la **Root CA**, las renovaciones rutinarias del certificado hoja **no requieren actualizar el firmware**.
- **Certificados Root CA**: Las Root CA tienen vidas útiles largas (típicamente 5–20 años), pero **eventualmente expiran**, pueden revocarse o un proveedor cloud puede migrar a una nueva jerarquía de Root CA (por ejemplo, la transición de DST Root CA X3 a ISRG Root X1, o de Baltimore CyberTrust Root a DigiCert Global Root G2).
- **Estrategia en Producción**: Nunca despliegues dispositivos con HTTPS sin un mecanismo de **actualización de firmware OTA (Over-The-Air)** —o guarda tus PEM de Root CA de confianza en una partición actualizable (como LittleFS o NVS)— para poder desplegar nuevas Root CA antes de que expiren las anteriores.

### Tiempo de Vida del Buffer (Semántica de Punteros)

Los certificados y claves privadas se almacenan por **puntero** dentro de `ESP32HTTPClient`. No se realizan copias dinámicas en el heap. Por lo tanto, asegúrate de que los buffers de tus certificados permanezcan válidos en memoria durante toda la vida del cliente:

```cpp
// Almacenado en memoria global estática o en PROGMEM
static const char* isrg_root_ca =
    "-----BEGIN CERTIFICATE-----\n"
    "MIIFazCCA1OgAwIBAgIRAIIQz7urnIjMvluidIT5FsAwDQYJKoZIhvcNAQELBQAw\n"
    "...\n"
    "-----END CERTIFICATE-----\n";

void setup() {
    client.setCACert(isrg_root_ca);
}
```

### Modo Fail-Closed (`requireValidatedTls`) y Advertencias de Seguridad

Por defecto, si se realiza una petición `https://` sin haber llamado a `setCACert()` o `setCACertBundle()`, o cuando se usa `setInsecure()`, `ESP32HTTPClient` emite un log de advertencia de ESP32 (`ESP32HTTPCLIENT_LOG_W` / `log_w`) avisando que la validación TLS no está configurada o fue omitida.

Para exigir **seguridad fail-closed** en producción (rechazar conexiones HTTPS si alguien olvida configurar una Root CA o CA bundle, o si deja `setInsecure()` habilitado por error), activa `requireValidatedTls(true)`:

```cpp
client.requireValidatedTls(true);
client.setCACert(isrg_root_ca); // Si se omite, las peticiones HTTPS fallan de inmediato con -12
```

También puedes activar el modo fail-closed globalmente en todas las instancias de `ESP32HTTPClient` en tiempo de compilación desde `platformio.ini`, sin modificar el código del sketch:

```ini
build_flags =
    -DESP32HTTPCLIENT_REQUIRE_VALIDATED_TLS=1
```

Cuando el modo fail-closed bloquea una petición HTTPS no validada, no se abre ningún socket de red y la petición devuelve inmediatamente `HTTPC_ERROR_TLS_NOT_VALIDATED` (`-12`).

### Sincronización Horaria NTP Obligatoria

Las cadenas de certificados TLS incluyen validaciones de fecha `Not Before` y `Not After`. Como el hardware del ESP32 no cuenta con un RTC con batería de respaldo, su reloj arranca en Unix epoch 0 (1 de enero de 1970). Sin sincronización horaria, el stack TLS rechazará los certificados como aún no válidos (`MBEDTLS_ERR_X509_CERT_VERIFY_FAILED`, `-0x2700`).

Sincroniza siempre la hora del sistema después de conectarte al WiFi:

```cpp
configTime(0, 0, "pool.ntp.org", "time.nist.gov");
time_t now = time(nullptr);
while (now < 1672531200) { // 1 de enero de 2023
    delay(500);
    now = time(nullptr);
}
```

### Diagnósticos Accionables de Errores TLS (`getTlsErrorHint`)

Cuando falla un handshake TLS, un error genérico `"Connection Refused"` (`-1`) rara vez basta para encontrar la causa raíz. `ESP32HTTPClient` enriquece automáticamente `client.getErrorMessage()` con el código hexadecimal subyacente de `mbedTLS` y una pista de diagnóstico accionable, además de ofrecer `client.getTlsErrorHint()` (y el método estático `ESP32HTTPClient::tlsErrorToHint(tlsError, currentEpoch)`):

| Causa Raíz | Código(s) mbedTLS | Pista de Diagnóstico Devuelta |
| :--- | :--- | :--- |
| **Reloj del sistema sin sincronizar (NTP)** | `-0x2700` (con reloj `< 2023`) | El reloj del sistema está antes de 2023 (sin sincronizar); llama a `configTime(0, 0, "pool.ntp.org")` vía NTP antes de realizar peticiones HTTPS. |
| **Root CA incorrecta / Certificado expirado / Hostname no coincide** | `-0x2700` (`X509_CERT_VERIFY_FAILED`) | Falló la verificación del certificado: verifica que la Root CA coincida con la cadena del servidor (`openssl s_client -showcerts`), que el certificado no haya expirado y que el hostname de la URL coincida con el CN/SAN. |
| **Formato PEM / DER inválido** | `-0x2180` .. `-0x3E80` | Formato de certificado o clave inválido: comprueba que el texto PEM incluya los marcadores `-----BEGIN/END CERTIFICATE-----`, saltos de línea `\n` y permanezca válido en memoria. |
| **Poca memoria Heap** | `-0x7F00`, `-0x2880`, `-0x0010` | Sin memoria heap durante el handshake TLS (~45 KB de RAM libre contigua requeridos). Llama a `client.end()` en clientes inactivos. |
| **Alerta Fatal / mTLS Requerido** | `-0x7780` (`SSL_FATAL_ALERT_MESSAGE`) | El servidor rechazó el handshake TLS (comprueba si requiere mTLS `setClientCert()`, el hostname SNI o compatibilidad de cifrados). |
| **SNI / Certificado de Servidor Ausente** | `-0x7280`, `-0x7880`, `-0x7100`, `-0x7680` | Falló la negociación del handshake o ningún certificado coincidió con el hostname solicitado (SNI). |

```cpp
client.get("/todos/1");
if (client.hasError()) {
    // Imprime error completo + código hex de mbedTLS + pista accionable
    Serial.printf("Error (%d): %s\n",
                  client.getStatusCode(), client.getErrorMessage().c_str());

    if (client.getTlsError() != 0) {
        Serial.printf("Código TLS: -0x%04X | Pista: %s\n",
                      -client.getTlsError(), client.getTlsErrorHint().c_str());
    }
}
```

### Modo Inseguro (Solo para Desarrollo)

Para desarrollo local o pruebas con certificados autofirmados, se puede omitir explícitamente la validación del certificado (salvo que `requireValidatedTls(true)` esté habilitado):

```cpp
client.setInsecure();
```

!!! warning "Riesgo de Seguridad"
    `setInsecure()` registra una advertencia y deshabilita por completo la verificación del certificado del servidor y del hostname, haciendo que las conexiones sean vulnerables a ataques Man-in-the-Middle (MITM). Nunca despliegues código con `setInsecure()` en producción.
