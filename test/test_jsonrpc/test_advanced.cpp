#include "test_jsonrpc_support.h"

class JsonRpcAdvancedTest : public JsonRpcFixture {};

TEST_F(JsonRpcAdvancedTest, ForwardsHeadersAndAuthenticationAndParsesResponseHeaders) {
  HttpClientStub::setResponse(200, R"({"jsonrpc":"2.0","result":"ok","id":1})");
  HttpClientStub::setResponseHeaders({{"X-Rate-Limit", "100"}, {"Server", "TestRPC/1.0"}});
  client.bearer("my-secret-jwt-token");
  client.cookie("session_id", "sess9876");

  int rateLimit = 0;
  String server;
  auto request = client.jsonRpc("/rpc");
  request.method("getData")
      .id(1)
      .header("X-Client-App", "ESP32-Device")
      .getHeader("X-Rate-Limit", &rateLimit)
      .getHeader("Server", &server)
      .execute();

  bool foundAuthorization = false;
  bool foundCookie = false;
  bool foundCustom = false;
  bool foundContentType = false;
  for (const auto& header : HttpClientStub::lastHeaders) {
    if (header.first == "Authorization" && header.second == "Bearer my-secret-jwt-token") foundAuthorization = true;
    if (header.first == "Cookie" && header.second == "session_id=sess9876") foundCookie = true;
    if (header.first == "X-Client-App" && header.second == "ESP32-Device") foundCustom = true;
    if (header.first == "Content-Type" && header.second == "application/json") foundContentType = true;
  }

  EXPECT_TRUE(foundAuthorization) << "bearer token is forwarded in the Authorization header";
  EXPECT_TRUE(foundCookie) << "configured cookie is forwarded";
  EXPECT_TRUE(foundCustom) << "custom request header is forwarded";
  EXPECT_TRUE(foundContentType) << "JSON-RPC content type is sent";
  EXPECT_EQ(rateLimit, 100) << "response rate-limit header is parsed";
  EXPECT_STREQ(server.c_str(), "TestRPC/1.0") << "response Server header is parsed";
}

TEST_F(JsonRpcAdvancedTest, RetriesRequestAndReportsObservability) {
  HttpClientStub::queueResponse(-1, "");
  HttpClientStub::queueResponse(200, R"({"jsonrpc":"2.0","result":"success","id":1})");
  client.setMaxRetry(2);
  bool observabilityFired = false;
  client.onObservability([&](const ObservabilityMetrics& metrics) {
    observabilityFired = true;
    EXPECT_EQ(metrics.retries, 1) << "observability reports the single retry";
    EXPECT_GT(metrics.txBytes, 0u) << "observability reports transmitted bytes";
  });
  String result;

  client.jsonRpc("/rpc").method("testRetry").id(1).getResult(&result);

  EXPECT_TRUE(observabilityFired) << "observability callback runs after the retried request";
  EXPECT_STREQ(result.c_str(), "success") << "retry returns the successful response";
  EXPECT_EQ(HttpClientStub::requestCount, 2) << "request is attempted once and retried once";
}

TEST_F(JsonRpcAdvancedTest, MoveConstructorPreservesRequestAndExecutesMovedRequest) {
  HttpClientStub::setResponse(200, R"({"jsonrpc":"2.0","result":555,"id":1})");
  int result = 0;
  {
    auto original = client.jsonRpc("/rpc");
    original.method("testMove").id(1).getResult(&result);
    JsonRpcRequest moved(std::move(original));
    EXPECT_TRUE(original._executed) << "moving a request marks the original as executed";
    EXPECT_FALSE(moved._executed) << "moved request remains ready for execution";
  }

  EXPECT_EQ(result, 555) << "moved request executes and parses its result";
}

TEST_F(JsonRpcAdvancedTest, SupportsClientAliasesAndResponseMetadata) {
  HttpClientStub::setResponse(200, R"({"jsonrpc":"2.0","result":"pong","id":88})");
  String version;
  int responseId = 0;
  String result;
  auto request = client.jsonrpc("/rpc");
  request.method("ping").id(88).getResult(&result).getId(&responseId).getJsonRpcVersion(&version).execute();

  EXPECT_STREQ(result.c_str(), "pong") << "client alias parses the JSON-RPC result";
  EXPECT_EQ(responseId, 88) << "response ID output binding is populated";
  EXPECT_STREQ(version.c_str(), "2.0") << "JSON-RPC version output binding is populated";
  EXPECT_STREQ(request.getResponseId().c_str(), "88") << "request exposes the response ID";
  EXPECT_STREQ(request.getJsonRpcVersion().c_str(), "2.0") << "request exposes the response version";
}

TEST_F(JsonRpcAdvancedTest, SupportsCustomPort) {
  ESP32HTTPClient clientWithPort("http://example.com/api/v1", 8080);
  HttpClientStub::setResponse(200, R"({"jsonrpc":"2.0","result":true,"id":1})");
  clientWithPort.jsonRpc("/rpc").method("ping").id(1).execute();

  EXPECT_CONTAINS(HttpClientStub::lastUrl, ":8080/api/v1/rpc") << "custom port is included in the request URL";
}

TEST_F(JsonRpcAdvancedTest, DestructorAutoExecutes) {
  HttpClientStub::reset();
  HttpClientStub::setResponse(200, R"({"jsonrpc":"2.0","result":"auto","id":7})");
  {
    auto request = client.jsonRpc("/auto");
    request.method("autoExec").id(7);
  }
  EXPECT_CONTAINS(HttpClientStub::lastUrl, "/auto") << "destructor executes the request at its configured path";
  EXPECT_EQ(HttpClientStub::lastMethod, "POST") << "JSON-RPC request uses POST";
}

