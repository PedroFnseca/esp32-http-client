---
title: "Consumir Servicios Web SOAP 1.1 y SOAP 1.2 en ESP32"
description: "Cómo consumir servicios web SOAP 1.1 y SOAP 1.2 sobre HTTP/HTTPS con ESP32-HTTP-Client usando respuestas XML en streaming, envelopes y bindings de tipo."
keywords: "SOAP ESP32 ejemplo, ESP32 SOAP 1.1, ESP32 SOAP 1.2, SOAPAction ESP32, servicio web XML ESP32"
tags:
  - examples
  - soap
  - xml
---
# Consumir Servicios Web SOAP

`ESP32-HTTP-Client` ofrece soporte nativo y ligero para SOAP 1.1 y SOAP 1.2 sin librerías XML pesadas de terceros. Los envelopes y namespaces se generan automáticamente, y los campos XML de la respuesta se extraen al vuelo mediante streaming.

---

## 1. Petición SOAP 1.1 Básica

En SOAP 1.1:
- `Content-Type` se establece en `text/xml; charset=utf-8`.
- El header HTTP `SOAPAction` se formatea y envía automáticamente (p. ej. `"http://example.org/Action"`).
- El payload se envuelve automáticamente en un Envelope SOAP 1.1 estándar con `<soap:Envelope>` y `<soap:Body>`.

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

ESP32HTTPClient client("https://www.dataaccess.com");

void setup() {
  Serial.begin(115200);
  // Conectar a WiFi...

  String words;
  client.soap("/webservicesserver/numberconversion.wso")
        .soapAction("http://www.dataaccess.com/webservicesserver/NumberToWords")
        .body("<m:NumberToWords xmlns:m=\"http://www.dataaccess.com/webservicesserver/\"><m:ubiNum>42</m:ubiNum></m:GetStockPrice>")
        .getBody("NumberToWordsResult", &words);

  if (client.isSuccess()) {
    Serial.printf("Resultado: %s\n", words.c_str());
  }
}

void loop() {}
```

---

## 2. Petición SOAP 1.2

En SOAP 1.2:
- `Content-Type` se establece en `application/soap+xml; charset=utf-8; action="actionUri"`.
- No se envía un header HTTP `SOAPAction` separado (la acción va incrustada en `Content-Type` según la especificación SOAP 1.2).
- El Envelope utiliza el namespace `http://www.w3.org/2003/05/soap-envelope` con `<soap12:Envelope>`.

Para usar SOAP 1.2, especifica `.version(SOAP_1_2)` o llama a `client.setSoapVersion(SOAP_1_2)`.

```cpp
ESP32HTTPClient client("https://api.example.com");

float temperature = 0.0f;
int status = 0;

client.soap("/weather/soap12")
      .version(SOAP_1_2)
      .action("http://example.com/GetWeather")
      .body("<m:GetWeather xmlns:m=\"http://example.com/\"><m:City>London</m:City></m:GetWeather>")
      .getBody("Temperature", &temperature)
      .getBody("Status", &status);

if (client.isSuccess()) {
  Serial.printf("Temperatura: %.1f C, Estado: %d\n", temperature, status);
}
```

---

## 3. Agregar Headers XML SOAP

Si tu servicio requiere headers SOAP (como tokens de seguridad, IDs de transacción o información de enrutamiento):

```cpp
client.soap("/ws")
      .headerXml("<wsse:Security xmlns:wsse=\"...\"><wsse:UsernameToken>...</wsse:UsernameToken></wsse:Security>")
      .body("<m:DoOperation/>");
```

---

## 4. Parámetros de Ruta y Consulta

Puedes usar las mismas funciones de interpolación de URL que en `RestRequest`:

```cpp
client.soap("/services/{serviceId}/endpoint")
      .path("serviceId", 101)
      .query("tenant", "acme")
      .body("<m:FetchData/>")
      .getBody("Result", &result);
```
