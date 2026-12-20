---
title: "Referencia SoapRequest: Builder SOAP 1.1 y 1.2 ESP32"
description: "Referencia de la API de SoapRequest: encadenamiento para SOAPAction, envelopes, body XML, binding de campos, detección de SOAP Fault y callbacks."
keywords: "clase SoapRequest ESP32, cliente SOAP ESP32, SOAP 1.1, SOAP 1.2, SOAP Fault, streaming XML ESP32"
tags:
  - api
  - soap
  - xml
  - request
  - class
---
# SoapRequest

El builder fluido de peticiones devuelto por `.soap(path)` en [`ESP32HTTPClient`](esp32httpclient.md). Todos los métodos del builder devuelven `SoapRequest&`, lo que permite un encadenamiento fluido.

**La petición SOAP se envía automáticamente** cuando el objeto `SoapRequest` sale de alcance (al final de la sentencia) o al llamar explícitamente a `.execute()`.

!!! note "Semántica de copia"
    `SoapRequest` es **solo de movimiento (move-only)** — no se puede copiar. Está diseñado para usarse en una sola expresión encadenada.

---

## Versiones de SOAP

`ESP32HTTPClient` soporta tanto **SOAP 1.1** como **SOAP 1.2**. Por defecto, las peticiones usan SOAP 1.1 a menos que se configure lo contrario.

```cpp
// Versión explícita por petición:
client.soap("/ws").version(SOAP_1_1);
client.soap("/ws").version(SOAP_1_2);

// O definir el valor por defecto en la instancia del cliente:
client.setSoapVersion(SOAP_1_2);
```

| Versión SOAP | Content-Type | Mecanismo de Acción | Elementos de Fault |
| :--- | :--- | :--- | :--- |
| **SOAP 1.1** | `text/xml; charset=utf-8` | Header `SOAPAction: "actionUri"` | `<faultcode>`, `<faultstring>`, `<faultactor>`, `<detail>` |
| **SOAP 1.2** | `application/soap+xml; charset=utf-8; action="actionUri"` | Parámetro en el header `Content-Type` | `<Code><Value>`, `<Reason><Text>`, `<Node>`, `<Role>`, `<Detail>` |

---

## Construcción de la Petición

### `version(soapVersion)` / `setVersion(soapVersion)`

Define la versión del protocolo SOAP (`SOAP_1_1` o `SOAP_1_2`) para esta petición. Encadenable.

```cpp
SoapRequest& version(SoapVersion version);
SoapRequest& setVersion(SoapVersion version);
```

**Ejemplo:**
```cpp
client.soap("/service").version(SOAP_1_2);
```

---

### `soapAction(action)` / `action(action)`

Establece la URI de la acción SOAP. Encadenable.
- Para SOAP 1.1, envía el header HTTP `SOAPAction: "actionUri"`.
- Para SOAP 1.2, añade `; action="actionUri"` al header `Content-Type`.

```cpp
SoapRequest& soapAction(const char* action);
SoapRequest& action(const char* action);
```

**Ejemplo:**
```cpp
client.soap("/ws").soapAction("http://example.org/GetPrice");
```

---

### `body(xmlPayload)`

Establece el payload XML interno que se coloca automáticamente dentro de `<soap:Body>` (o `<soap12:Body>`) del envelope SOAP generado. Encadenable.

```cpp
SoapRequest& body(const char* xmlPayload);
SoapRequest& body(const String& xmlPayload);
```

**Ejemplo:**
```cpp
client.soap("/ws")
      .soapAction("http://example.org/GetPrice")
      .body("<m:GetPrice xmlns:m=\"http://example.org\"><m:Item>ESP32</m:Item></m:GetPrice>");
```

---

### `headerXml(headerXml)`

Establece XML personalizado opcional que se coloca dentro de la sección `<soap:Header>` (o `<soap12:Header>`) del envelope. Encadenable.

```cpp
SoapRequest& headerXml(const char* headerXml);
SoapRequest& headerXml(const String& headerXml);
```

**Ejemplo:**
```cpp
client.soap("/ws")
      .headerXml("<AuthHeader><ApiKey>secret</ApiKey></AuthHeader>")
      .body("<m:GetData/>");
```

---

### `rawEnvelope(envelopeXml)`

Anula por completo la generación automática del envelope y envía una cadena XML de envelope personalizada. Encadenable.

```cpp
SoapRequest& rawEnvelope(const char* envelopeXml);
SoapRequest& rawEnvelope(const String& envelopeXml);
```

---

### `path(key, value)` y `query(key, value)`

Reemplaza placeholders en la ruta de la URL y añade query parameters, igual que en `RestRequest`. Encadenable.

```cpp
template <typename T> SoapRequest& path(const char* key, const T& value);
template <typename T> SoapRequest& query(const char* key, const T& value);
```

---

### `timeout(timeoutMs)`

