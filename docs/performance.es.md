---
title: "Rendimiento y Benchmarks de Memoria de ESP32 HTTP Client"
description: "Benchmarks que comparan ESP32-HTTP-Client vs HTTPClient + ArduinoJson. 99.9% menos asignación de RAM, cero fragmentación del heap y ejecución 12x más rápida."
keywords: "benchmark ESP32, rendimiento ArduinoJson, optimizacion memoria ESP32, uso RAM HTTP ESP32"
tags:
  - performance
  - benchmark
---
# Rendimiento

## Configuración del Benchmark

Todos los datos se recopilaron ejecutando **100 solicitudes HTTP GET consecutivas** con payload JSON en un dispositivo ESP32 real contra el [endpoint público `/users` de JSONPlaceholder](https://jsonplaceholder.typicode.com/users). Ambas bibliotecas se configuraron con sus ajustes predeterminados. La conexión WiFi ya estaba establecida antes de iniciar el benchmark.

---

## Resultados

| Métrica / Característica | Estándar (HTTPClient + ArduinoJson) | ESP32-HTTP-Client | Comparación |
| :--- | :---: | :---: | :---: |
| **Asignación de heap por request** | ~58.2 KB | **~15 bytes** | ⬇ ~99.9% menos RAM |
| **Consumo promedio de RAM** | 34.2% | **24.3%** | ⬇ ~29% menos en total |
| **Heap libre mínimo** | 114.3 KB | **128.6 KB** | ⬆ Mayor margen seguro |
| **Tiempo promedio de ejecución** | ~750 ms | **~59 ms** | 🚀 ~12× más rápido |
| **Verbosidad del código** | ~15 líneas repetitivas | **1 cadena fluida** | ⬇ Limpio y mantenible |
| **Parseo JSON** | `deserializeJson()` | **Automático, binding directo** | ⬆ Sin asignar documento |

---

## ¿Por qué es tanto más rápido?

### HTTP Keep-Alive

`ESP32HTTPClient` habilita `HTTP/1.1` Keep-Alive de forma predeterminada mediante `_http.setReuse(true)`. Esto permite **reutilizar la conexión TCP/TLS subyacente** entre múltiples requests al mismo servidor.

El enfoque estándar suele cerrar y reabrir la conexión en cada llamada, pagando cada vez el costo completo del handshake TLS (~700–800 ms en una red WiFi típica).

### Parseo en Streaming Zero-Copy

En lugar de llamar a `http.getString()` (que asigna la respuesta completa en memoria heap) y luego pasarla a `deserializeJson()` (que asigna un `DynamicJsonDocument`), esta biblioteca:

1. Obtiene un puntero `Stream*` directo desde `HTTPClient`.
2. Hace parse del stream JSON **byte por byte** mediante `BufferedStreamReader`.
3. Escribe los valores coincidentes directamente en tus variables C predeclaradas.

El cuerpo completo de la respuesta **nunca se almacena en memoria**. La asignación total en heap para una respuesta típica es de ~15 bytes de estado interno.

### Chunked Transfer Encoding

Las APIs modernas suelen responder con `Transfer-Encoding: chunked`. El `BufferedStreamReader` de la biblioteca decodifica automáticamente las respuestas fragmentadas sin necesidad de almacenar antes el payload completo en buffer.

---

## Compensaciones de Memoria y Ciclo de Vida del Heap TLS

| Escenario | Heap asignado durante el request | RAM liberada por `end()` |
| :--- | :---: | :--- |
| Conexión HTTP plana (`http://`) | ~15 bytes | ~5–10 KB de buffers de socket |
| TLS sin configuración (`https://` por defecto) | Predeterminado del core | Predeterminado del core |
| TLS configurado (`setCACert`, bundle, etc.) | ~45 KB (buffers mbedTLS) | ~45 KB (contexto TLS + buffers de registro) |

### Asignación TLS bajo Demanda

`ESP32HTTPClient` usa asignación perezosa (lazy) bajo demanda para conexiones seguras. El cliente seguro interno **no** se inicializa al construir el objeto. Los sketches que solo se comunican por `http://` tienen **cero sobrecarga de heap TLS**.

Cuando se establece una conexión `https://`:
1. **Handshake Inicial:** mbedTLS asigna contextos SSL internos y buffers de registro TX/RX (~45 KB).
2. **Reutilización de Sesión (Keep-Alive):** Los requests posteriores al mismo servidor reutilizan la sesión TLS ya establecida, sin generar nuevas asignaciones de heap y ejecutándose hasta **12× más rápido**.
3. **Liberar Memoria TLS:** Llamar a `client.end()` cierra la sesión TLS, desconecta el socket y devuelve los ~45 KB de buffers de mbedTLS al heap. Las llamadas siguientes iniciarán automáticamente un nuevo handshake cuando sea necesario.

Llama a `client.end()` tras una ráfaga de requests si tu sketch entrará en un periodo largo de inactividad:

```cpp
// Ráfaga de requests
for (int i = 0; i < 10; i++) {
    client.get("/data").getBody("v", &val);
    // ... procesa val
}

client.end(); // libera ~45KB de buffers TLS
delay(60 * 1000); // espera 1 minuto
```

---

## Código Fuente del Benchmark

Los sketches completos de benchmark y los scripts de comparación se encuentran en el directorio [`bench/`](https://github.com/PedroFnseca/esp32-http-client/tree/main/bench) del repositorio.

Para un desglose comparativo honesto (incluyendo diferencias de metodología y cuándo `ArduinoJson` sigue siendo la mejor opción), lee [ESP32-HTTP-Client vs HTTPClient + ArduinoJson](guides/esp32-httpclient-vs-arduinojson.md).
