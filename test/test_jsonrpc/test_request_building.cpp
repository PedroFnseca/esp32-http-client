#include "test_jsonrpc_support.h"

class JsonRpcRequestBuildingTest : public JsonRpcFixture {};

TEST_F(JsonRpcRequestBuildingTest, BuildsAndSendsBasicRequest) {
  HttpClientStub::setResponse(200, R"({"jsonrpc":"2.0","result":"ok","id":1})");
  auto request = client.jsonRpc("/rpc");
  request.method("ping").id(1);

  String payload = request.buildRequestBody();
  EXPECT_CONTAINS(payload.str(), "\"jsonrpc\":\"2.0\"") << "request includes the JSON-RPC version";
  EXPECT_CONTAINS(payload.str(), "\"method\":\"ping\"") << "request includes the method name";
  EXPECT_CONTAINS(payload.str(), "\"id\":1") << "request includes the numeric ID";

  request.execute();
  EXPECT_EQ(HttpClientStub::lastUrl, "https://example.com/rpc") << "request targets the configured endpoint";
  EXPECT_EQ(HttpClientStub::lastMethod, "POST") << "JSON-RPC request uses POST";
  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"method\":\"ping\"") << "sent payload contains the method";
}

TEST_F(JsonRpcRequestBuildingTest, SerializesPositionalParameters) {
  auto request = client.jsonRpc("/rpc");
  request.method("subtract").id(1).param(42).param(23);
  String payload = request.buildRequestBody();
  suppressAutoExecution(request);
  EXPECT_CONTAINS(payload.str(), "\"params\":[42,23]") << "positional parameters are serialized as an array";

  auto typedRequest = client.jsonRpc("/rpc");
  typedRequest.method("testTypes")
      .id(2)
      .positionalParam("hello")
      .positionalParam(true)
      .positionalParam(static_cast<long>(123456789))
      .positionalParam(3.14f);
  payload = typedRequest.buildRequestBody();
  suppressAutoExecution(typedRequest);
  EXPECT_CONTAINS(payload.str(), "\"params\":[\"hello\",true,123456789,3.14")
      << "typed positional parameters preserve their JSON types";
}

TEST_F(JsonRpcRequestBuildingTest, SerializesNamedParameters) {
  auto request = client.jsonRpc("/rpc");
  request.method("subtract").id(1).param("subtrahend", 23).param("minuend", 42);
  String payload = request.buildRequestBody();
  suppressAutoExecution(request);
  EXPECT_CONTAINS(payload.str(), "\"params\":{") << "named parameters are serialized as an object";
  EXPECT_CONTAINS(payload.str(), "\"subtrahend\":23") << "first named parameter is serialized";
  EXPECT_CONTAINS(payload.str(), "\"minuend\":42") << "second named parameter is serialized";

  auto typedRequest = client.jsonRpc("/rpc");
  typedRequest.method("config")
      .id(2)
      .namedParam("host", "iot.local")
      .namedParam("enabled", false)
      .namedParam("port", 8080);
  payload = typedRequest.buildRequestBody();
  suppressAutoExecution(typedRequest);
  EXPECT_CONTAINS(payload.str(), "\"host\":\"iot.local\"") << "string named parameter is serialized";
  EXPECT_CONTAINS(payload.str(), "\"enabled\":false") << "boolean named parameter is serialized";
  EXPECT_CONTAINS(payload.str(), "\"port\":8080") << "numeric named parameter is serialized";
}

TEST_F(JsonRpcRequestBuildingTest, SupportsNumericStringNullAndAutomaticIds) {
  auto numericRequest = client.jsonRpc();
  numericRequest.method("test").id(999);
  EXPECT_CONTAINS(std::string(numericRequest.buildRequestBody().c_str()), "\"id\":999")
      << "numeric request ID is serialized as a number";
  EXPECT_EQ(numericRequest.getRequestIdInt(), 999) << "numeric request ID is available as an integer";
  EXPECT_STREQ(numericRequest.getRequestId().c_str(), "999") << "numeric request ID is available as text";
  suppressAutoExecution(numericRequest);

  auto stringRequest = client.jsonRpc();
  stringRequest.method("test").id("uuid-1234");
  EXPECT_CONTAINS(std::string(stringRequest.buildRequestBody().c_str()), "\"id\":\"uuid-1234\"")
      << "string request ID is serialized as a string";
  EXPECT_STREQ(stringRequest.getRequestId().c_str(), "uuid-1234") << "string request ID is available";
  suppressAutoExecution(stringRequest);

  auto nullRequest = client.jsonRpc();
  nullRequest.method("test").nullId();
  EXPECT_CONTAINS(std::string(nullRequest.buildRequestBody().c_str()), "\"id\":null")
      << "null request ID is serialized as null";
  EXPECT_STREQ(nullRequest.getRequestId().c_str(), "null") << "null request ID is available as text";
  suppressAutoExecution(nullRequest);

  auto automaticRequest = client.jsonRpc();
  automaticRequest.method("test");
  EXPECT_TRUE(automaticRequest.hasRequestId()) << "request receives an automatic ID";
  EXPECT_GT(automaticRequest.getRequestIdInt(), 0) << "automatically generated ID is positive";
  suppressAutoExecution(automaticRequest);
}

