---
title: "Ejemplos Prácticos: Proyectos IoT con ESP32 HTTP Client"
description: "Ejemplos prácticos de proyectos IoT y sistemas embebidos usando ESP32HTTPClient: estaciones meteorológicas, monitores de GitHub, sensores IoT y APIs REST."
keywords: "ejemplos practicos esp32, proyectos api esp32, casos de uso http client esp32, ejemplos rest arduino, estacion meteorologica iot esp32"
tags:
  - examples
  - practical
  - iot
  - rest
  - projects
---

# Ejemplos Prácticos

Explora ejemplos prácticos que muestran cómo integrar `ESP32HTTPClient` en proyectos embebidos y dispositivos IoT.

---

## 1. Estación Meteorológica

Obtiene métricas del clima en tiempo real como temperatura, humedad relativa y velocidad del viento para una ubicación geográfica específica.

**API:** [Open-Meteo](https://open-meteo.com/) (`https://api.open-meteo.com/v1/forecast`)

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// --- Firmas para lógica específica / hardware ---
void displayWeather(float temp, int humidity, float windSpeed); // implementación específica

ESP32HTTPClient weatherClient("https://api.open-meteo.com");

void setup() {
    Serial.begin(115200);
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) { delay(500); }
}

void loop() {
    float temperature = 0.0f;
    int humidity = 0;
    float windSpeed = 0.0f;

    weatherClient.get("/v1/forecast")
        .query("latitude", "40.7128")
        .query("longitude", "-74.0060")
        .query("current", "temperature_2m,relative_humidity_2m,wind_speed_10m")
        .getBody("current.temperature_2m", &temperature)
        .getBody("current.relative_humidity_2m", &humidity)
        .getBody("current.wind_speed_10m", &windSpeed);

    if (weatherClient.isSuccess()) {
        displayWeather(temperature, humidity, windSpeed);
    } else {
        Serial.printf("Error al obtener el clima: %s (HTTP %d)\n",
                      weatherClient.getErrorMessage().c_str(), weatherClient.getStatusCode());
    }

    delay(600000); // Consultar cada 10 minutos
}
```

---

## 2. Terminal Pokémon

Busca un Pokémon por nombre o ID para obtener atributos como experiencia base, altura, peso y nombre usando parámetros de ruta fluidos.

**API:** [PokéAPI](https://pokeapi.co/) (`https://pokeapi.co/api/v2/pokemon/{name}`)

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// --- Firmas para lógica específica / hardware ---
void renderPokemonCard(const char* name, int height, int weight, int baseExp); // implementación específica
const char* getSelectedPokemonName();                                           // implementación específica

ESP32HTTPClient pokeClient("https://pokeapi.co");

void setup() {
    Serial.begin(115200);
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) { delay(500); }
}

void loop() {
    const char* targetPokemon = getSelectedPokemonName();

    char name[32] = {0};
    int height = 0;
    int weight = 0;
    int baseExp = 0;

    pokeClient.get("/api/v2/pokemon/{name}")
        .path("name", targetPokemon)
        .getBody("name", name, sizeof(name))
        .getBody("height", &height)
        .getBody("weight", &weight)
        .getBody("base_experience", &baseExp);

    if (pokeClient.isSuccess()) {
        renderPokemonCard(name, height, weight, baseExp);
    }

    delay(30000);
}
```

---

## 3. Monitor de Repositorio GitHub

Monitorea las estadísticas públicas de un repositorio en GitHub, siguiendo estrellas, cantidad de forks e issues abiertos.

**API:** [GitHub REST API](https://docs.github.com/en/rest/repos/repos#get-a-repository) (`https://api.github.com/repos/{owner}/{repo}`)

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// --- Firmas para lógica específica / hardware ---
void updateRepoStatsDisplay(int stars, int forks, int openIssues); // implementación específica

ESP32HTTPClient githubClient("https://api.github.com");

void setup() {
    Serial.begin(115200);
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) { delay(500); }

    // La API de GitHub exige una cabecera User-Agent
    githubClient.setHeader("User-Agent", "ESP32HTTPClient-Monitor");
}

