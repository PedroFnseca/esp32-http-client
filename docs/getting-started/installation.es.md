---
title: "Instalar ESP32-HTTP-Client en Arduino IDE y PlatformIO"
description: "Instala la biblioteca zero-heap ESP32-HTTP-Client en minutos vía Arduino Library Manager o PlatformIO. Sin dependencias externas para ESP32 Arduino Core 2.x/3.x."
keywords: "instalar ESP32 HTTP client, PlatformIO ESP32-HTTP-Client, Arduino library manager ESP32 HTTP, guia instalacion ESP32"
tags:
  - getting-started
  - install
  - setup
---
# Instalar ESP32-HTTP-Client (Arduino IDE y PlatformIO)

## Requisitos

Antes de instalar, asegúrate de que tu entorno cumpla con los siguientes requisitos:

| Requisito | Detalles |
| :--- | :--- |
| **Placa** | ESP32 (cualquier variante: ESP32-S2, S3, C3, etc.) |
| **IDE / Core** | Arduino IDE 1.8.x/2.x o PlatformIO |
| **ESP32 Arduino Core** | v2.x o superior |
| **Dependencias** | Ninguna — no requiere bibliotecas externas |

---

## Método 1: Arduino Library Manager (Recomendado)

1. Abre el **Arduino IDE**.
2. Ve a **Sketch → Include Library → Manage Libraries...** (**Programa → Incluir Librería → Administrar Bibliotecas...**).
3. Busca `ESP32-HTTP-Client`.
4. Haz clic en **Install** (**Instalar**) en el resultado de `Pedro Fonseca`.

---

## Método 2: PlatformIO

Agrega `ESP32-HTTP-Client` a la sección `lib_deps` de tu archivo de configuración `platformio.ini`:

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
lib_deps =
    PedroFnseca/ESP32-HTTP-Client@^1.10.0
```

Alternativamente, instálala mediante la CLI de PlatformIO:

```bash
pio pkg install --library "PedroFnseca/ESP32-HTTP-Client"
```

---

## Método 3: Instalación Manual

1. Descarga el [ZIP de la última versión](https://github.com/PedroFnseca/esp32-http-client/releases/latest) desde GitHub.
2. En Arduino IDE, ve a **Sketch → Include Library → Add .ZIP Library...** (**Programa → Incluir Librería → Añadir biblioteca .ZIP...**).
3. Selecciona el archivo ZIP descargado.

Alternativamente, extráelo directamente dentro de tu carpeta `Arduino/libraries/`:

```
Arduino/
└── libraries/
    └── ESP32-HTTP-Client/
        ├── src/
        │   ├── ESP32HTTPClient.h
        │   ├── ESP32HTTPClient.cpp
        │   ├── RestRequest.h
        │   ├── RestRequest.cpp
        │   ├── RestTypes.h
        │   └── BufferedStreamReader.h
        ├── examples/
        ├── library.properties
        └── ...
```

---

## Verificar la Instalación

Después de instalar, verifica cargando uno de los ejemplos integrados:

**File → Examples → ESP32-HTTP-Client → RestCrud**

Súbelo a tu ESP32 (con tus credenciales WiFi configuradas) y abre el Monitor Serie a `115200` baudios.

---

## Siguiente Paso

→ [Guía de Inicio Rápido](quickstart.md)
