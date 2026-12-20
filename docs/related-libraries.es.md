---
title: "Ecosistema ESP32 y Bibliotecas Relacionadas: ESP32-MCP"
description: "Explora bibliotecas open-source de alto rendimiento y zero-heap para el ecosistema ESP32 y Arduino, incluyendo ESP32-MCP (servidor Model Context Protocol para Claude, Cursor y agentes de IA)."
keywords: "ESP32 MCP, Model Context Protocol ESP32, herramientas IA ESP32, Claude Desktop ESP32, Cursor ESP32, servidor MCP embebido, agente IA ESP32, Arduino MCP, bibliotecas ESP32 zero heap, IoT Model Context Protocol, Pedro Fonseca"
tags:
  - ecosystem
  - related-libraries
  - mcp
  - ai
  - esp32
  - arduino
---

# :material-view-grid-plus-outline: Bibliotecas Relacionadas y Ecosistema

Bienvenido al escaparate del **Ecosistema ESP32**. Nuestras bibliotecas comparten una misma filosofía de ingeniería: **bajo consumo de memoria, asignaciones zero-heap en las rutas críticas, APIs fluidas en C++ y fiabilidad de nivel de producción** para microcontroladores.

Ya sea que tu ESP32 necesite consumir APIs remotas en la nube o exponer su propio hardware físico directamente a agentes de IA autónomos, estas bibliotecas complementarias ofrecen una experiencia moderna de desarrollo embebido.

---

## :material-robot-industrial: ESP32-MCP: Servidor Model Context Protocol {: #esp32-mcp }

**ESP32-MCP** transforma tu ESP32 en un servidor **Model Context Protocol (MCP)** nativo de alto rendimiento sobre HTTP. En lugar de configurar complejos gateways puente en Python o Node.js en otra computadora, tu microcontrolador habla MCP directamente en tu red local.

Esto significa que asistentes de IA como **Claude Desktop**, **Cursor** y agentes LLM autónomos pueden descubrir, inspeccionar e invocar tus herramientas de hardware, leer sensores en vivo y controlar GPIOs sin la sobrecarga de un servidor intermedio.

### Ejemplo Simple de Uso

Así de sencillo es registrar una herramienta de hardware e iniciar el servidor MCP. Con el binding fluido de variables, nunca tendrás que escribir parsers JSON ni esquemas manuales:

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include <ESP32MCP.h>

const char* ssid     = "TU_WIFI_SSID";
const char* password = "TU_WIFI_PASSWORD";

// Inicializa el servidor con nombre y versión
MCPServer server("ESP32-Controller", "1.0.0");
static bool ledState = false;

void setup() {
    Serial.begin(115200);
    pinMode(LED_BUILTIN, OUTPUT);

    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) { delay(500); }

    // Registra una herramienta de control de hardware con binding directo de variables
    server.tool("set_led", "Enciende o apaga el LED integrado")
          .destructive()
          .param("state", &ledState, "true para ENCENDER, false para APAGAR")
          .handle([](MCPResult& r) {
              digitalWrite(LED_BUILTIN, ledState ? HIGH : LOW);
              r.text("El LED ahora está %s", ledState ? "ENCENDIDO" : "APAGADO");
          });

    // Habilita la herramienta integrada de telemetría del sistema (uptime, heap libre, RSSI)
    server.enableStatus();

    // Inicia el servidor HTTP y crea la tarea en segundo plano de FreeRTOS en Core 1
    server.begin();
}

