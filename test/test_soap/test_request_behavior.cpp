#include "test_soap_support.h"

class SoapRequestBehaviorTest : public SOAPFixture {};

TEST_F(SoapRequestBehaviorTest, RetriesAndReportsObservabilityMetrics) {
  HttpClientStub::setResponse(-1, "");
  bool observabilityFired = false;
  client.onObservability([&](const ObservabilityMetrics& metrics) {
    observabilityFired = true;
    EXPECT_GE(metrics.retries, 1);
  });

  client.soap("/retry").retry(1).body("<Ping/>").getBody("Ignored", static_cast<int*>(nullptr));

  EXPECT_TRUE(observabilityFired);
  EXPECT_EQ(client.getStatusCode(), -1);
}

TEST_F(SoapRequestBehaviorTest, MoveConstructorPreservesRequestState) {
  SoapRequest request(&client, "/move", SOAP_1_2);
  request.soapAction("MyAction").body("<Ping/>");

  SoapRequest moved(std::move(request));

  EXPECT_TRUE(request._executed);
  EXPECT_STREQ(moved._soapAction.c_str(), "MyAction");
  EXPECT_EQ(moved._version, SOAP_1_2);
  moved._executed = true;
}

TEST_F(SoapRequestBehaviorTest, InvokesClientSingleArgumentErrorCallback) {
  HttpClientStub::setResponse(404,
                              "<Envelope><Body><Fault><faultcode>404</faultcode><faultstring>Not "
                              "Found</faultstring></Fault></Body></Envelope>");
  int capturedCode = 0;
  client.onError([&](int code) { capturedCode = code; });

  client.soap("/notfound").body("<Req/>");

  EXPECT_EQ(capturedCode, 404);
}

TEST_F(SoapRequestBehaviorTest, InvokesClientAndRequestCallbacksOnSuccess) {
  HttpClientStub::setResponse(200, "<Envelope><Body><R>OK</R></Body></Envelope>");
  bool clientSuccessFired = false;
  bool clientResponseFired = false;
  bool requestSuccessFired = false;
  bool requestResponseFired = false;

  client.onSuccess([&](int) { clientSuccessFired = true; });
  client.onResponse([&](int) { clientResponseFired = true; });
  client.soap("/test").body("<Req/>").onSuccess([&](int) { requestSuccessFired = true; }).onResponse([&](int) {
    requestResponseFired = true;
  });

  EXPECT_TRUE(clientSuccessFired);
  EXPECT_TRUE(clientResponseFired);
  EXPECT_TRUE(requestSuccessFired);
  EXPECT_TRUE(requestResponseFired);
}

TEST_F(SoapRequestBehaviorTest, ExecuteWithNullClientIsSafe) {
  SoapRequest request(nullptr, "/null");

  request.execute();

  EXPECT_TRUE(request._executed);
}

TEST_F(SoapRequestBehaviorTest, NormalizesQuotedSoap11ActionAndTrimsFaultRole) {
  HttpClientStub::setResponse(500,
                              "<Envelope><Body><Fault><Role>  testRole  "
                              "</Role><faultcode>Client</faultcode><faultstring>Err</faultstring><ns:Data>123</"
                              "ns:Data></Fault></Body></Envelope>");
  SoapFault fault;
  int namespacedData = 0;

  client.soap("/quotedAction")
      .soapAction("\"http://action/quoted\"")
      .version(SOAP_1_1)
      .getFault(&fault)
      .getBody("ns:Data", &namespacedData);

  ASSERT_TRUE(fault.matched);
  EXPECT_STREQ(fault.faultActor.c_str(), "testRole");
  EXPECT_EQ(namespacedData, 123);
  ASSERT_FALSE(HttpClientStub::lastHeaders.empty());
  EXPECT_EQ(HttpClientStub::lastHeaders.back().first, "SOAPAction");
  EXPECT_EQ(HttpClientStub::lastHeaders.back().second, "\"http://action/quoted\"");
}

TEST_F(SoapRequestBehaviorTest, DoesNotDoubleQuoteSoap12Action) {
  HttpClientStub::setResponse(200, "<r/>");

  client.soap("/soap12Quoted").version(SOAP_1_2).soapAction("\"urn:customAction\"");

  ASSERT_FALSE(HttpClientStub::lastHeaders.empty());
  EXPECT_CONTAINS(HttpClientStub::lastHeaders.back().second, "action=\"urn:customAction\"");
}

TEST_F(SoapRequestBehaviorTest, RetriesRequestWithPathParameter) {
  HttpClientStub::queueResponse(-1, "");
  HttpClientStub::queueResponse(200, "<Envelope><Body><Res>OK</Res></Body></Envelope>");
  client.setHeader("X-Client-Soap", "HeaderVal");
  String result;

  client.soap("/{resPath}")
      .version(SOAP_1_1)
      .soapAction("urn:unquotedAction")
      .path("{resPath}", "actualPath")
      .retry(1)
      .getBody("Res", &result);

  EXPECT_STREQ(result.c_str(), "OK");
  EXPECT_EQ(HttpClientStub::requestCount, 2);
  EXPECT_EQ(HttpClientStub::lastUrl, url("/actualPath"));
}

TEST_F(SoapRequestBehaviorTest, RetriesWithAlreadyQuotedSoap11Action) {
  HttpClientStub::queueResponse(-1, "");
  HttpClientStub::queueResponse(200, "<Envelope><Body><Res>OKQuoted</Res></Body></Envelope>");
  String result;

  client.soap("/soap11QuotedRetry")
      .version(SOAP_1_1)
      .soapAction("\"urn:alreadyQuoted\"")
      .retry(1)
      .getBody("Res", &result);

  EXPECT_STREQ(result.c_str(), "OKQuoted");
  EXPECT_EQ(HttpClientStub::requestCount, 2);
}

TEST_F(SoapRequestBehaviorTest, AcceptsRawEnvelopeAsArduinoString) {
  HttpClientStub::setResponse(200, "<r/>");
  String rawEnvelope = "<CustomRawEnvelope/>";

  client.soap("/rawString").rawEnvelope(rawEnvelope);

  EXPECT_EQ(HttpClientStub::lastPayload, "<CustomRawEnvelope/>");
}
