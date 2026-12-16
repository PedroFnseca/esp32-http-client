#include "test_graphql_support.h"

class GraphQLAdvancedTest : public GraphQLFixture {};

TEST_F(GraphQLAdvancedTest, ForwardsAuthenticationCookiesAndCustomHeaders) {
  client.bearer("secret-token-123");
  client.cookie("session", "abcxyz");

  client.graphql("/graphql").header("X-Client-Id", "esp32-node").query("{ ok }");

  bool foundAuthorization = false;
  bool foundCookie = false;
  bool foundCustomHeader = false;
  for (const auto& header : HttpClientStub::lastHeaders) {
    if (header.first == "Authorization" && header.second == "Bearer secret-token-123") foundAuthorization = true;
    if (header.first == "Cookie" && header.second == "session=abcxyz") foundCookie = true;
    if (header.first == "X-Client-Id" && header.second == "esp32-node") foundCustomHeader = true;
  }

  EXPECT_TRUE(foundAuthorization) << "bearer token is forwarded in the Authorization header";
  EXPECT_TRUE(foundCookie) << "configured cookie is forwarded";
  EXPECT_TRUE(foundCustomHeader) << "custom request header is forwarded";
}

TEST_F(GraphQLAdvancedTest, MoveConstructorPreservesRequestState) {
  GraphQLRequest request(&client, "/graphql", HTTP_POST_METHOD);
  request.query("query { foo }").operationName("FooOp");

  GraphQLRequest moved(std::move(request));

  EXPECT_TRUE(request._executed) << "moving the request marks the original as executed";
  EXPECT_STREQ(moved._document.c_str(), "query { foo }") << "moved request preserves its document";
  EXPECT_STREQ(moved._operationName.c_str(), "FooOp") << "moved request preserves its operation name";
  moved._executed = true;
}

TEST_F(GraphQLAdvancedTest, EscapesQuerySpecialCharacters) {
  client.graphql("/graphql").query("query { field(text: \"\b\f\n\r\t\\ \x01\") }");
  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\\b\\f\\n\\r\\t\\\\") << "query control characters are escaped";
}

TEST_F(GraphQLAdvancedTest, RetriesAfterConnectionFailure) {
  HttpClientStub::reset();
  HttpClientStub::queueResponse(-1, "");
  HttpClientStub::queueResponse(200, R"({"data":{"items":[1,2,3]}})");
  String query = "query TestQ { items }";
  String mutation = "mutation TestM { items }";
  int firstItem = 0;
  client.graphql("/graphql").query(query).mutation(mutation).retry(1).getData("items.0", &firstItem);
  EXPECT_EQ(firstItem, 1) << "retried request returns the expected first item";
  EXPECT_EQ(HttpClientStub::requestCount, 2) << "request is attempted once and retried once";
}

TEST_F(GraphQLAdvancedTest, NormalizesPathsAndEscapesJsonStrings) {
  EXPECT_STREQ(GraphQLRequest::normalizeDataPath("").c_str(), "data") << "empty data path defaults to data";
  EXPECT_STREQ(GraphQLRequest::normalizeDataPath("data").c_str(), "data") << "data root path remains unchanged";
  EXPECT_STREQ(GraphQLRequest::normalizeDataPath("data.user").c_str(), "data.user")
      << "nested data path remains unchanged";
  EXPECT_NE(GraphQLRequest::escapeJsonString("a\"b\\c\n\r\t").indexOf("\\\""), -1)
      << "embedded quote is escaped in JSON";
}

TEST_F(GraphQLAdvancedTest, BuildsGetUrlWithPathVariablesAndCustomPort) {
  client.setPort(8080);
  HttpClientStub::setResponse(200, R"({"data":{"val":42}})");
  int value = 0;

  client.graphqlGet("/graphql/{entity}")
      .path("entity", "items")
      .queryParam("flag", true)
      .rawVariables(R"({"raw":1})")
      .onError([](int) {})
      .getData("val", &value)
      .execute();

  EXPECT_EQ(value, 42) << "GET response data is bound";
  EXPECT_CONTAINS(HttpClientStub::lastUrl, ":8080/graphql/items") << "custom port and path variable appear in URL";
  EXPECT_CONTAINS(HttpClientStub::lastUrl, "variables=%7B%22raw%22%3A1%7D") << "raw variables are URL encoded";

  HttpClientStub::reset();
  HttpClientStub::setResponse(200, R"({"data":{"ok":true}})");
  client.graphqlGet("/search").variable("filter", "active").execute();
  EXPECT_CONTAINS(HttpClientStub::lastUrl, "variables=") << "single variable is included in GET URL";
}

