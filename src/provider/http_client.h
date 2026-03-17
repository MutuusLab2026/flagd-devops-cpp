#ifndef FLAG_DEMO_SRC_PROVIDER_HTTP_CLIENT_H_
#define FLAG_DEMO_SRC_PROVIDER_HTTP_CLIENT_H_

#include <optional>
#include <string>

namespace flagdemo {

struct HttpResponse {
  int status;
  std::string body;
};

class IHttpClient {
 public:
  virtual ~IHttpClient() = default;
  virtual std::optional<HttpResponse> Post(const std::string& path,
                                           const std::string& body) = 0;
};

}  // namespace flagdemo

#endif  // FLAG_DEMO_SRC_PROVIDER_HTTP_CLIENT_H_