void loop() {
    int stars = 0;
    int forks = 0;
    int openIssues = 0;

    githubClient.get("/repos/{owner}/{repo}")
        .path("owner", "PedroFnseca")
        .path("repo", "esp32-http-client")
        .getBody("stargazers_count", &stars)
        .getBody("forks_count", &forks)
        .getBody("open_issues_count", &openIssues);

    if (githubClient.isSuccess()) {
        updateRepoStatsDisplay(stars, forks, openIssues);
    }

    delay(300000); // Revisar cada 5 minutos
}
```

---

## 4. Verificador de Releases en GitHub

Consulta la última etiqueta de release de un repositorio en GitHub para detectar cuándo se publica una nueva versión o actualización de firmware.

**API:** [GitHub REST API](https://docs.github.com/en/rest/releases/releases#get-the-latest-release) (`https://api.github.com/repos/{owner}/{repo}/releases/latest`)

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid           = "YOUR_WIFI_SSID";
const char* password       = "YOUR_WIFI_PASSWORD";
const char* currentVersion = "v1.0.0";

// --- Firmas para lógica específica / hardware ---
void triggerOtaUpdateNotice(const char* latestVersion, const char* downloadUrl); // implementación específica

ESP32HTTPClient githubClient("https://api.github.com");

void setup() {
    Serial.begin(115200);
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) { delay(500); }

    githubClient.setHeader("User-Agent", "ESP32-OTA-Checker");
}

void loop() {
    char latestTag[32] = {0};
    char releaseName[64] = {0};

    githubClient.get("/repos/{owner}/{repo}/releases/latest")
        .path("owner", "PedroFnseca")
        .path("repo", "esp32-http-client")
        .getBody("tag_name", latestTag, sizeof(latestTag))
        .getBody("name", releaseName, sizeof(releaseName));

    if (githubClient.isSuccess()) {
        if (strcmp(latestTag, currentVersion) != 0) {
            Serial.printf("Nueva release detectada: %s (actual: %s)\n", latestTag, currentVersion);
            triggerOtaUpdateNotice(latestTag, releaseName);
        }
    }

    delay(3600000); // Revisar una vez por hora
}
```

---

## 5. Rastreador de la ISS

Rastrea en tiempo real la posición (coordenadas de latitud y longitud) de la Estación Espacial Internacional (ISS).

**API:** [Open Notify](http://open-notify.org/) (`http://api.open-notify.org/iss-now.json`)

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// --- Firmas para lógica específica / hardware ---
void plotIssOnMap(float latitude, float longitude); // implementación específica

ESP32HTTPClient issClient("http://api.open-notify.org");

void setup() {
    Serial.begin(115200);
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) { delay(500); }
}

void loop() {
    float latitude = 0.0f;
    float longitude = 0.0f;

    issClient.get("/iss-now.json")
        .getBody("iss_position.latitude", &latitude)
        .getBody("iss_position.longitude", &longitude);

    if (issClient.isSuccess()) {
        plotIssOnMap(latitude, longitude);
    }

    delay(10000); // Actualizar cada 10 segundos
}
```

---

## 6. Conversor de Divisas

Obtiene tipos de cambio actualizados y calcula conversiones respecto a monedas base (ej. EUR, USD, BRL).

**API:** [Frankfurter API](https://www.frankfurter.app/) (`https://api.frankfurter.app/latest`)

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// --- Firmas para lógica específica / hardware ---
void displayExchangeRate(const char* base, const char* target, float rate); // implementación específica

ESP32HTTPClient fxClient("https://api.frankfurter.app");

void setup() {
    Serial.begin(115200);
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) { delay(500); }
}

void loop() {
    float rateUSD = 0.0f;
    float rateBRL = 0.0f;

    fxClient.get("/latest")
        .query("from", "EUR")
        .query("to", "USD,BRL")
        .getBody("rates.USD", &rateUSD)
        .getBody("rates.BRL", &rateBRL);

    if (fxClient.isSuccess()) {
        displayExchangeRate("EUR", "USD", rateUSD);
        displayExchangeRate("EUR", "BRL", rateBRL);
    }

    delay(1800000); // Actualizar cada 30 minutos
}
```

---

## 7. Datos Curiosos Aleatorios

Consulta y muestra curiosidades aleatorias para gadgets de escritorio, tickers o pantallas inteligentes.

**API:** [Useless Facts API](https://uselessfacts.jsph.pl/) (`https://uselessfacts.jsph.pl/api/v2/facts/random`)

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// --- Firmas para lógica específica / hardware ---
void showTriviaFact(const char* factText); // implementación específica

