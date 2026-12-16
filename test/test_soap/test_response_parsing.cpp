#include "test_soap_support.h"

class SoapResponseParsingTest : public SOAPFixture {};

TEST_F(SoapResponseParsingTest, ParsesXmlBindingsAndCapturesRawXml) {
  const std::string xml =
      "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
      "<!-- This is a sample response -->\n"
      "<soapenv:Envelope xmlns:soapenv=\"http://schemas.xmlsoap.org/soap/envelope/\" "
      "xmlns:ws=\"http://ws.example.com\">\n"
      "  <soapenv:Header>\n"
      "    <ws:TransactionId>TX-987654</ws:TransactionId>\n"
      "  </soapenv:Header>\n"
      "  <soapenv:Body>\n"
      "    <ws:GetDataResponse>\n"
      "      <ws:Count>150</ws:Count>\n"
      "      <ws:Timestamp>1726900000</ws:Timestamp>\n"
      "      <ws:Ratio>3.14159</ws:Ratio>\n"
      "      <ws:Active>true</ws:Active>\n"
      "      <ws:Name>ESP32-Node</ws:Name>\n"
      "      <ws:Data><![CDATA[Raw <embedded> & unescaped data]]></ws:Data>\n"
      "      <ws:Escaped>Entities &amp; &lt;brackets&gt; &quot;quotes&quot; &apos;apos&apos; &#65;</ws:Escaped>\n"
      "      <ws:EmptyTag/>\n"
      "    </ws:GetDataResponse>\n"
      "  </soapenv:Body>\n"
      "</soapenv:Envelope>";

  StringStream stream(xml);
  BufferedStreamReader reader(&stream);
  int count = 0;
  long timestamp = 0;
  float ratio = 0.0f;
  bool active = false;
  char name[32] = {0};
  String transactionId;
  String cdata;
  String escaped;
  String emptyValue = "initial";
  std::vector<ResponseBinding> bindings = {
      {"Count", &count, TYPE_INT, 0},
      {"Timestamp", &timestamp, TYPE_LONG, 0},
      {"Ratio", &ratio, TYPE_FLOAT, 0},
      {"Active", &active, TYPE_BOOL, 0},
      {"Name", name, TYPE_STRING, sizeof(name)},
      {"Header.TransactionId", &transactionId, TYPE_ARDUINO_STRING, 0},
      {"Data", &cdata, TYPE_ARDUINO_STRING, 0},
      {"Escaped", &escaped, TYPE_ARDUINO_STRING, 0},
      {"EmptyTag", &emptyValue, TYPE_ARDUINO_STRING, 0},
  };
  SoapFault fault;
  String rawXml;

  SoapRequest::parseXmlWithBindings(reader, bindings, &fault, &rawXml);

  EXPECT_EQ(count, 150) << "integer XML element is parsed";
  EXPECT_EQ(timestamp, 1726900000L) << "long XML element is parsed";
  EXPECT_NEAR(ratio, 3.14159, 0.0001) << "float XML element is parsed";
  EXPECT_TRUE(active) << "boolean XML element is parsed";
  EXPECT_STREQ(name, "ESP32-Node") << "character array XML element is parsed";
  EXPECT_STREQ(transactionId.c_str(), "TX-987654") << "SOAP header XML element is parsed";
  EXPECT_STREQ(cdata.c_str(), "Raw <embedded> & unescaped data") << "CDATA content is parsed";
  EXPECT_STREQ(escaped.c_str(), "Entities & <brackets> \"quotes\" 'apos' A")
      << "XML entities are decoded";
  EXPECT_STREQ(emptyValue.c_str(), "") << "empty XML element maps to an empty string";
  EXPECT_FALSE(fault.matched) << "valid XML without a fault is not marked as a fault";
  EXPECT_GT(rawXml.length(), 100u) << "raw XML response is captured";
}

