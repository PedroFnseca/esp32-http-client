#include "test_graphql_support.h"

class GraphQLRequestOptionsTest : public GraphQLFixture {};

TEST_F(GraphQLRequestOptionsTest, SerializesVariablesAndMapsInputStructs) {
  HttpClientStub::setResponse(200, R"({"data":{"ok":true}})");
  bool ok = false;
  GraphQLUserInput input{"Charlie", 28};

  client.graphql("/graphql")
      .query("query Test($id: Int!, $active: Boolean!, $rate: Float!, $input: UserInput!) { test }")
      .variable("id", 42)
      .variable("active", true)
      .variable("rate", 3.14f)
      .variable("input", input)
      .getData("ok", &ok);

  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"id\":42") << "integer variable is serialized";
  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"active\":true") << "boolean variable is serialized";
  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"rate\":3.14") << "float variable is serialized";
  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"input\":{\"name\":\"Charlie\",\"age\":28}")
      << "input struct variable is serialized";
  EXPECT_TRUE(ok) << "response data is bound";
}

TEST_F(GraphQLRequestOptionsTest, SelectsOperationByName) {
  HttpClientStub::setResponse(200, R"({"data":{"secondOp":"Success"}})");
  String result;

  client.graphql("/graphql")
      .document("query FirstOp { firstOp } query SecondOp { secondOp }")
      .operationName("SecondOp")
      .getData("secondOp", &result);

  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"operationName\":\"SecondOp\"")
      << "request selects the requested operation";
  EXPECT_STREQ(result.c_str(), "Success") << "selected operation response is parsed";
}

TEST_F(GraphQLRequestOptionsTest, UsesCustomGraphQLResponseMediaType) {
  HttpClientStub::setResponseHeaders({{"Content-Type", "application/graphql-response+json"}});
  HttpClientStub::setResponse(200, R"({"data":{"status":"Negotiated"}})");
  String status;

  client.graphql("/graphql").accept("application/graphql-response+json").query("{ status }").getData("status", &status);

  bool foundAccept = false;
  for (const auto& header : HttpClientStub::lastHeaders) {
    if (header.first == "Accept" && header.second == "application/graphql-response+json") {
      foundAccept = true;
    }
  }

  EXPECT_TRUE(foundAccept) << "custom GraphQL response media type is sent in Accept";
  EXPECT_STREQ(status.c_str(), "Negotiated") << "response is parsed with the custom media type";
}

TEST_F(GraphQLRequestOptionsTest, MapsResponseDataToStruct) {
  HttpClientStub::setResponse(200, R"({"data":{"user":{"id":555,"name":"Elena","email":"elena@example.com"}}})");
  GraphQLUserResult user{0, "", ""};

  client.graphql("/graphql").query("{ user { id name email } }").getData("user", &user);

  EXPECT_EQ(user.id, 555) << "response struct ID is mapped";
  EXPECT_STREQ(user.name.c_str(), "Elena") << "response struct name is mapped";
  EXPECT_STREQ(user.email.c_str(), "elena@example.com") << "response struct email is mapped";
}

TEST_F(GraphQLRequestOptionsTest, GraphqlPostUsesRequestedEndpoint) {
  HttpClientStub::setResponse(200, R"({"data":{"ok":true}})");
  bool ok = false;

  client.graphqlPost("/custom-graphql").query("{ ok }").getData("ok", &ok);

  EXPECT_TRUE(ok) << "GraphQL POST response data is bound";
  EXPECT_EQ(HttpClientStub::lastUrl, url("/custom-graphql")) << "GraphQL POST uses the requested endpoint";
}

TEST_F(GraphQLRequestOptionsTest, SerializesScalarAndRawVariables) {
  HttpClientStub::setResponse(200, R"({"data":{"received":true}})");
  String strVar = "helloStr";
  unsigned int uIntVal = 100u;
  long longVal = 200000L;
  unsigned long uLongVal = 300000UL;
  long long llVal = 4000000000LL;
  unsigned long long ullVal = 5000000000ULL;
  float fVal = 3.14f;
  double dVal = 2.718281828;

  client.graphql("/graphql")
      .query(
          "query testVars($s: String, $ui: Int, $l: Int, $ul: Int, $ll: Int, $ull: Int, $f: Float, $d: Float) { "
          "received }")
      .variable("s", strVar)
      .variable("ui", uIntVal)
      .variable("l", longVal)
      .variable("ul", uLongVal)
      .variable("ll", llVal)
      .variable("ull", ullVal)
      .variable("f", fVal)
      .variable("d", dVal);

  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"s\":\"helloStr\"") << "String variable is serialized";
  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"ui\":100") << "unsigned integer variable is serialized";
  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"l\":200000") << "long variable is serialized";
  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"ul\":300000") << "unsigned long variable is serialized";
  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"ll\":4000000000") << "long long variable is serialized";
  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"ull\":5000000000") << "unsigned long long variable is serialized";

  HttpClientStub::reset();
  HttpClientStub::setResponse(200, R"({"data":{"ok":true}})");
  client.graphql("/graphql").query("query { test }").rawVariables(R"({"rawKey":"rawVal"})");
  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"variables\":{\"rawKey\":\"rawVal\"}")
      << "rawVariables String overload is serialized";

  HttpClientStub::reset();
  HttpClientStub::setResponse(200, R"({"data":{"ok":true}})");
  String rawVars = R"({"rawStrKey":999})";
  client.graphql("/graphql").query("query { test }").rawVariables(rawVars);
  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"variables\":{\"rawStrKey\":999}")
      << "rawVariables Arduino String overload is serialized";

  HttpClientStub::reset();
  HttpClientStub::setResponse(200, R"({"data":{"ok":true}})");
  String singleRaw = R"({"nested":1})";
  client.graphql("/graphql").query("query { test }").rawVariable("singleRaw", singleRaw);
  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"singleRaw\":{\"nested\":1}")
      << "rawVariable object is serialized without quoting";
}