void loop() {
    // Tu loop principal queda 100% libre para lectura de sensores y tareas en tiempo real
    delay(1000);
}
```

---

### ¿Por qué Ejecutar MCP Directamente en el ESP32?

El [Model Context Protocol (MCP)](https://modelcontextprotocol.io/) es un estándar abierto creado por Anthropic que estandariza cómo las aplicaciones de IA interactúan con herramientas externas, datos contextuales y entornos de ejecución.

Hasta ahora, conectar electrónica embebida a MCP exigía ejecutar un script puente intermedio en una PC. **ESP32-MCP elimina al intermediario por completo**:

- **Control Físico en Tiempo Real**: Brinda a los asistentes de IA mecanismos seguros y estructurados para interactuar con el mundo físico.
- **Depuración de Hardware en Lenguaje Natural**: Pide a Claude o Cursor que inspeccionen la memoria, verifiquen la calidad de la señal Wi-Fi o alternen pines de prueba durante el arranque del firmware.
- **Automatización IoT con Agentes**: Permite que sistemas multiagente consulten lecturas de sensores bajo demanda sin hacer polling continuo a tus microcontroladores.

---

### Principales Ventajas Arquitectónicas

#### 1. Cero Asignaciones en Heap en la Ruta Crítica
La estabilidad en sistemas embebidos depende de memoria determinista. ESP32-MCP contiene **cero asignaciones en heap** (`malloc`, `new`, `free`) durante la invocación y el descubrimiento de herramientas.
Todos los parsers de solicitudes y constructores de respuestas operan sobre buffers estáticos de tamaño fijo. En benchmarks de estrés de 10,000 invocaciones consecutivas de herramientas, la deriva del heap fue de **exactamente 0 bytes**, eliminando por completo los fallos por fragmentación de memoria.

#### 2. API Declarativa Fluida con Binding Directo de Variables
Olvídate de escribir esquemas JSON manuales, validaciones de tipo o manipulación de strings. Al enlazar tus variables de C++ directamente con `.param("state", &ledState)`, la biblioteca gestiona automáticamente la deserialización, la comprobación de límites y la conversión de tipos para `bool`, `int`, `float`, `double` y `char*`.

#### 3. Ejecución Autónoma en FreeRTOS (Core 1)
Cuando llamas a `server.begin()`, ESP32-MCP crea automáticamente una tarea dedicada de FreeRTOS en segundo plano fijada en Core 1. Tu `loop()` principal de Arduino nunca se bloquea, permitiendo que tus lazos PID de alta frecuencia, renderizado de pantallas o muestreo de sensores sigan ejecutándose sin interrupciones.

#### 4. Diagnóstico Integrado y Acceso Seguro a GPIO
- `server.enableStatus()`: Registra al instante `get_status`, exponiendo uptime, heap libre, revisión del chip, versión del firmware y RSSI de Wi-Fi.
- `server.enableGpio({12, 13, 14})`: Expone de forma segura el control de pines de hardware restringido exclusivamente a tu lista blanca preaprobada.

#### 5. Seguridad Endurecida para Producción
- **Autenticación Bearer en Tiempo Constante**: Previene ataques de temporización (side-channel timing attacks) con `server.bearer("tu-token-secreto")`.
- **Política CORS Estricta**: Todas las solicitudes cross-origin desde navegadores se rechazan por defecto salvo que los orígenes se autoricen explícitamente con `server.allowOrigin(...)`.
- **Protección de Payload**: Los límites estrictos del cuerpo de la solicitud devuelven HTTP 413 ante intentos de desbordamiento de buffer.

#### 6. Cumplimiento Completo de la Especificación del Protocolo
Soporta la especificación MCP moderna (transporte HTTP sin estado, `server/discover` y headers `MCP-Protocol-Version`) junto con retrocompatibilidad fluida para clientes MCP anteriores (`initialize`, `notifications/initialized` y `ping`).

---

### El Stack Completo de IA Embebida: Saliente y Entrante

Al combinar **ESP32-HTTP-Client** y **ESP32-MCP** dotas a tu proyecto IoT de una arquitectura de IA bidireccional completa:

| Rol | Biblioteca | Dirección del Tráfico | Objetivo Principal |
|---|---|---|---|
| **Cliente IA Saliente** | [ESP32-HTTP-Client](https://esp32httpclient.com/) | ESP32 &rarr; LLM Remoto | El microcontrolador inicia solicitudes hacia OpenAI, Claude, Gemini, DeepSeek u Ollama, enlazando las respuestas JSON directamente en variables. |
| **Servidor de Herramientas IA Entrante** | [ESP32-MCP](https://github.com/PedroFnseca/esp32-mcp) | Asistente IA &rarr; Hardware ESP32 | Claude Desktop, Cursor o agentes locales inician solicitudes para descubrir herramientas, leer valores de sensores y accionar GPIOs. |

---

### Conectar Claude Desktop o Cursor a tu ESP32

Configura el archivo de configuración de tu cliente de IA local (por ejemplo, `claude_desktop_config.json`):

```json
{
  "mcpServers": {
    "esp32_device": {
      "command": "npx",
      "args": [
        "-y",
        "mcp-remote",
        "http://192.168.1.150/mcp"
      ]
    }
  }
}
```

Una vez conectado, Claude o Cursor descubren de inmediato `set_led` y `get_status`. Puedes dar instrucciones en lenguaje natural:

> *"Verifica si el heap libre del ESP32 supera los 150 KB y enciende el LED integrado."*

El asistente de IA formulará las llamadas a herramientas y las ejecutará secuencialmente contra tu microcontrolador en tiempo real.

---

### Instalación

=== "PlatformIO"

    Agrega `ESP32-MCP` a las dependencias de tu `platformio.ini`:

    ```ini
    [env:esp32dev]
    platform = espressif32
    board = esp32dev
    framework = arduino
    lib_deps =
        https://github.com/PedroFnseca/esp32-mcp.git
    ```

=== "Arduino IDE"

    1. En Arduino IDE, ve a **Sketch** > **Include Library** > **Manage Libraries...**
    2. Busca `ESP32-MCP` y haz clic en **Install**.
    3. Alternativamente, descarga el repositorio como ZIP desde GitHub y añádelo mediante **Sketch** > **Include Library** > **Add .ZIP Library...**

---

### Enlaces y Recursos del Proyecto

<div class="grid cards" markdown>

- :material-brain: **Model Context Protocol (MCP) para ESP32**

    ---

    Explora el código fuente, abre issues y participa en el desarrollo de ESP32-MCP en GitHub.

    [:octicons-mark-github-16: Repositorio en GitHub](https://github.com/PedroFnseca/esp32-mcp){ .md-button .md-button--primary }
    [:material-tag-outline: Últimas Versiones](https://github.com/PedroFnseca/esp32-mcp/releases){ .md-button }

</div>

[![GitHub Release](https://img.shields.io/github/v/release/PedroFnseca/esp32-mcp?color=00796b&label=Release&logo=github)](https://github.com/PedroFnseca/esp32-mcp/releases)
[![Stars](https://img.shields.io/github/stars/PedroFnseca/esp32-mcp?style=social)](https://github.com/PedroFnseca/esp32-mcp/stargazers)
[![License](https://img.shields.io/github/license/PedroFnseca/esp32-mcp?color=00796b)](https://github.com/PedroFnseca/esp32-mcp/blob/main/LICENSE)
[![C++14 / C++17](https://img.shields.io/badge/C%2B%2B-14%20%2F%2017-00796b)](https://github.com/PedroFnseca/esp32-mcp)

- [Repositorio de ESP32-MCP en GitHub](https://github.com/PedroFnseca/esp32-mcp)
- [Versiones y Registro de Cambios](https://github.com/PedroFnseca/esp32-mcp/releases)
- [Seguimiento de Issues y Reportes de Bugs](https://github.com/PedroFnseca/esp32-mcp/issues)
- [Especificación Oficial de Model Context Protocol](https://modelcontextprotocol.io/)
- [GitHub de Model Context Protocol de Anthropic](https://github.com/modelcontextprotocol)
