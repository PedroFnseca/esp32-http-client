#include "test_graphql_support.h"

class GraphQLErrorHandlingTest : public GraphQLFixture {};

TEST_F(GraphQLErrorHandlingTest, ParsesGraphQLErrorsAndDetails) {
  std::string payload =
      "{\n"
      "  \"errors\": [\n"
      "    {\n"
      "      \"message\": \"Cannot query field 'unknown' on type 'Query'.\",\n"
      "      \"locations\": [{ \"line\": 2, \"column\": 3 }],\n"
      "      \"path\": [\"user\", \"unknown\"],\n"
      "      \"extensions\": { \"code\": \"GRAPHQL_VALIDATION_FAILED\", \"timestamp\": 1600000000 }\n"
      "    },\n"
      "    {\n"
      "      \"message\": \"Second error occurred.\"\n"
      "    }\n"
      "  ]\n"
      "}";
  HttpClientStub::setResponse(400, payload);

  GraphQLError firstError;
  std::vector<GraphQLError> errors;
  String errorMessage;
  bool callbackFired = false;

  client.graphql("/graphql")
      .query("{ user { unknown } }")
      .getError(&firstError)
      .getErrors(&errors)
      .getErrorMessage(&errorMessage)
      .onGraphQLError([&](const std::vector<GraphQLError>& callbackErrors) {
        callbackFired = true;
        EXPECT_EQ(callbackErrors.size(), 2u);
      });

  EXPECT_TRUE(callbackFired);
  EXPECT_STREQ(errorMessage.c_str(), "Cannot query field 'unknown' on type 'Query'.");
  ASSERT_EQ(errors.size(), 2u);
  EXPECT_STREQ(firstError.message.c_str(), "Cannot query field 'unknown' on type 'Query'.");
  ASSERT_EQ(firstError.locations.size(), 1u);
  EXPECT_EQ(firstError.locations[0].line, 2);
  EXPECT_EQ(firstError.locations[0].column, 3);
  ASSERT_EQ(firstError.path.size(), 2u);
  EXPECT_STREQ(firstError.path[0].c_str(), "user");
  EXPECT_STREQ(firstError.path[1].c_str(), "unknown");
  EXPECT_NE(firstError.extensions.indexOf("GRAPHQL_VALIDATION_FAILED"), -1);
}

TEST_F(GraphQLErrorHandlingTest, PreservesPartialDataAlongsideErrors) {
  std::string partialPayload =
      "{\n"
      "  \"data\": {\n"
      "    \"user\": {\n"
      "      \"id\": 42,\n"
      "      \"name\": \"David\",\n"
      "      \"secret\": null\n"
      "    }\n"
      "  },\n"
      "  \"errors\": [\n"
      "    {\n"
      "      \"message\": \"Access denied to field 'secret'.\",\n"
      "      \"path\": [\"user\", \"secret\"]\n"
      "    }\n"
      "  ]\n"
      "}";
  HttpClientStub::setResponse(200, partialPayload);

  int id = 0;
  String name;
  GraphQLError error;

  client.graphql("/graphql")
      .query("{ user { id name secret } }")
      .getData("user.id", &id)
      .getData("user.name", &name)
      .getError(&error);

  EXPECT_EQ(id, 42);
  EXPECT_STREQ(name.c_str(), "David");
  EXPECT_STREQ(error.message.c_str(), "Access denied to field 'secret'.");
  ASSERT_EQ(error.path.size(), 2u);
  EXPECT_STREQ(error.path[1].c_str(), "secret");
}

TEST_F(GraphQLErrorHandlingTest, ReportsHttpStatusAndGraphQLErrorMessage) {
  HttpClientStub::setResponse(500, R"({"errors":[{"message":"Internal Server Crash"}]})");
  String errorMessage;
  int capturedStatus = 0;

  client.graphql("/graphql")
      .query("{ crash }")
      .getError(nullptr)
      .getErrorMessage(&errorMessage)
      .onError([&](int status, const char*) { capturedStatus = status; });

  EXPECT_EQ(client.getStatusCode(), 500);
  EXPECT_EQ(capturedStatus, 500);
  EXPECT_STREQ(errorMessage.c_str(), "Internal Server Crash");
}