TEST_F(GraphQLAdvancedTest, BuildsPostUrlWithPathAndQueryParameters) {
  client.setPort(9090);
  HttpClientStub::setResponse(200, R"({"data":{"res":1}})");

  client.graphql("/{entity}")
      .path("{entity}", "users")
      .queryParam("active", true)
      .queryParam("limit", 10)
      .onError([](int) {})
      .execute();

  EXPECT_CONTAINS(HttpClientStub::lastUrl, ":9090/users?active=true&limit=10")
      << "custom port, path, and query parameters appear in POST URL";
}

TEST_F(GraphQLAdvancedTest, SkipsUnmappedFieldsWhileParsingData) {
  HttpClientStub::setResponse(
      200,
      R"({"ignoredObj":{"k":"v\"esc\""},"ignoredArr":[1,2],"ignoredStr":"val\"esc\"","ignoredNum":42,"data":{"user":{"id":100}}})");
  int id = 0;

  client.graphql("/graphql").query("{ user { id } }").getData("user.id", &id);

  EXPECT_EQ(id, 100) << "mapped data is parsed while unmapped fields are skipped";
}

TEST_F(GraphQLAdvancedTest, CapturesRawResponseAndDataAlongsideBindings) {
  HttpClientStub::setResponse(200, R"({"data":{"user":{"id":100}}})");
  String rawResponse;
  int id = 0;
  client.graphql("/graphql").query("{ user { id } }").getRawResponse(&rawResponse).getData("user.id", &id);

  EXPECT_EQ(id, 100) << "data binding works alongside raw response capture";
  EXPECT_NE(rawResponse.indexOf(R"({"user":{"id":100}})"), -1) << "raw response contains the data object";

  HttpClientStub::reset();
  HttpClientStub::setResponse(200, R"({"data":{"user":{"id":100}}})");
  String rawResponseWithData;
  String rawData;
  client.graphql("/graphql").query("{ user { id } }").getRawResponse(&rawResponseWithData).getRawData(&rawData);
  EXPECT_NE(rawData.indexOf(R"({"user":{"id":100}})"), -1) << "raw data contains the complete data object";

  HttpClientStub::reset();
  HttpClientStub::setResponse(200, R"({"data":null})");
  String rawNullResponse;
  String rawNullData;
  client.graphql("/graphql").query("{ data }").getRawResponse(&rawNullResponse).getRawData(&rawNullData);
  EXPECT_STREQ(rawNullData.c_str(), "null") << "null data is captured as raw JSON";

  HttpClientStub::reset();
  HttpClientStub::setResponse(200, R"({"data":{"user":{"id":200}}})");
  String rawDataOnly;
  int rawDataId = 0;
  client.graphql("/graphql").query("{ user { id } }").getRawData(&rawDataOnly).getData("user.id", &rawDataId);
  EXPECT_EQ(rawDataId, 200) << "data binding works when only raw data is captured";
  EXPECT_NE(rawDataOnly.indexOf("\"id\":200"), -1) << "raw data contains the bound field";
}

TEST_F(GraphQLAdvancedTest, BindsDataFromArrays) {
  HttpClientStub::setResponse(200, R"({"data":[{"id":10},{"id":20}]})");
  int firstId = 0;

  client.graphql("/graphql").query("{ users { id } }").getData("0.id", &firstId);

  EXPECT_EQ(firstId, 10) << "data is bound from the first array element";
}

TEST_F(GraphQLAdvancedTest, ParsesErrorsWithUnknownFields) {
  HttpClientStub::setResponse(
      200,
      R"({"errors":[{"message":"err","unknownProp":{"x":1},"locations":[{"line":10,"column":5,"extra":true}],"path":["users",0,"name",false],"extensions":{"code":"BAD_REQ","details":{"sub":1}}}]})");
  std::vector<GraphQLError> errors;

  client.graphql("/graphql").query("{ test }").onGraphQLError([&](const std::vector<GraphQLError>& parsedErrors) {
    errors = parsedErrors;
  });

  ASSERT_EQ(errors.size(), 1u);
  EXPECT_STREQ(errors[0].message.c_str(), "err") << "error message is parsed despite unknown fields";
  ASSERT_EQ(errors[0].path.size(), 4u);
  EXPECT_STREQ(errors[0].path[1].c_str(), "0") << "numeric path component is converted to text";
}

