---
title: "ESP32 HTTP Client Examples: REST, JSON, SOAP, GraphQL"
description: "Compilable ESP32 Arduino and PlatformIO examples for REST CRUD, JSON parsing, structs, arrays, authentication, HTTPS, SOAP Faults, GraphQL, and JSON-RPC 2.0."
keywords: "ESP32 HTTP client code examples, Arduino ESP32 HTTP sketch, ESP32 REST API example C++, PlatformIO ESP32 sample code"
tags:
  - example
  - overview
---
# ESP32 HTTP Client Examples: REST, JSON, SOAP & GraphQL

[:material-download: Install ESP32-HTTP-Client](../getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: GitHub Repository](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

All examples are available in the [`examples/`](https://github.com/PedroFnseca/esp32-http-client/tree/main/examples) directory and can be opened directly from the Arduino IDE via **File → Examples → ESP32-HTTP-Client**.

## Step-by-Step Guides

| Guide | What You Will Build |
| :--- | :--- |
| [ESP32 JSON Parse Tutorial](../guides/esp32-json-parse.md) | Parse simple fields, nested objects, arrays, and structs without ArduinoJson. |
| [ESP32 POST JSON Tutorial](../guides/esp32-post-json.md) | Send periodic sensor telemetry over HTTP/HTTPS POST with Bearer auth. |
| [ESP32 HTTPS Request Tutorial](../guides/esp32-https-request.md) | Use `setCACert`, CA bundles, mTLS, `setInsecure`, and TLS diagnostics. |
| [ESP32 REST API Client & JWT Auth](../guides/esp32-rest-api-client.md) | Full REST login, JWT Bearer token handling, and `401` refresh flow. |
| [Timeout & Callback Errors](../guides/esp32-http-timeout-callback-errors.md) | Diagnose `-11` Read Timeout, HTTP `408`/`504`, retries, and blocking callbacks. |
| [vs HTTPClient + ArduinoJson](../guides/esp32-httpclient-vs-arduinojson.md) | Honest comparison with documented benchmarks and when to choose each. |

## Sketch Examples

| Example | Description |
| :--- | :--- |
| [CRUD Operations](crud-operations.md) | Full suite of REST methods (`GET`, `POST`, `PUT`, `PATCH`, `DELETE`) in a single sketch. |
| [Struct <-> JSON](struct-json.md) | Bi-directional C++ `struct` to JSON serialization and deserialization. |
| [URL Parameters](url-parameters.md) | Dynamic path parameter replacement (`/users/{id}`) and query parameters. |
| [Authentication](auth-helpers.md) | Authenticating requests using Bearer / JWT, HTTP Basic Auth, and API Key headers. |
| [Callbacks & Errors](callbacks-and-errors.md) | Request callbacks, timeouts, automatic retries, error handling, and runtime URL change. |
| [Nested JSON](nested-json.md) | Extracting deeply nested fields using dot-notation paths. |
| [Array JSON](array-json.md) | Addressing specific elements of a JSON array by index. |
| [Raw JSON](raw-json.md) | Capturing entire objects or sub-arrays into an Arduino `String`. |
| [Unix Timestamp](unix-timestamp.md) | Fetching a `long` Unix timestamp from a time API. |
| [Custom Port](port-selection.md) | Connecting to a server running on a non-standard port. |
| [SOAP Web Services](soap-requests.md) | Consuming SOAP 1.1 and SOAP 1.2 web services with streaming XML responses. |
| [SOAP Faults](soap-faults.md) | Inspecting SOAP Fault codes, reasons, details, and callbacks. |
| [GraphQL Queries](graphql-queries.md) | Running GraphQL queries and mutations with direct response field binding. |
| [GraphQL Variables](graphql-variables.md) | Parameterizing GraphQL operations with typed variables and struct mappings. |
| [GraphQL Errors](graphql-errors.md) | Inspecting GraphQL errors, locations, paths, and extensions while preserving data. |
| [GraphQL Streaming](graphql-streaming.md) | Consuming deferred incremental streams (`multipart/mixed`, `@defer`). |
| [JSON-RPC Web Services](jsonrpc-requests.md) | JSON-RPC 2.0 requests, positional/named parameters, notifications, and struct mapping. |
