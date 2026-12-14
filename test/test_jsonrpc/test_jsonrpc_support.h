#ifndef TEST_JSONRPC_SUPPORT_H
#define TEST_JSONRPC_SUPPORT_H

#include "test_support.h"

class JsonRpcFixture : public StubFixture {
 protected:
  static void suppressAutoExecution(JsonRpcRequest& request) {
    request._executed = true;
  }
};

struct DeviceStatus {
  int battery;
  float temperature;
  bool online;
  String firmware;

  REST_JSON_MAP(REST_FIELD(battery), REST_FIELD(temperature), REST_FIELD(online), REST_FIELD(firmware))
};

#endif
