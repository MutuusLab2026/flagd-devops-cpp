#ifndef FLAG_DEMO_SRC_FLAG_FEATURE_GATE_H_
#define FLAG_DEMO_SRC_FLAG_FEATURE_GATE_H_

#include <memory>
#include <string>

#include "openfeature/client.h"

namespace flagdemo {

class FeatureGate {
 public:
  explicit FeatureGate(std::shared_ptr<openfeature::Client> client);

  bool IsAdasV2Enabled() const;

 private:
  std::shared_ptr<openfeature::Client> client_;
};

}  // namespace flagdemo

#endif  // FLAG_DEMO_SRC_FLAG_FEATURE_GATE_H_
