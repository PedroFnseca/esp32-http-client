#include "test_jsonrpc_support.h"

class JsonRpcResponseParsingTest : public JsonRpcFixture {};

TEST_F(JsonRpcResponseParsingTest, ParsesPrimitiveResultTypes) {
  // Int result
  HttpClientStub::setResponse(200, R"({"jsonrpc":"2.0","result":42,"id":1})");
  int intResult = 0;
  client.jsonRpc("/rpc").method("getInt").id(1).getResult(&intResult);
  EXPECT_EQ(intResult, 42) << "integer result is parsed";

  // String result
  HttpClientStub::reset();
  HttpClientStub::setResponse(200, R"({"jsonrpc":"2.0","result":"hello world","id":2})");
  String stringResult;
  char bufferResult[32] = {0};
  client.jsonRpc("/rpc").method("getStr").id(2).getResult(&stringResult).getResult(bufferResult);
  EXPECT_STREQ(stringResult.c_str(), "hello world") << "String result binding is parsed";
  EXPECT_STREQ(bufferResult, "hello world") << "character buffer result binding is parsed";

  // Boolean result
  HttpClientStub::reset();
  HttpClientStub::setResponse(200, R"({"jsonrpc":"2.0","result":true,"id":3})");
  bool boolResult = false;
  client.jsonRpc("/rpc").method("getBool").id(3).getResult(&boolResult);
  EXPECT_TRUE(boolResult) << "boolean result is parsed";

  // Float & Double result
  HttpClientStub::reset();
  HttpClientStub::setResponse(200, R"({"jsonrpc":"2.0","result":3.14159,"id":4})");
  float floatResult = 0.0f;
  double doubleResult = 0.0;
  client.jsonRpc("/rpc").method("getNum").id(4).getResult(&floatResult).getResult(&doubleResult);
  EXPECT_NEAR(floatResult, 3.14159f, 0.001) << "float result is parsed";
  EXPECT_NEAR(doubleResult, 3.14159, 0.0001) << "double result is parsed";

  // Long result
  HttpClientStub::reset();
  HttpClientStub::setResponse(200, R"({"jsonrpc":"2.0","result":2147483647,"id":5})");
  long longResult = 0;
  client.jsonRpc("/rpc").method("getLong").id(5).getResult(&longResult);
  EXPECT_EQ(longResult, 2147483647L) << "long result is parsed";
}

TEST_F(JsonRpcResponseParsingTest, ParsesNestedObjectResult) {
  HttpClientStub::setResponse(
      200, R"({"jsonrpc":"2.0","result":{"temperature":24.5,"unit":"C","sensor":{"id":"s1","active":true}},"id":1})");
  float temperature = 0.0f;
  String unit;
  String sensorId;
  bool active = false;

  client.jsonRpc("/rpc")
      .method("getSensorData")
      .id(1)
      .getResult("temperature", &temperature)
      .getResult("unit", &unit)
      .getResult("sensor.id", &sensorId)
      .getResult("sensor.active", &active)
      .execute();

  EXPECT_NEAR(temperature, 24.5f, 0.01) << "nested temperature field is parsed";
  EXPECT_STREQ(unit.c_str(), "C") << "unit field is parsed";
  EXPECT_STREQ(sensorId.c_str(), "s1") << "nested sensor ID is parsed";
  EXPECT_TRUE(active) << "nested boolean field is parsed";
}

TEST_F(JsonRpcResponseParsingTest, ParsesArrayResultElements) {
  HttpClientStub::setResponse(200, R"({"jsonrpc":"2.0","result":[100,200,300],"id":1})");
  int first = 0;
  int second = 0;
  int third = 0;

  client.jsonRpc("/rpc")
      .method("getPoints")
      .id(1)
      .getResult("[0]", &first)
      .getResult("[1]", &second)
      .getResult("[2]", &third);

  EXPECT_EQ(first, 100) << "first array result is parsed";
  EXPECT_EQ(second, 200) << "second array result is parsed";
  EXPECT_EQ(third, 300) << "third array result is parsed";
}

TEST_F(JsonRpcResponseParsingTest, SerializesAndDeserializesMappedStructs) {
  HttpClientStub::setResponse(
      200, R"({"jsonrpc":"2.0","result":{"battery":92,"temperature":22.8,"online":true,"firmware":"v1.2.0"},"id":10})");
  DeviceStatus input{85, 25.1f, true, "v1.1.0"};
  DeviceStatus output{0, 0.0f, false, ""};
  auto request = client.jsonRpc("/rpc");
  request.method("syncStatus").id(10).params(input);

  String payload = request.buildRequestBody();
  EXPECT_CONTAINS(payload.str(), "\"battery\":85") << "mapped battery field is serialized";
  EXPECT_CONTAINS(payload.str(), "\"online\":true") << "mapped online field is serialized";
  EXPECT_CONTAINS(payload.str(), "\"firmware\":\"v1.1.0\"") << "mapped firmware field is serialized";

  request.getResult(&output).execute();

  EXPECT_EQ(output.battery, 92) << "mapped battery field is deserialized";
  EXPECT_NEAR(output.temperature, 22.8f, 0.01) << "mapped temperature field is deserialized";
  EXPECT_TRUE(output.online) << "mapped online field is deserialized";
  EXPECT_STREQ(output.firmware.c_str(), "v1.2.0") << "mapped firmware field is deserialized";
}

