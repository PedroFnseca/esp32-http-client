#ifndef TEST_GRAPHQL_SUPPORT_H
#define TEST_GRAPHQL_SUPPORT_H

#include <string>

#include "test_support.h"

#define EXPECT_CONTAINS(actual, expected) EXPECT_NE((actual).find(expected), std::string::npos)

class GraphQLFixture : public StubFixture {
 protected:
  ESP32HTTPClient client{kBaseUrl};

  static std::string url(const char* path = "") {
    return std::string(kBaseUrl) + path;
  }
};

struct GraphQLUserInput {
  String name;
  int age;

  REST_JSON_MAP(REST_FIELD(name), REST_FIELD(age))
};

struct GraphQLUserResult {
  int id;
  String name;
  String email;

  REST_JSON_MAP(REST_FIELD(id), REST_FIELD(name), REST_FIELD(email))
};

#endif