TEST_F(SoapResponseParsingTest, ParsesSoap11FaultAndInvokesCallbacks) {
  const std::string faultXml =
      "<soap:Envelope xmlns:soap=\"http://schemas.xmlsoap.org/soap/envelope/\">"
      "<soap:Body><soap:Fault>"
      "<faultcode>soap:Server</faultcode>"
      "<faultstring>Internal error processing request</faultstring>"
      "<faultactor>http://example.com/order-service</faultactor>"
      "<detail>Database connection timeout</detail>"
      "</soap:Fault></soap:Body></soap:Envelope>";
  HttpClientStub::setResponse(500, faultXml);

  SoapFault fault;
  bool faultCallbackFired = false;
  bool errorCallbackFired = false;
  int errorCode = 0;

  client.soap("/ws")
      .soapAction("DoFail")
      .body("<Fail/>")
      .getFault(&fault)
      .onFault([&](const SoapFault& callbackFault) {
        faultCallbackFired = true;
        EXPECT_STREQ(callbackFault.faultCode.c_str(), "soap:Server") << "fault callback receives the SOAP 1.1 code";
        EXPECT_STREQ(callbackFault.faultString.c_str(), "Internal error processing request")
            << "fault callback receives the SOAP 1.1 message";
      })
      .onError([&](int code, const char*) {
        errorCallbackFired = true;
        errorCode = code;
      });

  EXPECT_TRUE(fault.matched) << "SOAP 1.1 fault is detected";
  EXPECT_STREQ(fault.faultCode.c_str(), "soap:Server") << "SOAP 1.1 fault code is parsed";
  EXPECT_STREQ(fault.faultString.c_str(), "Internal error processing request") << "SOAP 1.1 fault message is parsed";
  EXPECT_STREQ(fault.faultActor.c_str(), "http://example.com/order-service") << "SOAP 1.1 fault actor is parsed";
  EXPECT_STREQ(fault.detail.c_str(), "Database connection timeout") << "SOAP 1.1 fault detail is parsed";
  EXPECT_TRUE(faultCallbackFired) << "SOAP fault callback is invoked";
  EXPECT_TRUE(errorCallbackFired) << "HTTP error callback is invoked for the fault status";
  EXPECT_EQ(errorCode, 500) << "error callback receives the HTTP status";
}

TEST_F(SoapResponseParsingTest, ParsesSoap12FaultAndInvokesCallback) {
  const std::string faultXml =
      "<env:Envelope xmlns:env=\"http://www.w3.org/2003/05/soap-envelope\" "
      "xmlns:rpc=\"http://www.w3.org/2003/05/soap-rpc\">"
      "<env:Body><env:Fault>"
      "<env:Code><env:Value>env:Sender</env:Value></env:Code>"
      "<env:Reason><env:Text xml:lang=\"en-US\">Invalid argument supplied</env:Text></env:Reason>"
      "<env:Node>http://example.com/node1</env:Node>"
      "<env:Role>http://example.com/role1</env:Role>"
      "<env:Detail>Parameter 'id' cannot be negative</env:Detail>"
      "</env:Fault></env:Body></env:Envelope>";
  HttpClientStub::setResponse(500, faultXml);

  SoapFault fault;
  bool callbackFired = false;
  client.soap("/v2").version(SOAP_1_2).body("<GetItem id=\"-1\"/>").getFault(&fault).onFault([&](const SoapFault&) {
    callbackFired = true;
  });

  EXPECT_TRUE(fault.matched) << "SOAP 1.2 fault is detected";
  EXPECT_STREQ(fault.faultCode.c_str(), "env:Sender") << "SOAP 1.2 fault code is parsed";
  EXPECT_STREQ(fault.faultString.c_str(), "Invalid argument supplied") << "SOAP 1.2 fault message is parsed";
  EXPECT_STREQ(fault.faultActor.c_str(), "http://example.com/node1") << "SOAP 1.2 fault node is parsed";
  EXPECT_STREQ(fault.detail.c_str(), "Parameter 'id' cannot be negative") << "SOAP 1.2 fault detail is parsed";
  EXPECT_TRUE(callbackFired) << "SOAP 1.2 fault callback is invoked";
}

