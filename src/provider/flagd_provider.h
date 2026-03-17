#ifndef FLAG_DEMO_SRC_PROVIDER_FLAGD_PROVIDER_H_
#define FLAG_DEMO_SRC_PROVIDER_FLAGD_PROVIDER_H_

#include <memory>
#include <string>

#include "openfeature/provider.h"
#include "src/metrics/flag_metrics.h"
#include "src/provider/http_client.h"

namespace flagdemo {

// FlagdProvider communicates with a flagd server over HTTP
// to resolve feature flag values.
class FlagdProvider : public openfeature::FeatureProvider {
 public:
  FlagdProvider(std::unique_ptr<IHttpClient> http_client,
                std::shared_ptr<FlagMetrics> metrics);
  ~FlagdProvider() override = default;

  openfeature::Metadata GetMetadata() const override;

  std::unique_ptr<openfeature::BoolResolutionDetails> GetBooleanEvaluation(
      std::string_view flag, bool default_value,
      const openfeature::EvaluationContext& ctx) override;

  std::unique_ptr<openfeature::StringResolutionDetails> GetStringEvaluation(
      std::string_view flag, std::string_view default_value,
      const openfeature::EvaluationContext& ctx) override;

  std::unique_ptr<openfeature::IntResolutionDetails> GetIntegerEvaluation(
      std::string_view flag, int64_t default_value,
      const openfeature::EvaluationContext& ctx) override;

  std::unique_ptr<openfeature::DoubleResolutionDetails> GetDoubleEvaluation(
      std::string_view flag, double default_value,
      const openfeature::EvaluationContext& ctx) override;

  std::unique_ptr<openfeature::ObjectResolutionDetails> GetObjectEvaluation(
      std::string_view flag, openfeature::Value default_value,
      const openfeature::EvaluationContext& ctx) override;

 private:
  std::unique_ptr<IHttpClient> http_client_;
  std::shared_ptr<FlagMetrics> metrics_;
};

}  // namespace flagdemo

#endif  // FLAG_DEMO_SRC_PROVIDER_FLAGD_PROVIDER_H_