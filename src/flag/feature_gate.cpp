#include "src/flag/feature_gate.h"

#include <exception>

namespace flagdemo {

FeatureGate::FeatureGate(std::shared_ptr<openfeature::Client> client)
    : client_(std::move(client)) {}

bool FeatureGate::IsAdasV2Enabled() const {
  try {
    return client_->GetBooleanValue("adas-v2", false);
  } catch (const std::exception&) {
    return false;
  }
}

}  // namespace flagdemo