TEST_F(GraphQLRequestOptionsTest, ConfiguresRequestAndParsesHeadersAndRawResponse) {
  HttpClientStub::setResponseHeaders({{"X-Total-Count", "42"},
                                      {"X-Score", "98.5"},
                                      {"X-Ratio", "1.2345"},
                                      {"X-Active", "true"},
                                      {"X-Id", "1234567890"},
                                      {"X-Server-Name", "GraphQLGateway"},
                                      {"X-Tag", "Node-Alpha"}});
  HttpClientStub::setResponse(200, R"({"data":{"info":"OK","count":9876543210,"ratio":3.14159}})");

  ESP32HTTPClient configuredClient(kBaseUrl, 9000);
  int countHeader = 0;
  float scoreHeader = 0.0f;
  double ratioHeader = 0.0;
  bool activeHeader = false;
  long idHeader = 0;
  char serverHeader[32] = {0};
  String tagHeader;
  long countData = 0;
  double ratioData = 0.0;
  char infoData[16] = {0};
  String rawResponse;
  int successCode = 0;
  int responseCode = 0;

  String document = "query TestDoc { info }";
  String operation = "TestDoc";
  configuredClient.graphql("/graphql")
      .document(document)
      .operationName(operation)
      .asPost()
      .post()
      .timeout(3000)
      .maxRetry(2)
      .retry(2)
      .accept("application/json")
      .header("X-Custom", "ReqVal")
      .header("X-Custom", "ReqValReplaced")
      .onSuccess([&](int code) { successCode = code; })
      .onResponse([&](int code) { responseCode = code; })
      .onError(static_cast<HttpResponseCallback>(nullptr))
      .getHeader("X-Total-Count", &countHeader)
      .getHeader("X-Score", &scoreHeader)
      .getHeader("X-Ratio", &ratioHeader)
      .getHeader("X-Active", &activeHeader)
      .getHeader("X-Id", &idHeader)
      .getHeader("X-Server-Name", serverHeader, sizeof(serverHeader))
      .getHeader("X-Tag", &tagHeader)
      .getData("count", &countData)
      .getData("ratio", &ratioData)
      .getData("info", infoData, sizeof(infoData))
      .getRawResponse(&rawResponse);

  EXPECT_EQ(countHeader, 42) << "integer response header is parsed";
  EXPECT_NEAR(scoreHeader, 98.5f, 0.01f) << "float response header is parsed";
  EXPECT_NEAR(ratioHeader, 1.2345, 0.0001) << "double response header is parsed";
  EXPECT_TRUE(activeHeader) << "boolean response header is parsed";
  EXPECT_EQ(idHeader, 1234567890L) << "long response header is parsed";
  EXPECT_STREQ(serverHeader, "GraphQLGateway") << "character array response header is parsed";
  EXPECT_STREQ(tagHeader.c_str(), "Node-Alpha") << "String response header is parsed";
  EXPECT_EQ(countData, 9876543210L) << "long data field is parsed";
  EXPECT_NEAR(ratioData, 3.14159, 0.0001) << "double data field is parsed";
  EXPECT_STREQ(infoData, "OK") << "character array data field is parsed";
  EXPECT_FALSE(rawResponse.isEmpty()) << "raw response is captured";
  EXPECT_EQ(successCode, 200) << "success callback receives the HTTP status";
  EXPECT_EQ(responseCode, 200) << "response callback receives the HTTP status";

  // also test getRawData separately
  HttpClientStub::reset();
  HttpClientStub::setResponse(200, R"({"data":{"hello":"world"}})");
  String rawData;
  configuredClient.graphql("/graphql").document("query { hello }").getRawData(&rawData);
  EXPECT_FALSE(rawData.isEmpty()) << "raw data is captured";

  HttpClientStub::reset();
  HttpClientStub::setResponse(200, R"({"errors":[{"message":"RawErr"}]})");
  String rawErrorResponse;
  configuredClient.graphql("/api/{version}/graphql")
      .asGet()
      .get()
      .method(HTTP_GET_METHOD)
      .path("version", "v1")
      .queryParam("debug", 1)
      .document("query GetTest($id: Int) { test(id: $id) }")
      .operationName("GetTest")
      .variable("id", 123)
      .getRawResponse(&rawErrorResponse);

  EXPECT_EQ(HttpClientStub::lastMethod, "GET") << "GET alias selects the GET method";
  EXPECT_CONTAINS(HttpClientStub::lastUrl, "/api/v1/graphql?debug=1&query=")
      << "GET URL contains resolved path, query parameter, and document";
  EXPECT_CONTAINS(HttpClientStub::lastUrl, "operationName=GetTest") << "GET URL contains operation name";
  EXPECT_CONTAINS(HttpClientStub::lastUrl, "variables=") << "GET URL contains variables";
  EXPECT_NE(rawErrorResponse.indexOf("RawErr"), -1) << "raw response captures GraphQL errors";
}
