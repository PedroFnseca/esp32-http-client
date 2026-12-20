---
title: "Tutorial HTTPS Request en ESP32: Con y Sin Certificado"
description: "Haz peticiones HTTPS en ESP32 con Arduino y PlatformIO usando setCACert, CA bundles, certificados de cliente mTLS o setInsecure (con sus riesgos) y diagnóstico TLS."
keywords: "esp32 https client, esp32 https request sin certificado, esp32 https request con certificado, esp32 https platformio, esp32 setCACert, esp32 setInsecure, esp32 mtls"
tags:
  - guide
  - https
  - tls
  - security
---

# Tutorial HTTPS Request en ESP32: Con y Sin Certificado

[:material-download: Instalar ESP32-HTTP-Client](../getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: Repositorio en GitHub](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

Hacer una **petición HTTPS confiable en ESP32** requiere tres pasos: elegir un modo de confianza de certificados (`setCACert`, `setCACertBundle` o `setInsecure`), sincronizar el reloj del sistema vía NTP antes de validar certificados y liberar los buffers de TLS con `client.end()` cuando no estés usando la conexión.

`ESP32-HTTP-Client` soporta automáticamente tanto `arduino-esp32` 2.x (`WiFiClientSecure`) como 3.x (`NetworkClientSecure`), sin dependencias adicionales en Arduino IDE ni PlatformIO.

---

## ¿Qué Modo HTTPS Deberías Usar?

| Modo | Método | Costo de Flash / Heap | Ideal Para | ¿Seguro para Producción? |
| :--- | :--- | :--- | :--- | :---: |
| **Root CA (recomendado)** | `client.setCACert(pem)` | ~1.5–2 KB Flash, ~45 KB heap activo | Backend fijo, API en la nube o proveedor único | **Sí** |
| **CA Bundle** | `client.setCACertBundle(buf, size)` | ~25–65 KB Flash, ~45 KB heap activo | Múltiples dominios, CDNs o webhooks configurables | **Sí** |
| **Mutual TLS (mTLS)** | `client.setClientCert(cert, key)` + Root CA | ~3–5 KB Flash, ~45 KB heap activo | Servidores que exigen certificado de identidad del cliente | **Sí** |
| **Inseguro (solo dev)** | `client.setInsecure()` | Flash mínimo, ~45 KB heap activo | Pruebas locales con certificados autofirmados | **No (riesgo MITM)** |

---

## 1. Petición HTTPS Validada con Root CA (`setCACert`)

Combina siempre `setCACert()` con sincronización horaria por NTP (`configTime`) y `requireValidatedTls(true)` para que las conexiones no validadas fallen de forma segura (*fail-closed*) en lugar de omitir la verificación en silencio.

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// Reemplaza con el Root CA PEM de tu servidor destino.
// Extráelo con:
//   openssl s_client -showcerts -servername jsonplaceholder.typicode.com \
//     -connect jsonplaceholder.typicode.com:443 </dev/null
// IMPORTANTE: Los certificados se guardan por puntero; mantenlo como static/const/PROGMEM.
static const char* ROOT_CA_PEM =
  "-----BEGIN CERTIFICATE-----\n"
  "MIIFazCCA1OgAwIBAgIRAIIQz7urnIjMvluidIT5FsAwDQYJKoZIhvcNAQELBQAw\n"
  "TzELMAkGA1UEBhMCVVMxKTAnBgNVBAoTIEludGVybmV0IFNlY3VyaXR5IFJlc2Vh\n"
  "... (pega aquí el Root CA PEM completo) ...\n"
  "-----END CERTIFICATE-----\n";

ESP32HTTPClient client("https://jsonplaceholder.typicode.com");

void syncNtpTime() {
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  Serial.print("Sincronizando NTP");
  while (time(nullptr) < 1672531200) { // 2023-01-01 UTC
    delay(500);
    Serial.print(".");
  }
  Serial.println(" listo!");
}

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  syncNtpTime();

  client.setCACert(ROOT_CA_PEM);
  client.requireValidatedTls(true); // Falla de forma segura con -12 si falta la CA
}

