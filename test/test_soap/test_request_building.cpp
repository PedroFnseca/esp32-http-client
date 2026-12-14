#include "test_soap_support.h"

class SoapRequestBuildingTest : public SOAPFixture {};

TEST_F(SoapRequestBuildingTest, Soap11FormatsEnvelopeAndHeaders) {
  HttpClientStub::setResponse(
      200,
      "<soap:Envelope "
      "xmlns:soap=\"http://schemas.xmlsoap.org/soap/envelope/\"><soap:Body><GetPriceResponse><Price>99.95</Price></"
      "GetPriceResponse></soap:Body></soap:Envelope>");
  float price = 0.0f;

  client.soap("/ws")
      .soapAction("http://example.org/GetPrice")
      .body("<m:GetPrice xmlns:m=\"http://example.org\"><m:Item>ESP32</m:Item></m:GetPrice>")
      .getBody("Price", &price);

  EXPECT_EQ(HttpClientStub::lastMethod, "POST");
  EXPECT_EQ(HttpClientStub::lastUrl, url("/ws"));
  EXPECT_EQ(HttpClientStub::lastPayload,
            "<?xml version=\"1.0\" encoding=\"utf-8\"?><soap:Envelope "
            "xmlns:soap=\"http://schemas.xmlsoap.org/soap/envelope/\" "
            "xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\" "
            "xmlns:xsd=\"http://www.w3.org/2001/XMLSchema\"><soap:Body><m:GetPrice "
            "xmlns:m=\"http://example.org\"><m:Item>ESP32</m:Item></m:GetPrice></soap:Body></soap:Envelope>");
  EXPECT_NEAR(price, 99.95, 0.01);

  bool foundContentType = false;
  bool foundSoapAction = false;
  for (const auto& header : HttpClientStub::lastHeaders) {
    if (header.first == "Content-Type" && header.second == "text/xml; charset=utf-8") foundContentType = true;
    if (header.first == "SOAPAction" && header.second == "\"http://example.org/GetPrice\"") foundSoapAction = true;
  }
  EXPECT_TRUE(foundContentType);
  EXPECT_TRUE(foundSoapAction);
}

TEST_F(SoapRequestBuildingTest, Soap11IncludesHeaderAndFormatsEmptyAction) {
  HttpClientStub::setResponse(200, "<Envelope><Body><Result>OK</Result></Body></Envelope>");
  char result[16] = {0};

  client.soap("/service").headerXml("<Auth><Token>12345</Token></Auth>").body("<Ping/>").getBody("Result", result);

  bool foundEmptyAction = false;
  for (const auto& header : HttpClientStub::lastHeaders) {
    if (header.first == "SOAPAction" && header.second == "\"\"") foundEmptyAction = true;
  }

  EXPECT_TRUE(foundEmptyAction);
  EXPECT_CONTAINS(HttpClientStub::lastPayload, "<soap:Header><Auth><Token>12345</Token></Auth></soap:Header>");
  EXPECT_STREQ(result, "OK");
}

TEST_F(SoapRequestBuildingTest, Soap12FormatsEnvelopeAndActionParameter) {
  HttpClientStub::setResponse(
      200,
      "<soap12:Envelope "
      "xmlns:soap12=\"http://www.w3.org/2003/05/soap-envelope\"><soap12:Body><GetPriceResponse><Price>149.50</Price></"
      "GetPriceResponse></soap12:Body></soap12:Envelope>");
  double price = 0.0;

  client.soap("/ws")
      .version(SOAP_1_2)
      .action("http://example.org/GetPrice")
      .body("<m:GetPrice xmlns:m=\"http://example.org\"><m:Item>ESP32-S3</m:Item></m:GetPrice>")
      .getBody("Price", &price);

  EXPECT_EQ(HttpClientStub::lastPayload,
            "<?xml version=\"1.0\" encoding=\"utf-8\"?><soap12:Envelope "
            "xmlns:soap12=\"http://www.w3.org/2003/05/soap-envelope\" "
            "xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\" "
            "xmlns:xsd=\"http://www.w3.org/2001/XMLSchema\"><soap12:Body><m:GetPrice "
            "xmlns:m=\"http://example.org\"><m:Item>ESP32-S3</m:Item></m:GetPrice></soap12:Body></soap12:Envelope>");
  EXPECT_NEAR(price, 149.50, 0.01);

  bool foundContentType = false;
  bool foundSoapAction = false;
  for (const auto& header : HttpClientStub::lastHeaders) {
    if (header.first == "Content-Type" &&
        header.second == "application/soap+xml; charset=utf-8; action=\"http://example.org/GetPrice\"") {
      foundContentType = true;
    }
    if (header.first == "SOAPAction") foundSoapAction = true;
  }
  EXPECT_TRUE(foundContentType);
  EXPECT_FALSE(foundSoapAction);
}

