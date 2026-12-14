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

  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"id\":42");
  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"active\":true");
  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"rate\":3.14");
  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"input\":{\"name\":\"Charlie\",\"age\":28}");
  EXPECT_TRUE(ok);
}

TEST_F(GraphQLRequestOptionsTest, SelectsOperationByName) {
  HttpClientStub::setResponse(200, R"({"data":{"secondOp":"Success"}})");
  String result;

  client.graphql("/graphql")
      .document("query FirstOp { firstOp } query SecondOp { secondOp }")
      .operationName("SecondOp")
      .getData("secondOp", &result);

  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"operationName\":\"SecondOp\"");
  EXPECT_STREQ(result.c_str(), "Success");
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

  EXPECT_TRUE(foundAccept);
  EXPECT_STREQ(status.c_str(), "Negotiated");
}

TEST_F(GraphQLRequestOptionsTest, MapsResponseDataToStruct) {
  HttpClientStub::setResponse(200, R"({"data":{"user":{"id":555,"name":"Elena","email":"elena@example.com"}}})");
  GraphQLUserResult user{0, "", ""};

  client.graphql("/graphql").query("{ user { id name email } }").getData("user", &user);

  EXPECT_EQ(user.id, 555);
  EXPECT_STREQ(user.name.c_str(), "Elena");
  EXPECT_STREQ(user.email.c_str(), "elena@example.com");
}

TEST_F(GraphQLRequestOptionsTest, GraphqlPostUsesRequestedEndpoint) {
  HttpClientStub::setResponse(200, R"({"data":{"ok":true}})");
  bool ok = false;

  client.graphqlPost("/custom-graphql").query("{ ok }").getData("ok", &ok);

  EXPECT_TRUE(ok);
  EXPECT_EQ(HttpClientStub::lastUrl, url("/custom-graphql"));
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

  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"s\":\"helloStr\"");
  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"ui\":100");
  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"l\":200000");
  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"ul\":300000");
  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"ll\":4000000000");
  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"ull\":5000000000");

  HttpClientStub::reset();
  HttpClientStub::setResponse(200, R"({"data":{"ok":true}})");
  client.graphql("/graphql").query("query { test }").rawVariables(R"({"rawKey":"rawVal"})");
  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"variables\":{\"rawKey\":\"rawVal\"}");

  HttpClientStub::reset();
  HttpClientStub::setResponse(200, R"({"data":{"ok":true}})");
  String rawVars = R"({"rawStrKey":999})";
  client.graphql("/graphql").query("query { test }").rawVariables(rawVars);
  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"variables\":{\"rawStrKey\":999}");

  HttpClientStub::reset();
  HttpClientStub::setResponse(200, R"({"data":{"ok":true}})");
  String singleRaw = R"({"nested":1})";
  client.graphql("/graphql").query("query { test }").rawVariable("singleRaw", singleRaw);
  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"singleRaw\":{\"nested\":1}");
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

  EXPECT_EQ(countHeader, 42);
  EXPECT_NEAR(scoreHeader, 98.5f, 0.01f);
  EXPECT_NEAR(ratioHeader, 1.2345, 0.0001);
  EXPECT_TRUE(activeHeader);
  EXPECT_EQ(idHeader, 1234567890L);
  EXPECT_STREQ(serverHeader, "GraphQLGateway");
  EXPECT_STREQ(tagHeader.c_str(), "Node-Alpha");
  EXPECT_EQ(countData, 9876543210L);
  EXPECT_NEAR(ratioData, 3.14159, 0.0001);
  EXPECT_STREQ(infoData, "OK");
  EXPECT_FALSE(rawResponse.isEmpty());
  EXPECT_EQ(successCode, 200);
  EXPECT_EQ(responseCode, 200);

  // also test getRawData separately
  HttpClientStub::reset();
  HttpClientStub::setResponse(200, R"({"data":{"hello":"world"}})");
  String rawData;
  configuredClient.graphql("/graphql").document("query { hello }").getRawData(&rawData);
  EXPECT_FALSE(rawData.isEmpty());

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

  EXPECT_EQ(HttpClientStub::lastMethod, "GET");
  EXPECT_CONTAINS(HttpClientStub::lastUrl, "/api/v1/graphql?debug=1&query=");
  EXPECT_CONTAINS(HttpClientStub::lastUrl, "operationName=GetTest");
  EXPECT_CONTAINS(HttpClientStub::lastUrl, "variables=");
  EXPECT_NE(rawErrorResponse.indexOf("RawErr"), -1);
}
