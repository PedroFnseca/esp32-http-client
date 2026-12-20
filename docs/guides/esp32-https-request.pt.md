---
title: "Requisição HTTPS no ESP32: Com e Sem Certificado TLS"
description: "Faça requisições HTTPS no ESP32 (Arduino e PlatformIO) com setCACert, bundle de CAs, mTLS ou setInsecure (com riscos), sincronização NTP e diagnóstico TLS."
keywords: "esp32 https client, requisicao https esp32 sem certificado, requisicao https esp32 com certificado, esp32 https platformio, esp32 setCACert, esp32 setInsecure"
tags:
  - guide
  - https
  - tls
  - security
---

# Como Fazer Requisição HTTPS no ESP32 (Com e Sem Certificado)

[:material-download: Instalar ESP32-HTTP-Client](../getting-started/installation.md){ .md-button .md-button--primary }
[:octicons-mark-github-16: Repositório no GitHub](https://github.com/PedroFnseca/esp32-http-client){ .md-button }

Fazer uma **requisição HTTPS confiável no ESP32** depende de três pontos: escolher como validar o certificado (`setCACert`, `setCACertBundle` ou `setInsecure`), sincronizar o relógio via NTP antes da validação e liberar os buffers TLS com `client.end()` quando a conexão ficar ociosa.

A `ESP32-HTTP-Client` funciona automaticamente tanto no `arduino-esp32` 2.x (`WiFiClientSecure`) quanto no 3.x (`NetworkClientSecure`), sem dependências externas no Arduino IDE ou PlatformIO.

---

## Qual Modo HTTPS Usar?

| Modo | Método | Custo de Flash / Heap | Ideal Para | Seguro em Produção? |
| :--- | :--- | :--- | :--- | :---: |
| **Root CA (recomendado)** | `client.setCACert(pem)` | ~1,5–2 KB Flash, ~45 KB heap ativo | Backend fixo, API em nuvem ou provedor único | **Sim** |
| **Bundle de CAs** | `client.setCACertBundle(buf, size)` | ~25–65 KB Flash, ~45 KB heap ativo | Vários domínios, CDNs ou webhooks configuráveis | **Sim** |
| **TLS Mútuo (mTLS)** | `client.setClientCert(cert, key)` + Root CA | ~3–5 KB Flash, ~45 KB heap ativo | Servidores que exigem certificado do cliente | **Sim** |
| **Inseguro (só teste)** | `client.setInsecure()` | Flash mínimo, ~45 KB heap ativo | Testes locais com certificado autoassinado | **Não (risco MITM)** |

---

## 1. Requisição HTTPS Validada com Root CA (`setCACert`)

Combine sempre `setCACert()` com sincronização NTP (`configTime`) e `requireValidatedTls(true)` para que conexões sem certificado falhem de forma segura em vez de ignorar a validação.

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// Substitua pelo Root CA PEM do seu servidor.
// Obtenha com:
//   openssl s_client -showcerts -servername jsonplaceholder.typicode.com \
//     -connect jsonplaceholder.typicode.com:443 </dev/null
// IMPORTANTE: certificados são armazenados por ponteiro; mantenha static/const/PROGMEM.
static const char* ROOT_CA_PEM =
  "-----BEGIN CERTIFICATE-----\n"
  "MIIFazCCA1OgAwIBAgIRAIIQz7urnIjMvluidIT5FsAwDQYJKoZIhvcNAQELBQAw\n"
  "TzELMAkGA1UEBhMCVVMxKTAnBgNVBAoTIEludGVybmV0IFNlY3VyaXR5IFJlc2Vh\n"
  "... (cole o Root CA PEM completo aqui) ...\n"
  "-----END CERTIFICATE-----\n";

ESP32HTTPClient client("https://jsonplaceholder.typicode.com");

void syncNtpTime() {
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  Serial.print("Sincronizando NTP");
  while (time(nullptr) < 1672531200) { // 2023-01-01 UTC
    delay(500);
    Serial.print(".");
  }
  Serial.println(" ok!");
}

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  syncNtpTime();

  client.setCACert(ROOT_CA_PEM);
  client.requireValidatedTls(true); // Bloqueia com -12 se não houver CA
}

