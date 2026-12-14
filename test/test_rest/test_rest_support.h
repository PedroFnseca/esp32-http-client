#ifndef TEST_REST_SUPPORT_H
#define TEST_REST_SUPPORT_H

#include "test_support.h"

class RestFixture : public StubFixture {
 protected:
  ESP32HTTPClient client{kBaseUrl};

  std::vector<std::unique_ptr<RestRequest>> owned;

  template <typename Method>
  RestRequest& make(const char* path, Method method) {
    owned.push_back(std::make_unique<RestRequest>(&client, path, method));
    return *owned.back();
  }

  RestRequest& adopt(RestRequest&& r) {
    owned.push_back(std::make_unique<RestRequest>(std::move(r)));
    return *owned.back();
  }

  void TearDown() override {
    for (auto& r : owned) r->_executed = true;
    StubFixture::TearDown();
  }
};

#endif
