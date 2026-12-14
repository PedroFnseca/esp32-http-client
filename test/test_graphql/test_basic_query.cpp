#include "test_graphql_support.h"

namespace {

class GraphQLTest : public GraphQLFixture {
 protected:
  void executeBasicPostQuery(int& id, String& name, bool& active, float& score) {
    HttpClientStub::setResponse(200,
                                "{\"data\":{\"user\":{\"id\":101,\"name\":\"Alice\",\"active\":true,\"score\":98.5}}}");

    client.graphql("/graphql")
        .query("query { user { id name active score } }")
        .getData("user.id", &id)
        .getData("user.name", &name)
        .getData("user.active", &active)
        .getData("user.score", &score);
  }

  void executeBasicGetQuery(String& greeting) {
    HttpClientStub::setResponse(200, "{\"data\":{\"greeting\":\"Hello GraphQL\"}}");

    client.graphqlGet("/graphql").query("{ greeting }").getData("greeting", &greeting);
  }

  void executeMutation(int& newId, String& newName) {
    HttpClientStub::setResponse(200, "{\"data\":{\"createUser\":{\"id\":200,\"name\":\"Bob\"}}}");

    client.graphql("/graphql")
        .mutation("mutation AddUser($name: String!) { createUser(name: $name) { id name } }")
        .variable("name", "Bob")
        .getData("createUser.id", &newId)
        .getData("createUser.name", &newName);
  }
};

TEST_F(GraphQLTest, BasicQueryPost_SendsPostRequestToCorrectUrl) {
  int id = 0;
  String name;
  bool active = false;
  float score = 0.0f;

  executeBasicPostQuery(id, name, active, score);

  EXPECT_EQ(HttpClientStub::lastMethod, "POST") << "GraphQL POST request uses POST";
  EXPECT_EQ(HttpClientStub::lastUrl, url("/graphql")) << "GraphQL POST request targets the endpoint";
}

TEST_F(GraphQLTest, BasicQueryPost_SerializesQueryInPayload) {
  int id = 0;
  String name;
  bool active = false;
  float score = 0.0f;

  executeBasicPostQuery(id, name, active, score);

  EXPECT_NE(HttpClientStub::lastPayload.find("\"query\":\"query { user { id name active score } }\""),
            std::string::npos)
      << "POST payload contains the GraphQL document";
}

TEST_F(GraphQLTest, BasicQueryPost_SendsRequiredHeaders) {
  int id = 0;
  String name;
  bool active = false;
  float score = 0.0f;

  executeBasicPostQuery(id, name, active, score);

  bool foundAccept = false;
  bool foundContentType = false;

  for (const auto& h : HttpClientStub::lastHeaders) {
    if (h.first == "Accept") {
      foundAccept = true;
      EXPECT_CONTAINS(h.second, "application/graphql-response+json");
    }
    if (h.first == "Content-Type") {
      foundContentType = true;
      EXPECT_CONTAINS(h.second, "application/json");
    }
  }

  EXPECT_TRUE(foundAccept) << "Accept header was not sent";
  EXPECT_TRUE(foundContentType) << "Content-Type header was not sent";
}

TEST_F(GraphQLTest, BasicQueryPost_ParsesPrimitivesFromResponse) {
  int id = 0;
  String name;
  bool active = false;
  float score = 0.0f;

  executeBasicPostQuery(id, name, active, score);

  EXPECT_EQ(id, 101) << "integer field is parsed from the response";
  EXPECT_STREQ(name.c_str(), "Alice") << "string field is parsed from the response";
  EXPECT_TRUE(active) << "boolean field is parsed from the response";
  EXPECT_NEAR(score, 98.5f, 0.01f) << "float field is parsed from the response";
}

TEST_F(GraphQLTest, BasicQueryGet_SendsGetRequestWithEncodedQuery) {
  String greeting;

  executeBasicGetQuery(greeting);

  EXPECT_EQ(HttpClientStub::lastMethod, "GET") << "GraphQL GET request uses GET";
  EXPECT_CONTAINS(HttpClientStub::lastUrl, "query=%7B%20greeting%20%7D") << "GET URL contains the encoded query";
}

TEST_F(GraphQLTest, BasicQueryGet_ParsesGreetingFromResponse) {
  String greeting;

  executeBasicGetQuery(greeting);

  EXPECT_STREQ(greeting.c_str(), "Hello GraphQL") << "greeting field is parsed from the response";
}

TEST_F(GraphQLTest, Mutation_SendsPostRequest) {
  int newId = 0;
  String newName;

  executeMutation(newId, newName);

  EXPECT_EQ(HttpClientStub::lastMethod, "POST") << "mutation request uses POST";
  EXPECT_EQ(HttpClientStub::lastUrl, url("/graphql")) << "mutation request targets the endpoint";
}

TEST_F(GraphQLTest, Mutation_SerializesMutationAndVariables) {
  int newId = 0;
  String newName;

  executeMutation(newId, newName);

  EXPECT_CONTAINS(HttpClientStub::lastPayload, "mutation AddUser") << "payload contains the mutation document";
  EXPECT_CONTAINS(HttpClientStub::lastPayload, "\"variables\":{\"name\":\"Bob\"}")
      << "payload contains the mutation variable";
}

TEST_F(GraphQLTest, Mutation_ParsesCreatedUserData) {
  int newId = 0;
  String newName;

  executeMutation(newId, newName);

  EXPECT_EQ(newId, 200) << "created user ID is parsed";
  EXPECT_STREQ(newName.c_str(), "Bob") << "created user name is parsed";
}

};  // namespace