void loop() {
  int id = 0;
  char title[64] = {0};

  client.get("/todos/1")
        .getBody("id", &id)
        .getBody("title", title, sizeof(title));

  if (client.isSuccess()) {
    Serial.printf("HTTPS OK -> Todo #%d: %s\n", id, title);
  } else {
    Serial.printf("Error (%d): %s\n",
                  client.getStatusCode(),
                  client.getErrorMessage().c_str());
    if (client.getTlsError() != 0) {
      Serial.printf("TLS -0x%04X | Pista: %s\n",
                    -client.getTlsError(),
                    client.getTlsErrorHint().c_str());
    }
  }

  // Libera ~45 KB de buffers de mbedTLS antes de dormir o pausas largas
  client.end();
  delay(30000);
}
```

**Salida Serial Esperada (con un Root CA PEM válido):**

```text
Sincronizando NTP... listo!
HTTPS OK -> Todo #1: delectus aut autem
```

### Cómo Extraer el Root CA Correcto (No el Certificado Hoja)

Ejecuta OpenSSL en tu equipo para inspeccionar la cadena de certificados del servidor:

```bash
openssl s_client -showcerts -servername api.example.com -connect api.example.com:443 </dev/null
```

**No** copies el primer certificado (*leaf* o hoja) — los certificados hoja vencen cada 60–90 días. Copia el **Root CA** (el último certificado de la cadena o la autoridad emisora, como **ISRG Root X1**, **DigiCert Global Root G2** o **Amazon Root CA 1**).

!!! warning "Tiempo de vida de punteros y rotación de Root CA"
    1. `setCACert()`, `setCACertBundle()` y `setClientCert()` guardan **punteros** sin copiar los datos al heap. Nunca pases un buffer local en el stack que salga de ámbito.
    2. Los Root CA también vencen o cambian con el tiempo (5–20 años). Incluye un mecanismo de **actualización OTA de firmware** — o carga el PEM desde LittleFS/NVS — para que tus ESP32 desplegados puedan rotar sus anclas de confianza.

---

## 2. Petición HTTPS con un CA Certificate Bundle (`setCACertBundle`)

Cuando tu firmware consulta URLs arbitrarias o APIs detrás de una CDN (como Cloudflare o AWS CloudFront) que pueden rotar entre distintos Root CA, usa `setCACertBundle(bundle, size)`.

En **PlatformIO**, incrusta el bundle binario generado por `gen_crt_bundle.py` de ESP-IDF:

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
board_build.embed_files =
    certs/x509_crt_bundle
build_flags =
    -DESP32HTTPCLIENT_REQUIRE_VALIDATED_TLS=1
```

Luego pasa los símbolos incrustados a `ESP32HTTPClient`:

```cpp
extern const uint8_t x509_crt_bundle_start[] asm("_binary_certs_x509_crt_bundle_start");
extern const uint8_t x509_crt_bundle_end[]   asm("_binary_certs_x509_crt_bundle_end");

void configureTls(ESP32HTTPClient& client) {
  size_t bundleSize = x509_crt_bundle_end - x509_crt_bundle_start;
  client.setCACertBundle(x509_crt_bundle_start, bundleSize);
  client.requireValidatedTls(true);
}
```

La librería se adapta automáticamente tanto a `setCACertBundle(bundle, size)` (core 3.x) como a `setCACertBundle(bundle)` (variantes anteriores del core).

---

## 3. Petición HTTPS Sin Certificado (`setInsecure`)

Para depuración local rápida contra un certificado autofirmado, puedes desactivar la verificación de certificado y hostname con `setInsecure()`:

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
  }

  // SOLO DESARROLLO: ¡desactiva la validación de certificado y hostname!
  client.requireValidatedTls(false);
  client.setInsecure();

  int userId = 0;
  client.get("/todos/1").getBody("userId", &userId);

  if (client.isSuccess()) {
    Serial.printf("HTTPS inseguro OK -> userId: %d\n", userId);
  } else {
    Serial.printf("Error (%d): %s\n",
                  client.getStatusCode(),
                  client.getErrorMessage().c_str());
  }

  client.end();
}

void loop() {}
```

**Salida Serial Esperada:**

```text
HTTPS inseguro OK -> userId: 1
```

!!! danger "Por qué NO debes publicar `setInsecure()` en producción"
    `setInsecure()` desactiva por completo la validación del certificado del servidor y del hostname. El tráfico sigue cifrado, **pero cualquier atacante en la red puede interceptar y alterar tus peticiones (ataque Man-in-the-Middle)**, robando tokens Bearer, API keys y datos de sensores. Siempre que se usa `setInsecure()` o TLS por defecto sin configurar, `ESP32-HTTP-Client` registra una advertencia mediante `log_w`.

### Exigir HTTPS Fail-Closed en PlatformIO

Para garantizar que nadie despliegue por accidente una llamada HTTPS sin validar, activa el modo *fail-closed* de forma global en `platformio.ini`:

```ini
build_flags =
    -DESP32HTTPCLIENT_REQUIRE_VALIDATED_TLS=1
```

Con esta bandera activa, llamar a una URL `https://` sin `setCACert()` ni `setCACertBundle()` — o después de llamar a `setInsecure()` — rechaza la conexión antes de abrir el socket y devuelve **`HTTPC_ERROR_TLS_NOT_VALIDATED` (`-12`)**.

---

## 4. Mutual TLS (mTLS) con Certificado de Cliente

Si tu backend o gateway IoT exige autenticación mutua (tanto el servidor como el dispositivo presentan certificados), llama a `setClientCert(cert, key)` junto con `setCACert(rootCA)`:

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

static const char* ROOT_CA_PEM =
  "-----BEGIN CERTIFICATE-----\n...\n-----END CERTIFICATE-----\n";
