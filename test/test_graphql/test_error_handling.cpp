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
        EXPECT_EQ(callbackErrors.size(), 2u) << "error callback receives both GraphQL errors";
      });

  EXPECT_TRUE(callbackFired) << "GraphQL error callback is invoked";
  EXPECT_STREQ(errorMessage.c_str(), "Cannot query field 'unknown' on type 'Query'.")
      << "first GraphQL error message is exposed";
  ASSERT_EQ(errors.size(), 2u) << "both GraphQL errors are parsed";
  EXPECT_STREQ(firstError.message.c_str(), "Cannot query field 'unknown' on type 'Query'.")
      << "getError output contains the first error";
  ASSERT_EQ(firstError.locations.size(), 1u) << "first error location is parsed";
  EXPECT_EQ(firstError.locations[0].line, 2) << "error location line is parsed";
  EXPECT_EQ(firstError.locations[0].column, 3) << "error location column is parsed";
  ASSERT_EQ(firstError.path.size(), 2u) << "error path components are parsed";
  EXPECT_STREQ(firstError.path[0].c_str(), "user") << "first error path component is parsed";
  EXPECT_STREQ(firstError.path[1].c_str(), "unknown") << "second error path component is parsed";
  EXPECT_NE(firstError.extensions.indexOf("GRAPHQL_VALIDATION_FAILED"), -1)
      << "error extensions are preserved";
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

  EXPECT_EQ(id, 42) << "partial data ID is preserved alongside errors";
  EXPECT_STREQ(name.c_str(), "David") << "partial data name is preserved alongside errors";
  EXPECT_STREQ(error.message.c_str(), "Access denied to field 'secret'.") << "partial response error is parsed";
  ASSERT_EQ(error.path.size(), 2u) << "partial response error path is parsed";
  EXPECT_STREQ(error.path[1].c_str(), "secret") << "error path identifies the inaccessible field";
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

  EXPECT_EQ(client.getStatusCode(), 500) << "client exposes the HTTP status";
  EXPECT_EQ(capturedStatus, 500) << "error callback receives the HTTP status";
  EXPECT_STREQ(errorMessage.c_str(), "Internal Server Crash") << "GraphQL error message is exposed";
}

TEST_F(GraphQLErrorHandlingTest, ParsesErrorWhenDataIsNull) {
  HttpClientStub::setResponse(200, R"({"data":null,"errors":[{"message":"NullDataErr"}]})");
  String errorMessage;

  client.graphql("/graphql").query("{ nullQuery }").getErrorMessage(&errorMessage);

  EXPECT_STREQ(errorMessage.c_str(), "NullDataErr") << "GraphQL errors are parsed when data is null";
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

  EXPECT_EQ(authorId, 1) << "initial multipart payload binds author ID";
  EXPECT_STREQ(authorName.c_str(), "George") << "initial multipart payload binds author name";
  EXPECT_STREQ(authorBio.c_str(), "Sci-Fi Author") << "incremental payload merges author biography";
  EXPECT_GE(incrementalCallbacks, 2) << "callback runs for the initial and incremental payloads";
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
    EXPECT_GT(metrics.txBytes, 0u) << "observability records transmitted request bytes";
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
        EXPECT_STREQ(error.message.c_str(), "Syntax error on line 4") << "single-error callback receives the message";
      })
      .onGraphQLError([&](const std::vector<GraphQLError>& errors) {
        multiCallbackFired = true;
        EXPECT_EQ(errors.size(), 1u) << "multi-error callback receives the parsed error";
      });

  EXPECT_TRUE(observabilityCalled) << "observability callback is invoked";
  EXPECT_TRUE(singleCallbackFired) << "single-error callback is invoked";
  EXPECT_TRUE(multiCallbackFired) << "multi-error callback is invoked";
  EXPECT_STREQ(capturedError.message.c_str(), "Syntax error on line 4") << "getError captures the parsed message";
  ASSERT_EQ(capturedError.locations.size(), 1u) << "error location is parsed";
  EXPECT_EQ(capturedError.locations[0].line, 4) << "error location line is parsed";
  EXPECT_EQ(capturedError.locations[0].column, 12) << "error location column is parsed";
  ASSERT_EQ(capturedError.path.size(), 3u) << "error path is parsed";
  EXPECT_STREQ(capturedError.path[0].c_str(), "users") << "first error path component is parsed";
  EXPECT_STREQ(capturedError.path[1].c_str(), "0") << "numeric error path component is converted to text";
  EXPECT_STREQ(capturedError.path[2].c_str(), "address") << "last error path component is parsed";
  EXPECT_NE(capturedError.extensions.indexOf("BAD_REQUEST"), -1) << "error extensions are preserved";
}
