#ifndef FLAG_DEMO_TEST_MOCKS_MOCK_HTTP_CLIENT_H_
#define FLAG_DEMO_TEST_MOCKS_MOCK_HTTP_CLIENT_H_

#include <gmock/gmock.h>

#include "src/provider/http_client.h"

namespace flagdemo {

class MockHttpClient : public IHttpClient {
 public:
  MOCK_METHOD(std::optional<HttpResponse>, Post,
              (const std::string& path, const std::string& body), (override));
};

}  // namespace flagdemo

#endif  // FLAG_DEMO_TEST_MOCKS_MOCK_HTTP_CLIENT_H_
