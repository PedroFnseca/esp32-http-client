---
title: "Inicialización de ESP32HTTPClient y URL Base"
description: "Aprende a inicializar ESP32HTTPClient con URL base, ajustes SSL/TLS y gestión de conexiones en C++ para Arduino IDE y PlatformIO."
keywords: "inicialización ESP32HTTPClient, configurar URL base ESP32, constructor HTTP client ESP32, conexión HTTP Arduino ESP32"
tags:
  - guide
  - init
  - setup
---
# Inicialización

## Crear el Cliente

`ESP32HTTPClient` es el punto de entrada para todas las peticiones. Crea una instancia por servidor y reutilízala: la librería mantiene viva la conexión entre llamadas de forma automática.

```cpp
#include "ESP32HTTPClient.h"

ESP32HTTPClient client("https://api.example.com");
```

### Firmas del Constructor

```cpp
// Puerto estándar (80 para HTTP, 443 para HTTPS)
ESP32HTTPClient(const char* baseUrl);

// Puerto personalizado
ESP32HTTPClient(const char* baseUrl, int port);
```

---

## Ejemplos

### HTTPS Estándar (puerto 443)

```cpp
ESP32HTTPClient client("https://api.example.com");
```

### HTTP Estándar (puerto 80)

```cpp
ESP32HTTPClient client("http://192.168.1.100");
```

### Puerto Personalizado

Útil para servidores locales, entornos de desarrollo o gateways IoT:

```cpp
ESP32HTTPClient client("http://my-local-server.local", 8080);
```

### Puerto Explícito en HTTPS

```cpp
ESP32HTTPClient client("https://timeapi.io", 443);
```

---

## Ubicación

Declara el cliente en el **ámbito global** para que persista entre iteraciones de `loop()` y se conserve la conexión Keep-Alive:

```cpp
// ✅ Correcto — el cliente vive durante toda la ejecución del programa
ESP32HTTPClient client("https://api.example.com");

void setup() { ... }
void loop() {
    // el cliente se reutiliza en cada iteración
    client.get("/data").getBody("value", &myVar);
}
```

```cpp
// ❌ Evitar — se crea un nuevo cliente (y una nueva conexión TLS) en cada iteración
void loop() {
    ESP32HTTPClient client("https://api.example.com"); // ¡nuevo handshake cada vez!
    client.get("/data").getBody("value", &myVar);
}
```

---

## Siguiente Paso

→ [Realizar Peticiones](requests.md)
