#ifndef FLAG_DEMO_SRC_PROVIDER_HTTPLIB_CLIENT_H_
#define FLAG_DEMO_SRC_PROVIDER_HTTPLIB_CLIENT_H_

#include <optional>
#include <string>

#include "httplib.h"
#include "src/provider/http_client.h"

namespace flagdemo {

class HttplibClient : public IHttpClient {
 public:
  HttplibClient(const std::string& host, int port) : cli_(host, port) {
    cli_.set_connection_timeout(3);
    cli_.set_read_timeout(3);
  }

  std::optional<HttpResponse> Post(const std::string& path,
                                   const std::string& body) override {
    auto res = cli_.Post(path.c_str(), body, "application/json");
    if (!res) return std::nullopt;
    return HttpResponse{res->status, res->body};
  }

 private:
  httplib::Client cli_;
};

}  // namespace flagdemo

#endif  // FLAG_DEMO_SRC_PROVIDER_HTTPLIB_CLIENT_H_