void loop() {
  int id = 0;
  char title[64] = {0};

  client.get("/todos/1")
        .getBody("id", &id)
        .getBody("title", title, sizeof(title));

  if (client.isSuccess()) {
    Serial.printf("HTTPS OK -> Todo #%d: %s\n", id, title);
  } else {
    Serial.printf("Erro (%d): %s\n",
                  client.getStatusCode(),
                  client.getErrorMessage().c_str());
    if (client.getTlsError() != 0) {
      Serial.printf("TLS -0x%04X | Dica: %s\n",
                    -client.getTlsError(),
                    client.getTlsErrorHint().c_str());
    }
  }

  // Libera ~45 KB dos buffers mbedTLS antes de dormir ou aguardar
  client.end();
  delay(30000);
}
```

**Saída Serial Esperada (com um Root CA PEM válido):**

```text
Sincronizando NTP... ok!
HTTPS OK -> Todo #1: delectus aut autem
```

### Como Extrair o Root CA Correto (Não o Certificado Folha)

Execute o OpenSSL no computador para inspecionar a cadeia de certificados:

```bash
openssl s_client -showcerts -servername api.example.com -connect api.example.com:443 </dev/null
```

**Não** fixe o primeiro certificado (folha), pois ele expira a cada 60–90 dias. Copie o **Root CA** (o último certificado da cadeia ou a autoridade raiz oficial, como **ISRG Root X1**, **DigiCert Global Root G2** ou **Amazon Root CA 1**).

!!! warning "Tempo de vida do ponteiro e rotação de Root CA"
    1. `setCACert()`, `setCACertBundle()` e `setClientCert()` guardam apenas o **ponteiro**, sem copiar o buffer para o heap. Nunca passe um array local que será destruído ao sair da função.
    2. Root CAs também expiram ou mudam (5–20 anos). Preveja atualização via **OTA** ou armazenamento em LittleFS/NVS para rotacionar certificados em campo.

---

## 2. Requisição HTTPS com Bundle de Certificados (`setCACertBundle`)

Quando o ESP32 precisa falar com vários domínios ou CDNs (como Cloudflare ou AWS CloudFront) que alternam entre diferentes CAs, use `setCACertBundle(bundle, size)`.

No **PlatformIO**, embuta o bundle binário gerado pelo `gen_crt_bundle.py` do ESP-IDF:

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
board_build.embed_files =
    certs/x509_crt_bundle
build_flags =
    -DESP32HTTPCLIENT_REQUIRE_VALIDATED_TLS=1
```

Passe os símbolos gerados para o cliente:

```cpp
extern const uint8_t x509_crt_bundle_start[] asm("_binary_certs_x509_crt_bundle_start");
extern const uint8_t x509_crt_bundle_end[]   asm("_binary_certs_x509_crt_bundle_end");

void configureTls(ESP32HTTPClient& client) {
  size_t bundleSize = x509_crt_bundle_end - x509_crt_bundle_start;
  client.setCACertBundle(x509_crt_bundle_start, bundleSize);
  client.requireValidatedTls(true);
}
```

A biblioteca se adapta automaticamente tanto a `setCACertBundle(bundle, size)` (core 3.x) quanto a `setCACertBundle(bundle)` (cores mais antigos).

---

## 3. Requisição HTTPS Sem Certificado (`setInsecure`)

Para testes rápidos locais com certificado autoassinado, é possível desligar a verificação de certificado e hostname com `setInsecure()`:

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
  }

  // APENAS DESENVOLVIMENTO: desativa validação de certificado e hostname!
  client.requireValidatedTls(false);
  client.setInsecure();

  int userId = 0;
  client.get("/todos/1").getBody("userId", &userId);

  if (client.isSuccess()) {
    Serial.printf("HTTPS inseguro OK -> userId: %d\n", userId);
  } else {
    Serial.printf("Erro (%d): %s\n",
                  client.getStatusCode(),
                  client.getErrorMessage().c_str());
  }

  client.end();
}

void loop() {}
```

**Saída Serial Esperada:**

```text
HTTPS inseguro OK -> userId: 1
```

!!! danger "Por que NÃO usar `setInsecure()` em produção"
    `setInsecure()` desliga completamente a verificação do certificado e do hostname. Os dados seguem criptografados, **mas qualquer atacante na rede pode interceptar e modificar o tráfego (ataque Man-in-the-Middle)**, roubando tokens Bearer, API keys e dados de sensores. Sempre que `setInsecure()` ou TLS padrão sem CA é usado, a biblioteca registra um aviso via `log_w`.

### Ativar Bloqueio Fail-Closed no PlatformIO

Para impedir que código em produção faça HTTPS sem validação, ative o modo fail-closed globalmente no `platformio.ini`:

```ini
build_flags =
    -DESP32HTTPCLIENT_REQUIRE_VALIDATED_TLS=1
```

Com essa flag, qualquer chamada `https://` sem `setCACert()` ou `setCACertBundle()` — ou com `setInsecure()` — é recusada antes de abrir o socket, retornando **`HTTPC_ERROR_TLS_NOT_VALIDATED` (`-12`)**.

---

## 4. TLS Mútuo (mTLS) com Certificado de Cliente

Se o servidor exigir autenticação mútua (cliente e servidor apresentam certificados), chame `setClientCert(cert, key)` junto com `setCACert(rootCA)`:

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include "ESP32HTTPClient.h"