TEST_F(GraphQLErrorHandlingTest, ParsesErrorWhenDataIsNull) {
  HttpClientStub::setResponse(200, R"({"data":null,"errors":[{"message":"NullDataErr"}]})");
  String errorMessage;

  client.graphql("/graphql").query("{ nullQuery }").getErrorMessage(&errorMessage);

  EXPECT_STREQ(errorMessage.c_str(), "NullDataErr");
}

TEST_F(GraphQLErrorHandlingTest, ParsesMultipartIncrementalResponse) {
  HttpClientStub::setResponseHeaders({{"Content-Type", "multipart/mixed; boundary=\"graphql\""}});
  HttpClientStub::setResponse(200,
                              "--graphql\r\n"
                              "Content-Type: application/json\r\n\r\n"
                              R"({"data":{"author":{"id":1,"name":"George"}},"hasNext":true})"
                              "\r\n--graphql\r\n"
                              "Content-Type: application/json\r\n\r\n"
                              R"({"incremental":[{"data":{"bio":"Sci-Fi Author"},"path":["author"]}],"hasNext":false})"
                              "\r\n--graphql--\r\n");

  int authorId = 0;
  String authorName;
  String authorBio;
  int incrementalCallbacks = 0;

  client.graphql("/graphql")
      .query("query { author { id name ... @defer { bio } } }")
      .getData("author.id", &authorId)
      .getData("author.name", &authorName)
      .getData("author.bio", &authorBio)
      .onIncremental([&](const GraphQLIncrementalPayload&) { incrementalCallbacks++; });

  EXPECT_EQ(authorId, 1);
  EXPECT_STREQ(authorName.c_str(), "George");
  EXPECT_STREQ(authorBio.c_str(), "Sci-Fi Author");
  EXPECT_GE(incrementalCallbacks, 2);
}

TEST_F(GraphQLErrorHandlingTest, ReportsDetailedErrorsAndObservability) {
  std::string errPayload =
      "{"
      "\"errors\": [{"
      "  \"message\": \"Syntax error on line 4\","
      "  \"locations\": [{\"line\": 4, \"column\": 12}],"
      "  \"path\": [\"users\", 0, \"address\"],"
      "  \"extensions\": {\"code\": \"BAD_REQUEST\", \"timestamp\": 12345}"
      "}]"
      "}";
  HttpClientStub::setResponse(400, errPayload);

  bool observabilityCalled = false;
  client.onObservability([&](const ObservabilityMetrics& metrics) {
    observabilityCalled = true;
    EXPECT_GT(metrics.txBytes, 0u);
  });

  GraphQLError capturedError;
  std::vector<GraphQLError> capturedErrors;
  bool singleCallbackFired = false;
  bool multiCallbackFired = false;

  client.graphql("/graphql")
      .query("query { fail }")
      .getError(&capturedError)
      .getErrors(&capturedErrors)
      .onGraphQLError([&](const GraphQLError& error) {
        singleCallbackFired = true;
        EXPECT_STREQ(error.message.c_str(), "Syntax error on line 4");
      })
      .onGraphQLError([&](const std::vector<GraphQLError>& errors) {
        multiCallbackFired = true;
        EXPECT_EQ(errors.size(), 1u);
      });

  EXPECT_TRUE(observabilityCalled);
  EXPECT_TRUE(singleCallbackFired);
  EXPECT_TRUE(multiCallbackFired);
  EXPECT_STREQ(capturedError.message.c_str(), "Syntax error on line 4");
  ASSERT_EQ(capturedError.locations.size(), 1u);
  EXPECT_EQ(capturedError.locations[0].line, 4);
  EXPECT_EQ(capturedError.locations[0].column, 12);
  ASSERT_EQ(capturedError.path.size(), 3u);
  EXPECT_STREQ(capturedError.path[0].c_str(), "users");
  EXPECT_STREQ(capturedError.path[1].c_str(), "0");
  EXPECT_STREQ(capturedError.path[2].c_str(), "address");
  EXPECT_NE(capturedError.extensions.indexOf("BAD_REQUEST"), -1);
}