Establece un timeout de red por petición en milisegundos. Encadenable.

```cpp
SoapRequest& timeout(uint16_t timeoutMs);
```

---

### `retry(maxRetry)` / `maxRetry(maxRetry)`

Define el número máximo de reintentos automáticos ante fallos de red para esta petición específica. Encadenable.

```cpp
SoapRequest& retry(int maxRetry);
SoapRequest& maxRetry(int maxRetry);
```

---

## Callbacks

### `onSuccess(callback)`

Se ejecuta si el código de estado HTTP de la respuesta es 2xx y no se detectó ningún SOAP Fault. Encadenable.

```cpp
SoapRequest& onSuccess(HttpResponseCallback cb);
```

---

### `onError(callback)`

Se ejecuta si la petición recibe un código de estado HTTP de error o un SOAP Fault. Encadenable.

```cpp
SoapRequest& onError(HttpErrorCallback cb);
SoapRequest& onError(HttpResponseCallback cb);
```

---

### `onResponse(callback)`

Se ejecuta cuando se completa la respuesta HTTP, sin importar el código de estado. Encadenable.

```cpp
SoapRequest& onResponse(HttpResponseCallback cb);
```

---

### `onFault(callback)`

Se ejecuta específicamente cuando se detecta un SOAP Fault (`<Fault>`) en la respuesta XML. Encadenable.

```cpp
SoapRequest& onFault(SoapFaultCallback cb);
```

**Ejemplo:**
```cpp
client.soap("/ws")
      .body("<m:DoAction/>")
      .onFault([](const SoapFault& fault) {
          Serial.printf("Fault [%s]: %s\n", fault.faultCode.c_str(), fault.faultString.c_str());
          Serial.printf("Detalle: %s\n", fault.detail.c_str());
      });
```

---

## Extracción de la Respuesta

### `getBody(xmlPath, target)`

Extrae el texto o valor primitivo de un elemento XML desde el stream de respuesta. Hace coincidir los nombres de elemento por nombre local de etiqueta o por ruta jerárquica separada por puntos. Encadenable.

```cpp
SoapRequest& getBody(const char* xmlPath, int* target);
SoapRequest& getBody(const char* xmlPath, long* target);
SoapRequest& getBody(const char* xmlPath, float* target);
SoapRequest& getBody(const char* xmlPath, double* target);
SoapRequest& getBody(const char* xmlPath, bool* target);
SoapRequest& getBody(const char* xmlPath, char* target, size_t maxLength);
template <size_t N> SoapRequest& getBody(const char* xmlPath, char (&target)[N]);
SoapRequest& getBody(const char* xmlPath, String* target);
```

**Tipos de destino soportados:**

| Tipo de destino | Descripción |
| :--- | :--- |
| `int*` | Valor entero parseado |
| `long*` | Valor entero largo parseado |
| `float*` | Valor de punto flotante parseado |
| `double*` | Valor de doble precisión parseado |
| `bool*` | Booleano parseado (`true` / `1`) |
| `char*`, `char[N]` | Cadena copiada al buffer con terminación nula |
| `String*` | Texto completo o contenido CDATA |

**Ejemplos de coincidencia de rutas:**
- `"Price"`: coincide con cualquier elemento hoja cuyo nombre local sea `<Price>` o `<m:Price>`.
- `"GetPriceResponse.Price"`: coincide con `<Price>` dentro de `<GetPriceResponse>`.
- `"Body.GetPriceResponse.Price"`: coincide con la ruta jerárquica completa dentro de Body.

---

### `getFault(faultTarget)`

Enlaza un struct `SoapFault` para capturar los campos extraídos del fault (`faultCode`, `faultString`, `faultActor`, `detail`, `matched`).

```cpp
SoapRequest& getFault(SoapFault* target);
```

**Ejemplo:**
```cpp
SoapFault fault;
client.soap("/ws").body("<Request/>").getFault(&fault);

if (fault.matched) {
    Serial.printf("SOAP Fault: %s\n", fault.faultString.c_str());
}
```

---

### `getRawResponse(rawXmlTarget)`

Captura la cadena de respuesta XML completa sin parsear en un `String` de Arduino.

```cpp
SoapRequest& getRawResponse(String* target);
```

---

### `getHeader(name, target)`

Extrae headers HTTP de la respuesta (búsqueda insensible a mayúsculas/minúsculas).

```cpp
SoapRequest& getHeader(const char* name, String* target);
SoapRequest& getHeader(const char* name, char* target, size_t maxLength);
template <size_t N> SoapRequest& getHeader(const char* name, char (&target)[N]);
SoapRequest& getHeader(const char* name, int* target);
SoapRequest& getHeader(const char* name, long* target);
SoapRequest& getHeader(const char* name, float* target);
SoapRequest& getHeader(const char* name, double* target);
SoapRequest& getHeader(const char* name, bool* target);
```
