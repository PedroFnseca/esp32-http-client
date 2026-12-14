#include "test_soap_support.h"

class SoapRequestBehaviorTest : public SOAPFixture {};

TEST_F(SoapRequestBehaviorTest, RetriesAndReportsObservabilityMetrics) {
  HttpClientStub::setResponse(-1, "");
  bool observabilityFired = false;
  client.onObservability([&](const ObservabilityMetrics& metrics) {
    observabilityFired = true;
    EXPECT_GE(metrics.retries, 1) << "observability reports the retry attempt";
  });

  client.soap("/retry").retry(1).body("<Ping/>").getBody("Ignored", static_cast<int*>(nullptr));

  EXPECT_TRUE(observabilityFired) << "observability callback runs after the request";
  EXPECT_EQ(client.getStatusCode(), -1) << "client exposes the connection failure status";
}

TEST_F(SoapRequestBehaviorTest, MoveConstructorPreservesRequestState) {
  SoapRequest request(&client, "/move", SOAP_1_2);
  request.soapAction("MyAction").body("<Ping/>");

  SoapRequest moved(std::move(request));

  EXPECT_TRUE(request._executed) << "moving the request marks the original as executed";
  EXPECT_STREQ(moved._soapAction.c_str(), "MyAction") << "moved request preserves its SOAP action";
  EXPECT_EQ(moved._version, SOAP_1_2) << "moved request preserves its SOAP version";
  moved._executed = true;
}

TEST_F(SoapRequestBehaviorTest, InvokesClientSingleArgumentErrorCallback) {
  HttpClientStub::setResponse(404,
                              "<Envelope><Body><Fault><faultcode>404</faultcode><faultstring>Not "
                              "Found</faultstring></Fault></Body></Envelope>");
  int capturedCode = 0;
  client.onError([&](int code) { capturedCode = code; });

  client.soap("/notfound").body("<Req/>");

  EXPECT_EQ(capturedCode, 404) << "client error callback receives the HTTP status";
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

  EXPECT_TRUE(clientSuccessFired) << "client success callback is invoked";
  EXPECT_TRUE(clientResponseFired) << "client response callback is invoked";
  EXPECT_TRUE(requestSuccessFired) << "request success callback is invoked";
  EXPECT_TRUE(requestResponseFired) << "request response callback is invoked";
}

TEST_F(SoapRequestBehaviorTest, ExecuteWithNullClientIsSafe) {
  SoapRequest request(nullptr, "/null");

  request.execute();

  EXPECT_TRUE(request._executed) << "request with a null client is marked executed safely";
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
  EXPECT_STREQ(fault.faultActor.c_str(), "testRole") << "whitespace is trimmed from the SOAP fault role";
  EXPECT_EQ(namespacedData, 123) << "namespaced fault data is parsed";
  ASSERT_FALSE(HttpClientStub::lastHeaders.empty()) << "SOAP request includes headers";
  EXPECT_EQ(HttpClientStub::lastHeaders.back().first, "SOAPAction") << "SOAP 1.1 uses the SOAPAction header";
  EXPECT_EQ(HttpClientStub::lastHeaders.back().second, "\"http://action/quoted\"")
      << "quoted SOAP 1.1 action is normalized";
}

TEST_F(SoapRequestBehaviorTest, DoesNotDoubleQuoteSoap12Action) {
  HttpClientStub::setResponse(200, "<r/>");

  client.soap("/soap12Quoted").version(SOAP_1_2).soapAction("\"urn:customAction\"");

  ASSERT_FALSE(HttpClientStub::lastHeaders.empty()) << "SOAP request includes headers";
  EXPECT_CONTAINS(HttpClientStub::lastHeaders.back().second, "action=\"urn:customAction\"")
      << "SOAP 1.2 action remains quoted exactly once";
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

  EXPECT_STREQ(result.c_str(), "OK") << "retried request returns the expected SOAP body";
  EXPECT_EQ(HttpClientStub::requestCount, 2) << "request is attempted once and retried once";
  EXPECT_EQ(HttpClientStub::lastUrl, url("/actualPath")) << "path parameter is resolved for the request";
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

  EXPECT_STREQ(result.c_str(), "OKQuoted") << "request succeeds with an already quoted SOAP action";
  EXPECT_EQ(HttpClientStub::requestCount, 2) << "request is attempted once and retried once";
}

TEST_F(SoapRequestBehaviorTest, AcceptsRawEnvelopeAsArduinoString) {
  HttpClientStub::setResponse(200, "<r/>");
  String rawEnvelope = "<CustomRawEnvelope/>";

  client.soap("/rawString").rawEnvelope(rawEnvelope);

  EXPECT_EQ(HttpClientStub::lastPayload, "<CustomRawEnvelope/>") << "raw envelope is sent unchanged";
}
