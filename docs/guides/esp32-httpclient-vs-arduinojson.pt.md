---
title: "ESP32-HTTP-Client vs HTTPClient + ArduinoJson: Comparativo"
description: "Comparativo honesto entre ESP32-HTTP-Client e HTTPClient + ArduinoJson no ESP32: benchmarks documentados de RAM e tempo, código e quando escolher cada um."
keywords: "esp32 httpclient vs arduinojson, comparativo bibliotecas json esp32, alternativa arduinojson esp32, benchmark json zero heap esp32"
tags:
  - guide
  - comparison
  - performance
  - json
---

# ESP32-HTTP-Client vs HTTPClient + ArduinoJson

[:material-download: Instalar ESP32-HTTP-Client](../getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: Repositório no GitHub](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

Tanto a **ESP32-HTTP-Client** quanto **`HTTPClient + ArduinoJson`** são ótimas escolhas para ESP32 — cada uma resolve melhor um cenário diferente. Esta página traz os números já documentados no repositório, a metodologia transparente, exemplos lado a lado e **quando a ArduinoJson é a melhor opção**.

---

## Resumo Rápido: Qual Escolher?

| Cenário | Melhor Escolha | Motivo |
| :--- | :--- | :--- |
| Ler campos conhecidos de APIs HTTP/HTTPS JSON | **ESP32-HTTP-Client** | Lê em streaming direto para variáveis C++ (~15 B de heap por requisição, Keep-Alive integrado). |
| Polling frequente via HTTPS com pouca RAM | **ESP32-HTTP-Client** | Reaproveita a sessão TLS e não bufferiza o corpo inteiro. |
| Consumir REST, SOAP 1.1/1.2, GraphQL e JSON-RPC em um único cliente | **ESP32-HTTP-Client** | Núcleo único com parsers em streaming para os quatro protocolos. |
| Ler JSON de LittleFS, cartão SD, Serial, MQTT ou BLE | **ArduinoJson** | A `ESP32-HTTP-Client` é focada em HTTP (só tem `fromJson()` para structs planas mapeadas). |
| Esquemas dinâmicos/desconhecidos ou edição de árvore JSON em RAM | **ArduinoJson** | API DOM completa para inspecionar chaves arbitrárias e alterar documentos. |
| Montar JSON de envio com vários níveis de aninhamento (ex.: `messages[]`) | **ArduinoJson** | `RestRequest::body()` gera apenas objetos planos ou structs planas mapeadas. |

---

## Benchmark Documentado e Metodologia Transparente

Todos os números abaixo vêm diretamente dos sketches em [`bench/`](https://github.com/PedroFnseca/esp32-http-client/tree/main/bench) e de [`docs/performance.md`](../performance.md):

- **Alvo:** `https://jsonplaceholder.typicode.com/users` (100 requisições HTTPS GET consecutivas em um ESP32 real, com WiFi já conectado).
- **Diferença importante de metodologia:**
  - `bench_httpclient_arduinojson.ino` cria um novo `WiFiClientSecure` (`setInsecure()`) + `HTTPClient` a cada chamada, lê toda a resposta com `http.getString()`, aloca `DynamicJsonDocument doc(16384)` e percorre todos os 10 usuários do array.
  - `bench_esp32_http_client.ino` reaproveita a sessão TLS persistente (Keep-Alive) entre as chamadas e vincula campos específicos (`0.id`, `0.name`, `0.address.*`, `0.company.*`) direto do stream de rede para buffers `char[]` estáticos, sem alocar documento JSON nem `String` completa.

| Métrica | `HTTPClient + ArduinoJson` (sketch documentado) | `ESP32-HTTP-Client` (sketch documentado) |
| :--- | :---: | :---: |
| **Alocação de heap por requisição** | ~58,2 KB | **~15 bytes** |
| **Uso médio de RAM** | 34,2% | **24,3%** |
| **Heap livre mínimo** | 114,3 KB | **128,6 KB** |
| **Tempo médio de execução** | ~750 ms | **~59 ms** |
| **Buffers TLS ativos (enquanto aberto)** | Alocados e liberados por requisição | **~45 KB** (liberados por `client.end()`) |
| **Dependências externas** | `ArduinoJson` | **Nenhuma** |

> Como o Keep-Alive evita repetir o handshake TLS completo (~700–800 ms no WiFi) e o streaming pula `getString()` + alocação de DOM, a diferença fica mais evidente em **requisições repetidas para o mesmo host HTTPS** extraindo apenas parte dos campos. Em chamadas isoladas uma vez por hora — ou quando você precisa carregar todos os itens de um array dinâmico na RAM — o ganho será menor.

---

## Comparação de Código

=== "ESP32-HTTP-Client"

    ```cpp
    char city[32] = {0};
    char name[64] = {0};

    client.get("/users/1")
          .getBody("name", name, sizeof(name))
          .getBody("address.city", city, sizeof(city));
    ```

=== "HTTPClient + ArduinoJson (estilo v6 usado em bench/)"

    ```cpp
    HTTPClient http;
    http.begin(tls, "https://jsonplaceholder.typicode.com/users/1");
    int code = http.GET();
    if (code == 200) {
      DynamicJsonDocument doc(4096);
      String payload = http.getString();
      if (!deserializeJson(doc, payload)) {
        strlcpy(name, doc["name"] | "", sizeof(name));
        strlcpy(city, doc["address"]["city"] | "", sizeof(city));
      }
    }
    http.end();
    ```

---

## Usando as Duas Juntas

Você não precisa escolher apenas uma. Se uma API tiver campos simples e apenas um sub-objeto dinâmico, extraia os campos simples em streaming com a `ESP32-HTTP-Client` e capture só esse trecho em uma `String` para a `ArduinoJson`:

```cpp
String metadataRaw;
int deviceId = 0;

client.get("/device/info")
      .getBody("id", &deviceId)
      .getBody("metadata", &metadataRaw);
// Passe metadataRaw para deserializeJson() apenas para a parte dinâmica
```

---

## Documentação Relacionada

- [Desempenho e Benchmarks de Memória](../performance.md)
- [Tutorial ESP32 JSON Parse: Leia Respostas Sem ArduinoJson](esp32-json-parse.md)
- [Página Inicial ESP32-HTTP-Client](../index.md)
- [Instalar ESP32-HTTP-Client](../getting-started/installation.md)