TEST_F(JsonRpcRequestBuildingTest, SendsNotificationsWithoutRequestId) {
  HttpClientStub::setResponse(204, "");
  auto request = client.jsonRpc("/rpc");
  request.method("updateStatus").asNotification().param("status", "idle");

  EXPECT_TRUE(request.isNotification()) << "notification mode is enabled";
  String payload = request.buildRequestBody();
  EXPECT_CONTAINS(payload.str(), "\"method\":\"updateStatus\"") << "notification includes the method";
  EXPECT_EQ(payload.indexOf("\"id\""), -1) << "notification omits the request ID";

  bool successFired = false;
  request.onSuccess([&](int code) {
    successFired = true;
    EXPECT_EQ(code, 204) << "notification success callback receives the HTTP status";
  });
  request.execute();

  EXPECT_TRUE(successFired) << "notification invokes the success callback";
  EXPECT_TRUE(request.isSuccess()) << "successful notification is marked successful";
  EXPECT_FALSE(request.hasError()) << "successful notification has no error";
}

TEST_F(JsonRpcRequestBuildingTest, SupportsScalarAndRawParameterOverloads) {
  HttpClientStub::setResponse(200, R"({"jsonrpc":"2.0","result":true,"id":100})");
  {
    auto request = client.jsonRpc("/rpc");
    String methodName = "allPositional";
    request.method(methodName);
    EXPECT_STREQ(request.getMethod().c_str(), "allPositional") << "String method overload stores the method name";

    String stringParam = "hello";
    request.param(stringParam)
        .param(123u)
        .param(456ul)
        .param(789ll)
        .param(999ull)
        .param(2.718f)
        .param(3.14159)
        .rawParam("{\"nested\":1}")
        .rawParam(String("[1,2,3]"))
        .id(100L)
        .contentType("application/json-rpc")
        .timeout(2500)
        .maxRetry(2)
        .retry(3)
        .execute();

    EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"method\":\"allPositional\"") << "method is sent";
    EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"hello\"") << "String positional parameter is serialized";
    EXPECT_CONTAINS(HttpClientStub::lastPayload, "123") << "unsigned positional parameter is serialized";
    EXPECT_CONTAINS(HttpClientStub::lastPayload, "456") << "unsigned long positional parameter is serialized";
    EXPECT_CONTAINS(HttpClientStub::lastPayload, "789") << "long long positional parameter is serialized";
    EXPECT_CONTAINS(HttpClientStub::lastPayload, "999") << "unsigned long long positional parameter is serialized";
    EXPECT_CONTAINS(HttpClientStub::lastPayload, "{\"nested\":1}") << "raw object parameter is not quoted";
    EXPECT_CONTAINS(HttpClientStub::lastPayload, "[1,2,3]") << "raw array parameter is not quoted";
    EXPECT_EQ(HttpClientStub::lastTimeout, 2500) << "configured request timeout is applied";
  }

  HttpClientStub::reset();
  HttpClientStub::setResponse(200, R"({"jsonrpc":"2.0","result":true,"id":"req-str"})");
  {
    auto request = client.jsonRpc("/rpc");
    request.method("allNamed")
        .param("strK", String("strV"))
        .param("uIntK", 10u)
        .param("lK", 20L)
        .param("ulK", 30ul)
        .param("llK", 40ll)
        .param("ullK", 50ull)
        .param("fK", 1.5f)
        .param("dK", 2.5)
        .rawParam("rawK1", "{\"x\":1}")
        .rawParam("rawK2", String("[true]"))
        .id(String("req-str"))
        .execute();

    EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"strK\":\"strV\"") << "String named parameter is serialized";
    EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"uIntK\":10") << "unsigned named parameter is serialized";
    EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"lK\":20") << "long named parameter is serialized";
    EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"ulK\":30") << "unsigned long named parameter is serialized";
    EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"llK\":40") << "long long named parameter is serialized";
    EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"ullK\":50")
        << "unsigned long long named parameter is serialized";
    EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"rawK1\":{\"x\":1}") << "raw object named parameter is not quoted";
    EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"rawK2\":[true]") << "raw array named parameter is not quoted";
    EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"id\":\"req-str\"") << "string request ID is sent";
  }
}

TEST_F(JsonRpcRequestBuildingTest, SupportsRawParamsAndNotifications) {
  HttpClientStub::setResponse(200, R"({"jsonrpc":"2.0","result":null})");
  auto request = client.jsonRpc("/rpc");
  request.method("rawTest").rawParams("{\"custom\":\"param\"}").notification(true);

  request.execute();

  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"params\":{\"custom\":\"param\"}")
      << "raw params object is included in the payload";
  EXPECT_EQ(HttpClientStub::lastPayload.find("\"id\":"), std::string::npos)
      << "notification payload omits the request ID";
}

TEST_F(JsonRpcRequestBuildingTest, EscapesControlCharactersInStringParameters) {
  HttpClientStub::setResponse(200, R"({"jsonrpc":"2.0","result":true,"id":1})");
  String input = "a\"b\\c\bd\fe\nf\rg\th\x1f";

  client.jsonRpc("/rpc").method("escTest").param(input).id(1).execute();

  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\\\"b\\\\c\\bd\\fe\\nf\\rg\\th\\u001f")
      << "string parameter control characters are escaped in JSON";
}

TEST_F(JsonRpcRequestBuildingTest, ResolvesPathAndQueryParameters) {
  client.jsonRpc("/api/{version}/rpc").path("version", "v2").queryParam("apiKey", "key_abc").method("ping").id(1);

  EXPECT_EQ(HttpClientStub::lastUrl, "https://example.com/api/v2/rpc?apiKey=key_abc")
      << "path and query parameters are resolved in the request URL";
}