const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

static const char* ROOT_CA_PEM =
  "-----BEGIN CERTIFICATE-----\n...\n-----END CERTIFICATE-----\n";
static const char* CLIENT_CERT_PEM =
  "-----BEGIN CERTIFICATE-----\n...\n-----END CERTIFICATE-----\n";
static const char* CLIENT_KEY_PEM =
  "-----BEGIN PRIVATE KEY-----\n...\n-----END PRIVATE KEY-----\n";

ESP32HTTPClient client("https://mtls.example.com");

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
  client.setClientCert(CLIENT_CERT_PEM, CLIENT_KEY_PEM);
  client.requireValidatedTls(true);

  char status[32] = {0};
  client.get("/device/status").getBody("status", status, sizeof(status));

  if (client.isSuccess()) {
    Serial.printf("mTLS OK -> %s\n", status);
  } else {
    Serial.printf("Erro (%d): %s\n",
                  client.getStatusCode(),
                  client.getErrorMessage().c_str());
  }

  client.end();
}

void loop() {}
```

---

## Ciclo de Memória TLS e Keep-Alive

- **HTTP puro (`http://`):** Zero alocação TLS — o cliente seguro só é criado sob demanda quando você configura TLS.
- **Primeiro handshake `https://`:** O mbedTLS aloca **~45 KB** de heap para contextos SSL e buffers TX/RX.
- **Requisições seguintes (Keep-Alive):** A sessão TLS é reutilizada, evitando novos handshakes e alocações extras.
- **Liberando RAM:** Chame `client.end()` após uma rajada de requisições ou antes de entrar em deep sleep para devolver os ~45 KB ao heap.

---

## Erros Comuns de TLS e Diagnóstico

Quando uma chamada HTTPS falha, `client.getErrorMessage()` inclui automaticamente o código hexadecimal do mbedTLS e a dica de `client.getTlsErrorHint()` (também disponível via `ESP32HTTPClient::tlsErrorToHint(tlsError, currentEpoch)`):

| Código mbedTLS / Cliente | Causa | Como Corrigir |
| :--- | :--- | :--- |
| **`-12`** (`HTTPC_ERROR_TLS_NOT_VALIDATED`) | Modo fail-closed bloqueou HTTPS sem Root CA/bundle (ou com `setInsecure()`). | Chame `setCACert()` ou `setCACertBundle()` antes da requisição. |
| **`-0x2700`** (relógio `< 2023`) | Relógio do ESP32 ainda está em 1970 (NTP não sincronizado). | Chame `configTime(0, 0, "pool.ntp.org", "time.nist.gov")` e aguarde `time(nullptr) >= 1672531200`. |
| **`-0x2700`** (relógio ok) | Certificado expirado, Root CA incorreto ou hostname diferente do CN/SAN. | Confira a cadeia com `openssl s_client -showcerts`, use o domínio (não IP bruto) e valide a data de validade. |
| **`-0x2180`, `-0x2200`, `-0x2300`, `-0x2500`, `-0x2600`, `-0x3D00`, `-0x3E80`** | Formato PEM/X.509/chave inválido ou ponteiro descartado. | Confirme cabeçalhos `-----BEGIN/END ...-----`, quebras `\n`, terminador nulo e escopo `static`/`const`. |
| **`-0x7F00`, `-0x2880`, `-0x4D80`, baixo `0x0010`** | Falta de heap durante o handshake TLS (~45 KB necessários). | Chame `client.end()` em clientes ociosos e evite `String`s grandes. |
| **`-0x7780`** | Alerta TLS fatal vindo do servidor. | Verifique se mTLS (`setClientCert`) é exigido, Root CA/hostname ou compatibilidade de cifra/versão TLS. |
| **`-0x7280`, `-0x7880`** | Servidor fechou a conexão durante o handshake. | Confira porta, hostname SNI (domínio em vez de IP) ou certificado mTLS. |
| **`-0x7100`, `-0x7680`** | Servidor exige certificado de cliente (mTLS). | Configure `client.setClientCert(cert, key)`. |
| **`-0x6800`, baixo `0x004C/4E/50`** | Timeout ou reset de socket no handshake. | Cheque sinal WiFi/firewall e aumente o timeout com `setTimeout()`. |
| **baixo `0x0042`, `0x0052`** | Falha de DNS ou conexão TCP antes do handshake TLS. | Verifique hostname, DNS e porta. |

---

## Próximos Passos

- [Tutorial ESP32 JSON Parse](esp32-json-parse.md)
- [Tutorial ESP32 POST JSON](esp32-post-json.md)
- [ESP32 com MCP e APIs de LLM (OpenAI, Ollama e IA Local)](../ai-integrations.md)
- [Instalar ESP32-HTTP-Client](../getting-started/installation.md)
