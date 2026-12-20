---
title: "ESP32 JSON Parse: Leia Respostas de API Sem ArduinoJson"
description: "Aprenda a fazer parse e desserializar JSON no ESP32 sem ArduinoJson. Exemplos compiláveis de objetos aninhados, arrays, structs C++, POST JSON e HTTPS."
keywords: "esp32 json parse, ler json esp32, desserializar json esp32, biblioteca json esp32, esp32 json post, parse json aninhado esp32, json zero heap esp32"
tags:
  - guide
  - json
  - rest
  - tutorial
---

# Como Fazer Parse de JSON no ESP32 Sem ArduinoJson

[:material-download: Instalar ESP32-HTTP-Client](../getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: Repositório no GitHub](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

Com a **ESP32-HTTP-Client**, você lê e desserializa respostas JSON **direto do stream HTTP para variáveis e structs C++** usando notação por ponto — sem `http.getString()`, sem `DynamicJsonDocument` e sem precisar instalar a `ArduinoJson`.

No benchmark documentado do repositório (100 requisições HTTPS GET consecutivas em `jsonplaceholder.typicode.com/users` em um ESP32 real), a leitura em streaming alocou **~15 bytes de heap por requisição**, contra **~58,2 KB** usando `HTTPClient + ArduinoJson`.

---

## Resposta Direta: Sketch Completo para Parse de JSON no ESP32

O código abaixo conecta ao WiFi, faz uma requisição HTTPS real e extrai campos simples, objetos aninhados e strings direto em variáveis já alocadas:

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
    Serial.print(".");
  }
  Serial.println("\nConectado ao WiFi");
}

void loop() {
  int userId = 0;
  char name[64] = {0};
  char city[64] = {0};
  char lat[24] = {0};

  client.get("/users/1")
        .getBody("id", &userId)
        .getBody("name", name, sizeof(name))
        .getBody("address.city", city, sizeof(city))
        .getBody("address.geo.lat", lat, sizeof(lat));

  if (client.isSuccess()) {
    Serial.printf("ID   : %d\n", userId);
    Serial.printf("Nome : %s\n", name);
    Serial.printf("Cidade: %s\n", city);
    Serial.printf("Lat  : %s\n", lat);
  } else {
    Serial.printf("HTTP %d: %s\n",
                  client.getStatusCode(),
                  client.getErrorMessage().c_str());
  }

  delay(15000);
}
```

**Saída Serial Esperada:**

```text
Conectado ao WiFi
ID   : 1
Nome : Leanne Graham
Cidade: Gwenborough
Lat  : -37.3159
```

!!! tip "Use validação de Root CA em produção"
    O sketch acima usa o TLS padrão sem certificado fixado para facilitar o primeiro teste. Para HTTPS validado com `setCACert()` e sincronização NTP, confira o [Tutorial de Requisição HTTPS no ESP32](esp32-https-request.md).

---

## 1. Ler Campos Simples (Tipos Primitivos)

Associe chaves JSON diretamente às suas variáveis com `.getBody(chave, ponteiro)`. Os tipos suportados são `int*`, `long*`, `float*`, `double*`, `bool*`, `char*` (com `size_t` ou `char[N]`) e `String*`.

```cpp
int id = 0;
long timestamp = 0;
float temperature = 0.0f;
double voltage = 0.0;
bool active = false;
char status[32] = {0};

client.get("/sensor/latest")
      .getBody("id", &id)
      .getBody("timestamp", &timestamp)
      .getBody("temperature", &temperature)
      .getBody("voltage", &voltage)
      .getBody("active", &active)
      .getBody("status", status, sizeof(status));
```

Prefira buffers `char[N]` em vez de `String` para textos curtos, evitando alocações dinâmicas no heap. Números em notação científica (como `6.02e+2` ou `-2.5E-3`) são convertidos automaticamente para `float*` e `double*`.

---

## 2. Parse de Objetos JSON Aninhados com Notação por Ponto

Separe cada nível do objeto usando ponto (`.`). O parser em streaming desce apenas nos caminhos que você pediu e descarta o restante byte a byte.

Considere esta resposta de `GET /users/1`:

```json
{
  "id": 1,
  "address": {
    "street": "Kulas Light",
    "city": "Gwenborough",
    "geo": {
      "lat": "-37.3159",
      "lng": "81.1496"
    }
  }
}
```

Extraia todos os campos em uma única chamada HTTP:

```cpp
char street[64] = {0};
char city[64] = {0};
char lat[24] = {0};
char lng[24] = {0};

client.get("/users/1")
      .getBody("address.street", street, sizeof(street))
      .getBody("address.city", city, sizeof(city))
      .getBody("address.geo.lat", lat, sizeof(lat))
      .getBody("address.geo.lng", lng, sizeof(lng));
```

Veja também o exemplo dedicado: [Parse de JSON Aninhado no ESP32](../examples/nested-json.md).

---

## 3. Ler e Filtrar Arrays JSON

Use índices numéricos (começando em `0`) como segmento do caminho:

```cpp
char firstName[64] = {0};
char secondCity[64] = {0};