static const char* CLIENT_CERT_PEM =
  "-----BEGIN CERTIFICATE-----\n...\n-----END CERTIFICATE-----\n";
static const char* CLIENT_KEY_PEM =
  "-----BEGIN PRIVATE KEY-----\n...\n-----END PRIVATE KEY-----\n";

ESP32HTTPClient client("https://mtls.example.com");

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
  client.setClientCert(CLIENT_CERT_PEM, CLIENT_KEY_PEM);
  client.requireValidatedTls(true);

  char status[32] = {0};
  client.get("/device/status").getBody("status", status, sizeof(status));

  if (client.isSuccess()) {
    Serial.printf("mTLS OK -> %s\n", status);
  } else {
    Serial.printf("Error (%d): %s\n",
                  client.getStatusCode(),
                  client.getErrorMessage().c_str());
  }

  client.end();
}

void loop() {}
```

---

## Ciclo de Vida de Memoria TLS y Keep-Alive

- **`http://` plano:** Cero asignación de TLS — el cliente seguro interno se crea de forma diferida solo cuando se configura TLS.
- **Primer handshake `https://`:** mbedTLS asigna **~45 KB** de heap para contextos SSL y buffers de registros TX/RX.
- **Peticiones posteriores (Keep-Alive):** El cliente reutiliza la sesión TLS activa, evitando handshakes repetidos y desgaste adicional del heap.
- **Liberar RAM:** Llama a `client.end()` después de una ráfaga de peticiones o antes de entrar en *deep sleep* para liberar los ~45 KB de buffers de mbedTLS.

---

## Errores Comunes de TLS y Diagnóstico

Cuando falla una petición HTTPS, `client.getErrorMessage()` agrega automáticamente el código hexadecimal de mbedTLS y una pista práctica tomada de `client.getTlsErrorHint()` (también disponible de forma estática con `ESP32HTTPClient::tlsErrorToHint(tlsError, currentEpoch)`):

| Código mbedTLS / Cliente | Causa Raíz | Solución Práctica |
| :--- | :--- | :--- |
| **`-12`** (`HTTPC_ERROR_TLS_NOT_VALIDATED`) | El modo *fail-closed* bloqueó HTTPS sin un Root CA o bundle (o con `setInsecure()`). | Llama a `setCACert()` o `setCACertBundle()` antes de enviar peticiones HTTPS. |
| **`-0x2700`** (reloj `< 2023`) | El reloj del sistema sigue en el epoch Unix 1970 (sin sincronizar por NTP). | Llama a `configTime(0, 0, "pool.ntp.org", "time.nist.gov")` y espera hasta que `time(nullptr) >= 1672531200`. |
| **`-0x2700`** (reloj sincronizado) | Certificado vencido, Root CA incorrecto o hostname que no coincide (CN/SAN). | Verifica la cadena con `openssl s_client -showcerts`, usa el nombre de dominio (no la IP directa) y revisa la fecha de vencimiento. |
| **`-0x2180`, `-0x2200`, `-0x2300`, `-0x2500`, `-0x2600`, `-0x3D00`, `-0x3E80`** | Formato PEM/X.509/llave privada inválido o puntero colgante (*dangling pointer*). | Verifica los encabezados `-----BEGIN/END ...-----`, saltos `\n`, terminación nula y que la variable sea `static`/`const`. |
| **`-0x7F00`, `-0x2880`, `-0x4D80`, low `0x0010`** | Heap insuficiente durante el handshake TLS (~45 KB requeridos). | Llama a `client.end()` en clientes inactivos y evita buffers grandes de `String`. |
| **`-0x7780`** | Alerta fatal de TLS enviada por el servidor. | Revisa si exige mTLS (`setClientCert`), verifica Root CA/hostname o la versión TLS/cifrados soportados. |
| **`-0x7280`, `-0x7880`** | El servidor cerró la conexión durante el handshake. | Revisa el puerto, el hostname SNI (dominio en lugar de IP) o el certificado mTLS. |
| **`-0x7100`, `-0x7680`** | El servidor exige un certificado de cliente (mTLS). | Configura `client.setClientCert(cert, key)`. |
| **`-0x6800`, low `0x004C/4E/50`** | Timeout o reinicio del socket durante el handshake. | Revisa la señal WiFi o el firewall y aumenta el timeout con `setTimeout()`. |
| **low `0x0042`, `0x0052`** | Falló la resolución DNS o la conexión TCP antes del handshake TLS. | Verifica el hostname, la resolución DNS y el puerto. |

---

## Siguientes Pasos

- [Tutorial JSON Parse en ESP32](esp32-json-parse.md)
- [Tutorial POST JSON en ESP32](esp32-post-json.md)
- [Cliente MCP y APIs de LLM en ESP32 (OpenAI, Ollama y APIs de IA)](../ai-integrations.md)
- [Instalar ESP32-HTTP-Client](../getting-started/installation.md)