TEST_F(SoapResponseParsingTest, ForwardsAuthenticationAndParsesResponseHeaders) {
  HttpClientStub::setResponse(200, "<Envelope><Body><Res>1</Res></Body></Envelope>");
  HttpClientStub::setResponseHeaders({{"X-Server-Id", "srv-42"}});
  client.basic("admin", "secret123");
  client.apiKey("X-API-Key", "api-val-99");
  client.cookie("session", "xyz");

  int result = 0;
  String serverId;
  client.soap("/secure").body("<Req/>").getBody("Res", &result).getHeader("X-Server-Id", &serverId);

  bool foundAuth = false;
  bool foundApiKey = false;
  bool foundCookie = false;
  for (const auto& header : HttpClientStub::lastHeaders) {
    if (header.first == "Authorization" && header.second == "Basic YWRtaW46c2VjcmV0MTIz") foundAuth = true;
    if (header.first == "X-API-Key" && header.second == "api-val-99") foundApiKey = true;
    if (header.first == "Cookie" && header.second == "session=xyz") foundCookie = true;
  }

  EXPECT_TRUE(foundAuth) << "basic credentials are forwarded in the Authorization header";
  EXPECT_TRUE(foundApiKey) << "API key is forwarded in the configured header";
  EXPECT_TRUE(foundCookie) << "configured cookie is forwarded";
  EXPECT_EQ(result, 1) << "SOAP response body is parsed alongside headers";
  EXPECT_STREQ(serverId.c_str(), "srv-42") << "response header is parsed";
}

TEST_F(SoapResponseParsingTest, ParsesAllResponseHeaderTypes) {
  HttpClientStub::setResponse(200, "<Envelope><Body><Val>42</Val></Body></Envelope>");
  HttpClientStub::setResponseHeaders({{"X-Int", "10"},
                                      {"X-Long", "999999"},
                                      {"X-Float", "12.34"},
                                      {"X-Double", "56.789"},
                                      {"X-Bool", "true"},
                                      {"X-Char", "TestChar"}});

  int intHeader = 0;
  long longHeader = 0;
  float floatHeader = 0.0f;
  double doubleHeader = 0.0;
  bool boolHeader = false;
  char charHeader[16] = {0};
  client.soap("/headers")
      .body("<Ping/>")
      .getHeader("X-Int", &intHeader)
      .getHeader("X-Long", &longHeader)
      .getHeader("X-Float", &floatHeader)
      .getHeader("X-Double", &doubleHeader)
      .getHeader("X-Bool", &boolHeader)
      .getHeader("X-Char", charHeader);

  EXPECT_EQ(intHeader, 10) << "integer response header is parsed";
  EXPECT_EQ(longHeader, 999999L) << "long response header is parsed";
  EXPECT_NEAR(floatHeader, 12.34, 0.01) << "float response header is parsed";
  EXPECT_NEAR(doubleHeader, 56.789, 0.001) << "double response header is parsed";
  EXPECT_TRUE(boolHeader) << "boolean response header is parsed";
  EXPECT_STREQ(charHeader, "TestChar") << "character array response header is parsed";
}

TEST_F(SoapResponseParsingTest, ParsesCdataAndNumericEntities) {
  HttpClientStub::setResponse(200,
                              "<Envelope><Body><Data><![CDATA[embedded ] and ]] "
                              "bracket]]></Data><Hex>&#x42;</Hex><Dec>&#67;</Dec></Body></Envelope>");
  String data;
  String hex;
  String decimal;

  client.soap("/edge")
      .headerXml("<SampleHeader/>")
      .body("<SampleBody/>")
      .getBody("Data", &data)
      .getBody("Hex", &hex)
      .getBody("Dec", &decimal);

  EXPECT_STREQ(data.c_str(), "embedded ] and ]] bracket") << "CDATA terminator-like content is preserved";
  EXPECT_STREQ(hex.c_str(), "B") << "hexadecimal XML character reference is decoded";
  EXPECT_STREQ(decimal.c_str(), "C") << "decimal XML character reference is decoded";
}

TEST_F(SoapResponseParsingTest, ParsesPrimitiveBindingsAndCapturesRawResponse) {
  HttpClientStub::setResponse(
      200,
      "<?xml version=\"1.0\" encoding=\"UTF-8\"?><!DOCTYPE doc SYSTEM "
      "\"test.dtd\"><Envelope><Body><Flag>true</Flag><Count>123456789</Count></Body></Envelope>");
  bool flag = false;
  long count = 0;
  String rawXml;

  client.soap("/moreEdge")
      .setVersion(SOAP_1_1)
      .timeout(2500)
      .onError(static_cast<HttpResponseCallback>(nullptr))
      .getBody("Flag", &flag)
      .getBody("Count", &count)
      .getRawResponse(&rawXml);

  EXPECT_TRUE(flag) << "boolean XML binding is parsed";
  EXPECT_EQ(count, 123456789L) << "long XML binding is parsed";
  EXPECT_GT(rawXml.length(), 0u) << "raw XML response is captured";
  EXPECT_EQ(HttpClientStub::lastTimeout, 2500) << "configured request timeout is applied";
}