TEST_F(JsonRpcAdvancedTest, ParsesNegativeNullAndMismatchedResponseIds) {
  // Negative IDs in responses
  HttpClientStub::setResponse(200, R"({"jsonrpc":"2.0","result":10,"id":-42})");
  long negativeId = 0;
  client.jsonRpc("/rpc").method("test").getId(&negativeId).execute();
  EXPECT_EQ(negativeId, -42L) << "negative response ID is parsed";

  // Null id in response
  HttpClientStub::reset();
  HttpClientStub::setResponse(200, R"({"jsonrpc":"2.0","result":20,"id":null})");
  String nullId;
  client.jsonRpc("/rpc").method("test").getId(&nullId).execute();
  EXPECT_STREQ(nullId.c_str(), "null") << "null response ID is preserved";

  // Response ID parsed correctly when different from request
  HttpClientStub::reset();
  HttpClientStub::setResponse(200, R"({"jsonrpc":"2.0","result":"ok","id":99})");
  auto request = client.jsonRpc("/rpc");
  request.method("test").id(1).execute();
  EXPECT_STREQ(request.getResponseId().c_str(), "99") << "response ID is parsed independently of request ID";
}

TEST_F(JsonRpcAdvancedTest, HandlesMalformedAndMissingResponseFields) {
  // Malformed JSON responses
  HttpClientStub::setResponse(200, "not-a-json-object");
  bool errorCalled = false;
  client.jsonRpc("/rpc").method("test").onError([&](int, const char*) { errorCalled = true; }).execute();
  EXPECT_TRUE(errorCalled) << "malformed JSON invokes the request error callback";

  // Missing result and error in JSON response
  HttpClientStub::reset();
  HttpClientStub::setResponse(200, R"({"jsonrpc":"2.0","id":1})");
  auto request = client.jsonRpc("/rpc");
  request.method("test").id(1).execute();
  EXPECT_FALSE(request.hasJsonRpcError()) << "missing error field does not produce a JSON-RPC error";

  // Primitive error data (number, boolean)
  HttpClientStub::reset();
  HttpClientStub::setResponse(
      200, R"({"jsonrpc":"2.0","error":{"code":-32000,"message":"Server error","data":12345},"id":1})");
  auto errorRequest = client.jsonRpc("/rpc");
  errorRequest.method("test").id(1).execute();
  EXPECT_STREQ(errorRequest.getErrorData().c_str(), "12345") << "primitive error data is converted to text";
}

TEST_F(JsonRpcAdvancedTest, SupportsNullIdAndRawParameters) {
  HttpClientStub::setResponse(200, R"({"jsonrpc":"2.0","result":true,"id":null})");
  String rawValue = R"({"rawVal":1})";
  client.jsonRpc("/rpc").method("nullIdTest").nullId().rawParam(rawValue).rawParam("namedRaw", rawValue).execute();

  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"id\":null") << "nullId emits a null request ID";
  EXPECT_CONTAINS(HttpClientStub::lastPayload, "{\"rawVal\":1}") << "raw parameters are emitted without quoting";
}

TEST_F(JsonRpcAdvancedTest, FormatsNumericPathAndQueryParameters) {
  HttpClientStub::setResponse(200, R"({"jsonrpc":"2.0","result":true,"id":1})");
  const int intValue = 1;
  const long longValue = 3;
  const unsigned long unsignedLongValue = 4;
  const float floatValue = 7.5f;
  const double doubleValue = 8.5;

  client.jsonRpc("/rpc/{i}/{l}/{ul}/{f}/{d}")
      .method("paramTest")
      .path("i", intValue)
      .path("l", longValue)
      .path("ul", unsignedLongValue)
      .path("f", floatValue)
      .path("d", doubleValue)
      .queryParam("qi", intValue)
      .queryParam("ql", longValue)
      .queryParam("qul", unsignedLongValue)
      .queryParam("qf", floatValue)
      .queryParam("qd", doubleValue)
      .execute();

  EXPECT_CONTAINS(HttpClientStub::lastUrl, "/rpc/1/3/4/") << "numeric path parameters are formatted";
  EXPECT_CONTAINS(HttpClientStub::lastUrl, "qi=1") << "integer query parameter is formatted";
  EXPECT_CONTAINS(HttpClientStub::lastUrl, "qul=4") << "unsigned query parameter is formatted";
}

TEST_F(JsonRpcAdvancedTest, CapturesRawScalarResultsAlongsideBindings) {
  HttpClientStub::setResponse(200, R"({"jsonrpc":"2.0","result":"hello raw","id":1})");
  String rawStringResult;
  String boundStringResult;
  client.jsonRpc("/rpc")
      .method("rawResultTest")
      .id(1)
      .getRawResult(&rawStringResult)
      .getResult(&boundStringResult)
      .execute();
  EXPECT_STREQ(rawStringResult.c_str(), "\"hello raw\"") << "raw string result retains JSON quotes";
  EXPECT_STREQ(boundStringResult.c_str(), "hello raw") << "typed string result is decoded";

  HttpClientStub::reset();
  HttpClientStub::setResponse(200, R"({"jsonrpc":"2.0","result":8888,"id":1})");
  String rawNumberResult;
  int boundNumber = 0;
  client.jsonRpc("/rpc")
      .method("rawResultNumTest")
      .id(1)
      .getRawResult(&rawNumberResult)
      .getResult(&boundNumber)
      .execute();
  EXPECT_STREQ(rawNumberResult.c_str(), "8888") << "raw numeric result retains its JSON representation";
  EXPECT_EQ(boundNumber, 8888) << "typed numeric result is decoded";
}