ESP32HTTPClient factsClient("https://uselessfacts.jsph.pl");

void setup() {
    Serial.begin(115200);
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) { delay(500); }
}

void loop() {
    char fact[256] = {0};

    factsClient.get("/api/v2/facts/random")
        .query("language", "en")
        .getBody("text", fact, sizeof(fact));

    if (factsClient.isSuccess()) {
        showTriviaFact(fact);
    }

    delay(60000); // Nuevo dato curioso cada minuto
}
```

---

## 8. Visor Aleatorio de Perros

Obtiene URLs de imágenes aleatorias de perros desde una API abierta para mostrarlas o descargarlas en una pantalla e-paper o TFT.

**API:** [Dog CEO Dog API](https://dog.ceo/dog-api/) (`https://dog.ceo/api/breeds/image/random`)

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// --- Firmas para lógica específica / hardware ---
void downloadAndRenderImage(const char* imageUrl); // implementación específica

ESP32HTTPClient dogClient("https://dog.ceo");

void setup() {
    Serial.begin(115200);
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) { delay(500); }
}

void loop() {
    char imageUrl[128] = {0};
    char status[16] = {0};

    dogClient.get("/api/breeds/image/random")
        .getBody("message", imageUrl, sizeof(imageUrl))
        .getBody("status", status, sizeof(status));

    if (dogClient.isSuccess() && strcmp(status, "success") == 0) {
        downloadAndRenderImage(imageUrl);
    }

    delay(30000);
}
```

---

## 9. Imagen Astronómica de la NASA (APOD)

Obtiene los metadatos de la Imagen Astronómica del Día (APOD) de la NASA, incluyendo título, fecha, derechos de autor y URL de la imagen.

**API:** [NASA Open APIs](https://api.nasa.gov/) (`https://api.nasa.gov/planetary/apod`)

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
const char* nasaKey  = "DEMO_KEY"; // Reemplaza con tu API key de la NASA

// --- Firmas para lógica específica / hardware ---
void displayApod(const char* title, const char* date, const char* url); // implementación específica

ESP32HTTPClient nasaClient("https://api.nasa.gov");

void setup() {
    Serial.begin(115200);
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) { delay(500); }
}

void loop() {
    char title[128] = {0};
    char date[16]   = {0};
    char url[256]   = {0};

    nasaClient.get("/planetary/apod")
        .query("api_key", nasaKey)
        .getBody("title", title, sizeof(title))
        .getBody("date", date, sizeof(date))
        .getBody("url", url, sizeof(url));

    if (nasaClient.isSuccess()) {
        displayApod(title, date, url);
    }

    delay(86400000); // Consultar una vez al día
}
```

---

## 10. Búsqueda de Libros

Consulta el catálogo de Open Library para obtener información de un libro por ISBN o título (título, número de páginas, año de publicación).

**API:** [Open Library](https://openlibrary.org/developers/api) (`https://openlibrary.org/api/books`)

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// --- Firmas para lógica específica / hardware ---
void showBookDetails(const char* title, int pages, const char* publishDate); // implementación específica

ESP32HTTPClient libraryClient("https://openlibrary.org");

void setup() {
    Serial.begin(115200);
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) { delay(500); }
}

void loop() {
    char title[64] = {0};
    char pubDate[32] = {0};
    int pages = 0;

    // Consultar ISBN: 0451526538 (ej. 1984 de George Orwell)
    libraryClient.get("/api/books")
        .query("bibkeys", "ISBN:0451526538")
        .query("format", "json")
        .query("jscmd", "data")
        .getBody("ISBN:0451526538.title", title, sizeof(title))
        .getBody("ISBN:0451526538.publish_date", pubDate, sizeof(pubDate))
        .getBody("ISBN:0451526538.number_of_pages", &pages);

    if (libraryClient.isSuccess()) {
        showBookDetails(title, pages, pubDate);
    }

    delay(60000);
}
```

---

## 11. Monitor Inteligente de Plantas

Recolecta lecturas de sensores (humedad del suelo, temperatura, luz ambiental) y envía la telemetría a una plataforma IoT en la nube mediante un POST JSON.

**API:** API personalizada de telemetría IoT (`https://api.example-iot.com/v1/telemetry`)

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// --- Firmas para lógica específica / hardware ---
float readSoilMoistureSensor(); // implementación específica
float readAmbientTemperature(); // implementación específica
int   readLightLevel();         // implementación específica