TEST_F(JsonRpcResponseParsingTest, CapturesRawResultAndWholeResponse) {
  const std::string fullResponse = R"({"jsonrpc":"2.0","result":{"nested":{"value":123}},"id":1})";
  HttpClientStub::setResponse(200, fullResponse);
  String rawResult;
  String rawResponse;

  client.jsonRpc("/rpc").method("getData").id(1).getRawResult(&rawResult).getRawResponse(&rawResponse);

  EXPECT_CONTAINS(rawResult.str(), "\"nested\":{\"value\":123}") << "raw result preserves nested JSON";
  EXPECT_STREQ(rawResponse.c_str(), fullResponse.c_str()) << "raw response preserves the complete response body";
}

TEST_F(JsonRpcResponseParsingTest, ParsesLargeResponseWithoutBufferingUnmappedFields) {
  std::string largeJson = R"({"jsonrpc":"2.0","result":{"field_a":")";
  largeJson.append(2000, 'X');
  largeJson += R"(","target_num":777},"id":1})";
  HttpClientStub::setResponse(200, largeJson);
  int target = 0;

  client.jsonRpc("/rpc").method("large").id(1).getResult("target_num", &target);

  EXPECT_EQ(target, 777) << "mapped field is parsed from a large response";
}

TEST_F(JsonRpcResponseParsingTest, ParsesResultBindingsAndResponseHeadersOfAllTypes) {
  HttpClientStub::setResponseHeaders({{"X-Custom-Float", "12.34"},
                                      {"X-Custom-Double", "56.78"},
                                      {"X-Custom-Bool", "true"},
                                      {"X-Custom-Long", "987654"},
                                      {"X-Custom-Char", "abcde"}});
  HttpClientStub::setResponse(
      200,
      R"({"jsonrpc":"2.0","result":{"lVal":123456789,"iVal":98765,"dVal":45.67,"cStr":"my-result","bVal":true},"id":99999999})");

  long longResult = 0;
  int intResult = 0;
  double doubleResult = 0.0;
  char charResult[32] = {0};
  long rpcIdLong = 0;
  String rpcIdString;
  float headerFloat = 0.0f;
  double headerDouble = 0.0;
  bool headerBool = false;
  long headerLong = 0;
  char headerChar[16] = {0};

  auto request = client.jsonRpc("/rpc");
  request.method("testTypes")
      .getResult("lVal", &longResult)
      .getResult("iVal", &intResult)
      .getResult("dVal", &doubleResult)
      .getResult("cStr", charResult, sizeof(charResult))
      .getId(&rpcIdLong)
      .getId(&rpcIdString)
      .getHeader("X-Custom-Float", &headerFloat)
      .getHeader("X-Custom-Double", &headerDouble)
      .getHeader("X-Custom-Bool", &headerBool)
      .getHeader("X-Custom-Long", &headerLong)
      .getHeader("X-Custom-Char", headerChar, sizeof(headerChar))
      .execute();

  EXPECT_EQ(longResult, 123456789L) << "long result binding is parsed";
  EXPECT_EQ(intResult, 98765) << "integer result binding is parsed";
  EXPECT_NEAR(doubleResult, 45.67, 0.01) << "double result binding is parsed";
  EXPECT_STREQ(charResult, "my-result") << "character buffer result binding is parsed";
  EXPECT_EQ(rpcIdLong, 99999999L) << "response ID is parsed into a long";
  EXPECT_STREQ(rpcIdString.c_str(), "99999999") << "response ID is parsed into a String";
  EXPECT_EQ(request.getResponseIdInt(), 99999999) << "request exposes the response ID as an integer";

  EXPECT_NEAR(headerFloat, 12.34f, 0.01) << "float response header is parsed";
  EXPECT_NEAR(headerDouble, 56.78, 0.01) << "double response header is parsed";
  EXPECT_TRUE(headerBool) << "boolean response header is parsed";
  EXPECT_EQ(headerLong, 987654L) << "long response header is parsed";
  EXPECT_STREQ(headerChar, "abcde") << "character buffer response header is parsed";
  EXPECT_EQ(request.getStatusCode(), 200) << "request exposes the HTTP status code";

  HttpClientStub::reset();
  HttpClientStub::setResponse(200, R"({"jsonrpc":"2.0","result":1234567,"id":1})");
  long rootLong = 0;
  client.jsonRpc("/rpc").method("test").getResult(&rootLong).execute();
  EXPECT_EQ(rootLong, 1234567L) << "root-level long result is parsed";

  HttpClientStub::reset();
  HttpClientStub::setResponse(200, R"({"jsonrpc":"2.0","result":true,"id":1})");
  bool rootBool = false;
  client.jsonRpc("/rpc").method("test").getResult(&rootBool).execute();
  EXPECT_TRUE(rootBool) << "root-level boolean result is parsed";

  HttpClientStub::reset();
  HttpClientStub::setResponse(200, R"({"jsonrpc":"2.0","result":12.3456,"id":1})");
  double rootDouble = 0.0;
  client.jsonRpc("/rpc").method("test").getResult(&rootDouble).execute();
  EXPECT_NEAR(rootDouble, 12.3456, 0.001) << "root-level double result is parsed";
}
