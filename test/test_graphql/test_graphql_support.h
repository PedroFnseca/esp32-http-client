#ifndef TEST_GRAPHQL_SUPPORT_H
#define TEST_GRAPHQL_SUPPORT_H

#include "test_support.h"

class GraphQLFixture : public StubFixture {};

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
