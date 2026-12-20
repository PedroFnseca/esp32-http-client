---
title: "Fazendo Requisições HTTP GET, POST, PUT, PATCH e DELETE no ESP32"
description: "Guia completo para envio de requisições REST com ESP32HTTPClient: parâmetros de consulta, payloads JSON, encadeamento e métodos HTTP."
keywords: "requisição HTTP ESP32, ESP32 HTTP GET POST, enviar JSON ESP32, RestRequest C++ ESP32"
tags:
  - guide
  - request
  - http
---
# Fazendo Requisições

Cada método HTTP no `ESP32HTTPClient` retorna um objeto `RestRequest`. Você pode encadear chamadas `.query()`, `.body()` e `.getBody()` nele. A requisição é despachada automaticamente quando o encadeamento sai de escopo (isto é, ao final da instrução).

---

## GET

```cpp
client.get("/todos/1");
```

### Parâmetros de Rota (Path Parameters)

Use `.path(chave, valor)` para substituir dinamicamente parâmetros `{placeholder}` no caminho da URL. Suporta `int`, `float`, `double`, `long`, `bool` e `const char*`.

```cpp
// Produz: GET /users/15
client.get("/users/{id}")
      .path("id", 15);
```

### Parâmetros de Consulta (Query Parameters)

Use `.query(chave, valor)` para anexar parâmetros na URL. Suporta `int`, `float`, `double`, `long`, `bool` e `const char*`.

```cpp
// Produz: GET /users?page=2&limit=20&search=pedro
client.get("/users")
      .query("page", 2)
      .query("limit", 20)
      .query("search", "pedro");
```

---

## POST

Use `.body(chave, valor)` para construir o corpo JSON. O cabeçalho `Content-Type` é definido automaticamente para `application/json`.

```cpp
// Corpo: {"title": "foo", "body": "bar", "userId": 1}
int newId;

client.post("/posts")
      .body("title", "foo")
      .body("body", "bar")
      .body("userId", 1)
      .getBody("id", &newId);

// Verificar status de criação
if (client.getStatusCode() == 201) {
    Serial.printf("Criado com ID: %d\n", newId);
}
```

---

## PUT / update

`put()` e `update()` são aliases para o mesmo método `HTTP PUT`:

```cpp
client.put("/lights/1").body("state", "OFF");
// ou de forma equivalente:
client.update("/lights/1").body("state", "OFF");
```

---

## PATCH

```cpp
client.patch("/config/wifi")
      .body("ssid", "NovaRede")
      .body("password", "segredo");
```

---

## DELETE

```cpp
client.del("/logs/old.log");
```

Requisições DELETE também podem incluir opcionalmente um corpo JSON:

```cpp
client.del("/sessions")
      .body("userId", 42);
```

---

## Seguindo Redirecionamentos

Redirecionamentos vêm desativados por padrão. Configure o comportamento no cliente antes de enviar a requisição:

```cpp
client.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
client.setRedirectLimit(5);

client.get("/redirect");
```

`setFollowRedirects()` aceita os seguintes modos:

| Modo | Comportamento |
| :--- | :--- |
| `HTTPC_DISABLE_FOLLOW_REDIRECTS` | Não segue redirecionamentos (padrão). |
| `HTTPC_STRICT_FOLLOW_REDIRECTS` | Segue apenas redirecionamentos `GET` e `HEAD`, mantendo o mesmo método. |
| `HTTPC_FORCE_FOLLOW_REDIRECTS` | Segue redirecionamentos para qualquer método, preservando o método, corpo e cabeçalhos. |

Use `setRedirectLimit()` para limitar a quantidade de redirecionamentos seguidos por uma requisição. O limite padrão é `10`.

---

## Tipos de Valores Suportados para `.path()`, `.query()` e `.body()`

| Tipo C | Saída JSON | Exemplo |
| :--- | :--- | :--- |
| `const char*` / `char*` | `"string"` (entre aspas) | `.body("name", "Pedro")` |
| `String` | `"string"` (entre aspas) | `.body("title", title)` |
| `int` / `unsigned int` | `42` | `.body("age", 21)` |
| `long` / `unsigned long` | `1721000000` | `.body("ts", unixTime)` |
| `long long` / `uint64_t` | `12345678901234` | `.body("id", largeId)` |
| `float` | `24.5` | `.body("temp", 24.5f)` |
| `double` | `3.14159265` | `.body("pi", 3.14159265)` |
| `bool` | `true` / `false` | `.body("active", true)` |

---

## Requisições JSON-RPC 2.0

Para APIs JSON-RPC 2.0 sobre HTTP/HTTPS, utilize `client.jsonRpc(path)`. Suporta parâmetros posicionais (vetor), nomeados (objeto), IDs de requisição, notificações e tratamento de erros:

```cpp
int soma = 0;
client.jsonRpc("/rpc")
      .method("add")
      .param(15)
      .param(27)
      .id(1)
      .getResult(&soma);
```

Para envio de notificações (onde não há resposta esperada):

```cpp
client.jsonRpc("/rpc")
      .method("logEvent")
      .asNotification()
      .param("event", "boot");
```

---

## Verificando o Código de Status HTTP

Após qualquer requisição, use `getStatusCode()` para inspecionar o resultado:

```cpp
client.get("/api/status");

int code = client.getStatusCode();
if (code == 200) {
    Serial.println("OK");
} else if (code < 0) {
    Serial.println("Erro de conexão");
} else {
    Serial.printf("Erro HTTP: %d\n", code);
}
```

!!! note "Disponibilidade do código de status"
    `getStatusCode()` sempre retorna o código da **última requisição concluída**. Valores negativos indicam um erro no nível de rede (por exemplo, sem conexão).

---

## Próximo Passo

→ [Lendo Respostas](responses.pt.md)