TEST_F(GraphQLAdvancedTest, ParsesMultipartResponseWithUnknownFields) {
  HttpClientStub::setResponseHeaders({{"Content-Type", "multipart/mixed; boundary=graphql"}});
  HttpClientStub::setResponse(
      200,
      "--graphql\r\n"
      "Content-Type: application/json\r\n\r\n"
      R"({"hasNext":false,"errors":[{"message":"stream error"}],"unknownTop":123,"incremental":[{"path":"invalid","data":123,"errors":[{"message":"inc error"}],"unknownSub":true}]})"
      "\r\n--graphql--\r\n");
  std::vector<GraphQLIncrementalPayload> payloads;

  client.graphql("/graphql").query("{ streamQuery }").onIncremental([&](const GraphQLIncrementalPayload& payload) {
    payloads.push_back(payload);
  });

  EXPECT_FALSE(payloads.empty()) << "multipart response produces an incremental payload";
}

TEST_F(GraphQLAdvancedTest, ExecutesRequestWhenRequestIsDestroyed) {
  HttpClientStub::setResponse(200, R"({"data":{"ok":true}})");
  {
    auto request = client.graphql("/auto_single");
    request.query("{ test }");
  }

  EXPECT_EQ(HttpClientStub::lastUrl, url("/auto_single")) << "request is executed on destruction";
}

TEST_F(GraphQLAdvancedTest, SupportsCustomPortWithBaseUrlSubpathForGetAndPost) {
  ESP32HTTPClient clientWithSubpath("https://api.example.com/api/v1", 8080);
  HttpClientStub::setResponse(200, R"({"data":{"ok":true}})");
  clientWithSubpath.graphqlGet("/get").execute();
  EXPECT_CONTAINS(HttpClientStub::lastUrl, "api.example.com:8080/api/v1/get")
      << "GET uses the configured port and base path";

  HttpClientStub::reset();
  HttpClientStub::setResponse(200, R"({"data":{"ok":true}})");
  clientWithSubpath.graphqlPost("/post").execute();
  EXPECT_CONTAINS(HttpClientStub::lastUrl, "api.example.com:8080/api/v1/post")
      << "POST uses the configured port and base path";
}

TEST_F(GraphQLAdvancedTest, IgnoresMalformedErrorAndMultipartFieldsSafely) {
  // Non-array errors handling
  HttpClientStub::setResponse(200, R"({"errors":"not-an-array"})");
  client.graphql("/graphql").query("{ test }").execute();

  // Invalid types in parseSingleError (non-string message, non-array locations, non-array path, non-object extensions)
  HttpClientStub::reset();
  HttpClientStub::setResponse(
      200, R"({"errors":[{"message":123,"locations":"invalid","path":"invalid","extensions":"invalid"}]})");
  client.graphql("/graphql").query("{ test }").execute();

  // Escaped key in JSON response
  HttpClientStub::reset();
  HttpClientStub::setResponse(200, R"({"\\"esc\\"key":123,"data":{"ok":true}})");
  client.graphql("/graphql").query("{ test }").execute();

  // Multipart streaming variations (preamble, non-object data, non-array incremental, empty part)
  HttpClientStub::reset();
  HttpClientStub::setResponseHeaders({{"Content-Type", "multipart/mixed; boundary=graphql"}});
  HttpClientStub::setResponse(
      200,
      "preamble\r\n"
      "--graphql\r\n"
      "Content-Type: application/json\r\n\r\n"
      R"(   {"data":"not-an-object","incremental":"not-an-array","errors":[{"message":"err"}],"hasNext":false})"
      "\r\n--graphql\r\n"
      "Content-Type: application/json\r\n\r\n"
      "\r\n--graphql--\r\n");
  int dummyBinding = 0;
  client.graphql("/graphql").query("{ stream }").getData("custom", &dummyBinding).execute();
}
