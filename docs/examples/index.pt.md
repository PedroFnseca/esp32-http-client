---
title: "Exemplos ESP32 HTTP Client: REST, JSON, SOAP e GraphQL"
description: "Exemplos compiláveis para ESP32 (Arduino e PlatformIO): REST CRUD, parse JSON, structs, arrays, autenticação, HTTPS, SOAP Faults, GraphQL e JSON-RPC 2.0."
keywords: "exemplos codigo cliente HTTP ESP32, sketches Arduino ESP32 HTTP, exemplo API REST ESP32 C++, exemplos PlatformIO ESP32"
tags:
  - example
  - overview
---
# Exemplos ESP32 HTTP Client: REST, JSON, SOAP e GraphQL

[:material-download: Instalar ESP32-HTTP-Client](../getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: Repositório no GitHub](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

Todos os exemplos estão disponíveis no diretório [`examples/`](https://github.com/PedroFnseca/esp32-http-client/tree/main/examples) e podem ser abertos diretamente na Arduino IDE através de **File → Examples → ESP32-HTTP-Client**.

## Guias Passo a Passo

| Guia | O Que Você Vai Construir |
| :--- | :--- |
| [Tutorial ESP32 JSON Parse](../guides/esp32-json-parse.md) | Parse de campos simples, objetos aninhados, arrays e structs sem ArduinoJson. |
| [Tutorial ESP32 POST JSON](../guides/esp32-post-json.md) | Envio periódico de telemetria de sensores via POST com autenticação Bearer. |
| [Guia HTTPS no ESP32](../guides/esp32-https-request.md) | `setCACert`, bundles de CA, mTLS, `setInsecure` e diagnóstico de erros TLS. |
| [Cliente REST e Auth JWT](../guides/esp32-rest-api-client.md) | Login REST, Bearer JWT e fluxo de renovação ao receber `401`. |
| [Erros de Timeout e Callback](../guides/esp32-http-timeout-callback-errors.md) | Diagnóstico de `-11` Read Timeout, HTTP `408`/`504`, retries e callbacks. |
| [vs HTTPClient + ArduinoJson](../guides/esp32-httpclient-vs-arduinojson.md) | Comparativo honesto com benchmarks documentados e quando escolher cada um. |

## Exemplos em Sketches

| Exemplo | Descrição |
| :--- | :--- |
| [Operações CRUD](crud-operations.pt.md) | Conjunto completo dos métodos REST (`GET`, `POST`, `PUT`, `PATCH`, `DELETE`) em um único sketch. |
| [Mapeamento Struct <-> JSON](struct-json.pt.md) | Serialização e desserialização bidirecional entre `struct` C++ e JSON. |
| [Parâmetros de URL](url-parameters.pt.md) | Substituição de parâmetros de rota (`/users/{id}`) e parâmetros de consulta. |
| [Autenticação](auth-helpers.pt.md) | Autenticação com Bearer / JWT, HTTP Basic Auth e cabeçalhos de API Key. |
| [Callbacks e Tratamento de Erros](callbacks-and-errors.pt.md) | Callbacks, timeouts, retries automáticos, tratativas de erro e troca de URL em runtime. |
| [JSON Aninhado](nested-json.pt.md) | Extração de campos profundamente aninhados utilizando notação por ponto. |
| [JSON Array](array-json.pt.md) | Acesso direto a elementos de arrays JSON por índice. |
| [JSON Bruto](raw-json.pt.md) | Captura de objetos ou arrays inteiros diretamente em uma `String` Arduino. |
| [Timestamp Unix](unix-timestamp.pt.md) | Leitura de timestamp Unix de 64 bits (`long`) a partir de uma API de tempo. |
| [Porta Personalizada](port-selection.pt.md) | Conexão com servidores executando em portas não padronizadas. |
| [Web Services SOAP](soap-requests.pt.md) | Consumo de serviços SOAP 1.1 e SOAP 1.2 com streaming de resposta XML. |
| [Tratamento de SOAP Faults](soap-faults.pt.md) | Inspeção de códigos, mensagens, detalhes de SOAP Faults e callbacks. |
| [Consultas GraphQL](graphql-queries.pt.md) | Execução de consultas e mutações GraphQL com extração direta em variáveis. |
| [Variáveis GraphQL](graphql-variables.pt.md) | Parametrização de operações GraphQL com variáveis tipadas e mapeamento de structs. |
| [Erros GraphQL](graphql-errors.pt.md) | Inspeção de erros, localizações, caminhos e extensões com preservação de dados. |
| [Streaming GraphQL](graphql-streaming.pt.md) | Consumo de respostas incrementais com `@defer` e `multipart/mixed`. |
| [Web Services JSON-RPC](jsonrpc-requests.pt.md) | Requisições JSON-RPC 2.0, parâmetros posicionais e nomeados, notificações e structs. |