client.get("/users")
      .getBody("0.name", firstName, sizeof(firstName))
      .getBody("1.address.city", secondCity, sizeof(secondCity));
```

Se você não souber o índice do item, filtre o array com `.filterArray(campo, caminhoDoArray)`, `.equals(...)` / `.notEquals(...)` e `.collect(...)`:

```cpp
struct MatchedUser {
  int id = 0;
  char name[64] = {0};

  REST_JSON_MAP(
    REST_FIELD(id),
    REST_FIELD(name)
  )
};

std::vector<MatchedUser> matches;

client.get("/users")
      .filterArray("username", "")
      .equals("Bret")
      .collect(&matches);

if (client.isSuccess() && !matches.empty()) {
  Serial.printf("Encontrado #%d: %s\n", matches[0].id, matches[0].name);
}
```

Para capturar um objeto ou array inteiro em uma `String`, use `.getBody("", &rawJson)` ou `.getBody("1", &secondUserJson)`. Veja [Parse de Arrays JSON por Índice no ESP32](../examples/array-json.md) e [Capturar Objetos e Arrays JSON Brutos no ESP32](../examples/raw-json.md).

---

## 4. Desserializar JSON em Structs C++

Use a macro `REST_JSON_MAP` dentro da sua `struct` para fazer mapeamento bidirecional entre JSON e C++ sem repetir chamadas `.getBody()`:

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

struct Todo {
  int id = 0;
  int userId = 0;
  char title[64] = {0};
  bool completed = false;

  REST_JSON_MAP(
    REST_FIELD(id),
    REST_FIELD(userId),
    REST_FIELD(title),
    REST_FIELD(completed)
  )
};

ESP32HTTPClient client("https://jsonplaceholder.typicode.com");

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  // 1. Desserializar direto da resposta HTTP
  Todo todo;
  client.get("/todos/1").getBody(&todo);

  if (client.isSuccess()) {
    Serial.printf("HTTP -> #%d: %s (concluído=%s)\n",
                  todo.id, todo.title, todo.completed ? "true" : "false");
  }

  // 2. Desserializar uma string JSON local (offline)
  const char* localJson = "{\"id\":7,\"userId\":2,\"title\":\"Checar sensor\",\"completed\":true}";
  Todo parsed;
  ESP32HTTPClient::fromJson(localJson, &parsed);
  Serial.printf("Local -> #%d: %s\n", parsed.id, parsed.title);

  // 3. Serializar struct de volta para JSON
  String serialized = ESP32HTTPClient::toJson(parsed);
  Serial.println(serialized);
}

void loop() {}
```

**Saída Serial Esperada:**

```text
HTTP -> #1: delectus aut autem (concluído=false)
Local -> #7: Checar sensor
{"id":7,"userId":2,"title":"Checar sensor","completed":true}
```

Use `REST_FIELD_NAMED("snake_case", camelCase)` quando o nome da chave no JSON for diferente do atributo em C++, ou `REST_JSON_MAP_EXT(Tipo, ...)` para structs de terceiros. Mais detalhes em [Desserializar JSON em Structs C++ no ESP32](../examples/struct-json.md).

---

## 5. Enviar POST JSON e Ler a Resposta

Encadeie `.body(chave, valor)` (ou `.body(structMapeada)`) com `.getBody(...)` para enviar JSON e extrair a resposta em uma única chamada:

```cpp
int createdId = 0;
char savedTitle[64] = {0};

client.post("/todos")
      .body("userId", 1)
      .body("title", "Ler DHT22")
      .body("completed", false)
      .getBody("id", &createdId)
      .getBody("title", savedTitle, sizeof(savedTitle));
```

Para envio periódico de sensores, servidor local vs. nuvem e autenticação Bearer, leia o [Tutorial ESP32 POST JSON](esp32-post-json.md).

---

## 6. Fazer Parse de JSON via HTTPS Validado

Em requisições `https://` validadas, sincronize o relógio via NTP (`configTime`) e configure o certificado Root CA com `setCACert()` (ou um bundle com `setCACertBundle()`):

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// Substitua pelo Root CA PEM obtido com:
// openssl s_client -showcerts -servername api.example.com -connect api.example.com:443 </dev/null
static const char* ROOT_CA_PEM =
  "-----BEGIN CERTIFICATE-----\n"
  "...\n"
  "-----END CERTIFICATE-----\n";

ESP32HTTPClient client("https://api.example.com");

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
  client.requireValidatedTls(true);

  float temp = 0.0f;
  client.get("/sensor/1").getBody("temperature", &temp);
  if (client.isSuccess()) {
    Serial.printf("Temp: %.2f C\n", temp);
  } else {
    Serial.printf("Erro (%d): %s\n",
                  client.getStatusCode(),
                  client.getErrorMessage().c_str());
  }
  client.end();
}