ESP32HTTPClient iotClient("https://api.example-iot.com");

void setup() {
    Serial.begin(115200);
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) { delay(500); }

    iotClient.bearer("DEVICE_SECRET_TOKEN");
}

void loop() {
    float moisture = readSoilMoistureSensor();
    float temp     = readAmbientTemperature();
    int light      = readLightLevel();

    bool acknowledged = false;

    iotClient.post("/v1/telemetry")
        .body("deviceId", "plant-node-01")
        .body("soilMoisture", moisture)
        .body("temperature", temp)
        .body("lightLevel", light)
        .getBody("success", &acknowledged);

    if (iotClient.isSuccess() && acknowledged) {
        Serial.println("Telemetría transmitida correctamente.");
    }

    delay(60000); // Publicar cada 60 segundos
}
```

---

## 12. Sistema de Alertas IoT

Monitorea condiciones ambientales críticas (como humo, fugas de gas o intrusión) y envía de inmediato un webhook de alerta.

**API:** Webhook / Gateway de Notificaciones (`https://api.example-alerts.com/v1/notify`)

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// --- Firmas para lógica específica / hardware ---
bool checkEmergencyCondition(); // implementación específica
void triggerLocalBuzzer();      // implementación específica

ESP32HTTPClient alertClient("https://api.example-alerts.com");

void setup() {
    Serial.begin(115200);
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) { delay(500); }
}

void loop() {
    if (checkEmergencyCondition()) {
        triggerLocalBuzzer();

        char incidentId[32] = {0};

        alertClient.setHeader("X-Priority", "High");
        alertClient.post("/v1/notify")
            .body("source", "ESP32-Security-Node")
            .body("level", "CRITICAL")
            .body("message", "High gas concentration detected!")
            .getBody("incidentId", incidentId, sizeof(incidentId));

        if (alertClient.isSuccess()) {
            Serial.printf("Alerta de emergencia registrada. Incidente: %s\n", incidentId);
        }
    }

    delay(2000); // Intervalo rápido de monitoreo
}
```

---

## 13. Ejemplo POST en API REST

Crea y envía objetos JSON estructurados a un servicio REST mediante POST, recibiendo el ID generado del recurso y sus metadatos en la respuesta.

**API:** [JSONPlaceholder](https://jsonplaceholder.typicode.com/) (`https://jsonplaceholder.typicode.com/posts`)

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// --- Firmas para lógica específica / hardware ---
void storeCreatedRecord(int newId, const char* title); // implementación específica

ESP32HTTPClient restClient("https://jsonplaceholder.typicode.com");

void setup() {
    Serial.begin(115200);
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) { delay(500); }
}

void loop() {
    int createdId = 0;
    char title[64] = "ESP32 IoT Sensor Report";

    restClient.post("/posts")
        .body("title", title)
        .body("body", "Sensor node online with battery at 98%")
        .body("userId", 42)
        .getBody("id", &createdId);

    if (restClient.isSuccess()) {
        Serial.printf("¡Recurso creado con éxito! ID: %d\n", createdId);
        storeCreatedRecord(createdId, title);
    }

    delay(60000);
}
```

---

## 14. Verificador de Estado de API Pública

Verifica periódicamente la disponibilidad y estado de salud de un servicio externo o endpoint evaluando el código de respuesta HTTP y los indicadores del payload.

**API:** API Pública de Healthcheck (`https://httpbin.org/status/200`)

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// --- Firmas para lógica específica / hardware ---
void updateStatusIndicator(bool isOnline, int statusCode); // implementación específica

ESP32HTTPClient healthClient("https://httpbin.org");

void setup() {
    Serial.begin(115200);
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) { delay(500); }

    healthClient.setTimeout(5000); // Timeout de 5s
}

void loop() {
    healthClient.get("/status/200");

    int code = healthClient.getStatusCode();
    bool online = healthClient.isSuccess() && (code == 200);

    updateStatusIndicator(online, code);

    Serial.printf("Estado del servicio: %s (HTTP %d)\n", online ? "SALUDABLE" : "CAIDO", code);

    delay(30000); // Ping cada 30s
}
```