TEST_F(SoapRequestBuildingTest, Soap12IncludesHeaderAndOmitsEmptyActionParameter) {
  HttpClientStub::setResponse(200,
                              "<soap12:Envelope "
                              "xmlns:soap12=\"http://www.w3.org/2003/05/soap-envelope\"><soap12:Body><Status>Online</"
                              "Status></soap12:Body></soap12:Envelope>");
  client.setSoapVersion(SOAP_1_2);
  String status;

  client.soap("/v2").headerXml("<Sec>key</Sec>").body("<Check/>").getBody("Status", &status);

  bool foundContentType = false;
  for (const auto& header : HttpClientStub::lastHeaders) {
    if (header.first == "Content-Type" && header.second == "application/soap+xml; charset=utf-8") {
      foundContentType = true;
    }
  }
  EXPECT_EQ(client.getSoapVersion(), SOAP_1_2);
  EXPECT_TRUE(foundContentType);
  EXPECT_CONTAINS(HttpClientStub::lastPayload, "<soap12:Header><Sec>key</Sec></soap12:Header>");
  EXPECT_STREQ(status.c_str(), "Online");
}

TEST_F(SoapRequestBuildingTest, SendsRawEnvelopeUnchanged) {
  HttpClientStub::setResponse(200, "<r><val>42</val></r>");
  int value = 0;

  client.soap("/custom")
      .rawEnvelope("<CustomEnvelope><CustomBody>123</CustomBody></CustomEnvelope>")
      .getBody("val", &value);

  EXPECT_EQ(HttpClientStub::lastPayload, "<CustomEnvelope><CustomBody>123</CustomBody></CustomEnvelope>");
  EXPECT_EQ(value, 42);
}

TEST_F(SoapRequestBuildingTest, ResolvesPathAndQueryParameters) {
  HttpClientStub::setResponse(200, "<Envelope><Body><Data>10</Data></Body></Envelope>");
  int data = 0;

  client.soap("/services/{serviceId}/endpoint")
      .path("serviceId", 456)
      .query("tenant", "acme")
      .query("debug", true)
      .body("<Fetch/>")
      .getBody("Data", &data);

  EXPECT_EQ(HttpClientStub::lastUrl, url("/services/456/endpoint?tenant=acme&debug=true"));
  EXPECT_EQ(data, 10);
}

TEST_F(SoapRequestBuildingTest, SupportsCustomPortWithBasePathAndWithoutPath) {
  HttpClientStub::setResponse(200, "<Envelope><Body><R>1</R></Body></Envelope>");
  ESP32HTTPClient customClient("http://test.com/ws", 8080);
  int result = 0;
  customClient.soap("/action").body("<P/>").getBody("R", &result);
  EXPECT_EQ(HttpClientStub::lastUrl, "http://test.com:8080/ws/action");
  EXPECT_EQ(result, 1);

  HttpClientStub::reset();
  HttpClientStub::setResponse(200, "<r/>");
  ESP32HTTPClient portOnlyClient("http://example.com", 8080);
  portOnlyClient.soap().execute();
  EXPECT_EQ(HttpClientStub::lastUrl, "http://example.com:8080");
}