void loop() {}
```

Veja o guia completo em [Requisição HTTPS no ESP32: Com e Sem Certificado](esp32-https-request.md).

---

## Erros Comuns no Parse de JSON e Como Corrigir

| Sintoma / Erro | Causa | Como Corrigir |
| :--- | :--- | :--- |
| **Variável mantém o valor inicial** | Chave ausente, erro de digitação, caminho aninhado errado ou resposta não é JSON válido. | Inicialize sempre as variáveis (`= 0`, `= {0}`). Confira a grafia exata da chave e o índice (base 0). |
| **Número vira `0` ou string vira `""`** | O valor no JSON é `null`. | Por padrão, `null` zera `int`/`long`/`float`/`double`, define `bool` como `false` e esvazia `char[]`/`String`. |
| **Tipo inesperado (ex.: `"42"` ou `"abc"` em `int*`)** | A API retornou texto em vez de número. | Strings numéricas passam por `atoi`/`strtof`; texto não numérico vira `0`. Use `char[]` se o tipo variar. |
| **Texto cortado no meio** | Buffer `char[N]` menor que o texto retornado. | Aumente `N` (1 byte é reservado para `\0`). Em `String*`, campos primitivos usam buffer temporário de 256 bytes. |
| **Erro `-11` (`Read Timeout`)** | Servidor demorou mais que `setTimeout()` ou travou no meio da resposta. | Aumente o timeout com `.timeout(15000)` ou `client.setTimeout(15000)`. Veja [Erros de Timeout e Callback](esp32-http-timeout-callback-errors.md). |
| **Queda/fragmentação de heap com `getBody("", &raw)`** | Capturar JSON bruto em `String` aloca e realoca memória caractere por caractere. | Prefira bindings tipados `.getBody("caminho", ...)` ou structs. Reserve `String` bruta para payloads pequenos. |

---

## ESP32-HTTP-Client vs. ArduinoJson (Resumo Honesto)

No benchmark documentado do repositório (**100 requisições HTTPS GET consecutivas** em `https://jsonplaceholder.typicode.com/users` em um ESP32 real, código em [`bench/`](https://github.com/PedroFnseca/esp32-http-client/tree/main/bench)):

| Métrica | Padrão (`HTTPClient + ArduinoJson`) | `ESP32-HTTP-Client` |
| :--- | :---: | :---: |
| **Alocação de heap por requisição** | ~58,2 KB | **~15 bytes** |
| **Uso médio de RAM** | 34,2% | **24,3%** |
| **Heap livre mínimo** | 114,3 KB | **128,6 KB** |
| **Tempo médio de execução** | ~750 ms | **~59 ms** |

**Quando escolher `ESP32-HTTP-Client`:** Você consome APIs HTTP/HTTPS com campos conhecidos e precisa de baixo uso de RAM e código enxuto no ESP32.

**Quando escolher `ArduinoJson`:** Você lê JSON offline (LittleFS, cartão SD, Serial, BLE), lida com esquemas totalmente dinâmicos, modifica uma árvore JSON em memória ou monta payloads JSON com vários níveis de aninhamento (como arrays `messages` de APIs de chat).

Veja a metodologia completa (incluindo Keep-Alive e escopo de parsing) em [ESP32-HTTP-Client vs HTTPClient + ArduinoJson](esp32-httpclient-vs-arduinojson.md).

---

## Perguntas Frequentes (FAQ)

### A ESP32-HTTP-Client precisa da ArduinoJson?
Não. A biblioteca tem **zero dependências externas** e traz seu próprio parser JSON em streaming (`BufferedStreamReader` + `RestRequest::parseJsonWithBindings`).

### Como ela evita fragmentação de heap em respostas grandes?
Em vez de chamar `http.getString()` e montar um DOM na RAM, ela lê o stream do socket byte a byte e grava apenas os campos mapeados diretamente nas suas variáveis ou structs.

### O que acontece se o servidor enviar campos que eu não mapeei?
Eles são ignorados com segurança durante a leitura, sem alocar memória extra nem gerar erro.

### Respostas com `Transfer-Encoding: chunked` funcionam?
Sim. O `BufferedStreamReader` detecta automaticamente `http.getSize() == -1` e decodifica os chunks durante o streaming.

### Posso usar ESP32-HTTP-Client junto com ArduinoJson?
Sim. Capture um objeto ou sub-array com `.getBody("chave", &rawString)` e passe a `String` para `deserializeJson()` quando precisar manipular um DOM dinâmico.

### Como instalar no Arduino IDE ou PlatformIO?
Busque por **ESP32-HTTP-Client** no Library Manager do Arduino IDE ou adicione `PedroFnseca/ESP32-HTTP-Client@^1.10.0` em `lib_deps` no `platformio.ini`. Siga o [Guia de Instalação](../getting-started/installation.md).

---

## Próximos Passos

- [ESP32 POST JSON: Envie Dados de Sensores](esp32-post-json.md)
- [Requisição HTTPS no ESP32: Com e Sem Certificado](esp32-https-request.md)
- [Cliente de API REST no ESP32 com JWT e Bearer](esp32-rest-api-client.md)
- [JSON Aninhado](../examples/nested-json.md) | [Arrays JSON](../examples/array-json.md) | [Structs C++](../examples/struct-json.md) | [JSON Bruto](../examples/raw-json.md)
