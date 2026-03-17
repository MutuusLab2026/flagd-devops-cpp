#include "src/provider/flagd_provider.h"

#include <string>

#include "nlohmann/json.hpp"
#include "openfeature/error_code.h"
#include "openfeature/flag_metadata.h"
#include "openfeature/reason.h"

namespace flagdemo {

namespace {

openfeature::Reason ParseReason(const std::string& reason_str) {
  if (reason_str == "STATIC") return openfeature::Reason::kStatic;
  if (reason_str == "DEFAULT") return openfeature::Reason::kDefault;
  if (reason_str == "TARGETING_MATCH") return openfeature::Reason::kTargetingMatch;
  if (reason_str == "SPLIT") return openfeature::Reason::kSplit;
  if (reason_str == "CACHED") return openfeature::Reason::kCached;
  if (reason_str == "DISABLED") return openfeature::Reason::kDisabled;
  if (reason_str == "ERROR") return openfeature::Reason::kError;
  return openfeature::Reason::kUnknown;
}

}  // namespace

FlagdProvider::FlagdProvider(std::unique_ptr<IHttpClient> http_client,
                             std::shared_ptr<FlagMetrics> metrics)
    : http_client_(std::move(http_client)), metrics_(std::move(metrics)) {}

openfeature::Metadata FlagdProvider::GetMetadata() const {
  return openfeature::Metadata{"flagd-http-provider"};
}

std::unique_ptr<openfeature::BoolResolutionDetails>
FlagdProvider::GetBooleanEvaluation(std::string_view flag, bool default_value,
                                    const openfeature::EvaluationContext& ctx) {
  nlohmann::json request_body;
  request_body["flagKey"] = std::string(flag);
  request_body["context"] = nlohmann::json::object();

  auto res = http_client_->Post(
      "/flagd.evaluation.v1.Service/ResolveBoolean", request_body.dump());

  if (!res || res->status != 200) {
    metrics_->RecordError(std::string(flag), "kGeneral");
    return std::make_unique<openfeature::BoolResolutionDetails>(
        default_value, openfeature::Reason::kError, std::nullopt,
        openfeature::FlagMetadata(), openfeature::ErrorCode::kGeneral,
        res ? "HTTP " + std::to_string(res->status) : "Connection failed");
  }

  try {
    auto json = nlohmann::json::parse(res->body);
    bool value = json.at("value").get<bool>();
    std::string variant = json.at("variant").get<std::string>();
    std::string reason_str = json.at("reason").get<std::string>();

    metrics_->RecordEvaluation(std::string(flag), reason_str, value);
    metrics_->SetFlagStatus(value);

    return std::make_unique<openfeature::BoolResolutionDetails>(
        value, ParseReason(reason_str), variant, openfeature::FlagMetadata(),
        std::nullopt, std::nullopt);
  } catch (const std::exception& e) {
    metrics_->RecordError(std::string(flag), "kParseError");
    return std::make_unique<openfeature::BoolResolutionDetails>(
        default_value, openfeature::Reason::kError, std::nullopt,
        openfeature::FlagMetadata(), openfeature::ErrorCode::kParseError,
        std::string("JSON parse error: ") + e.what());
  }
}

// Non-boolean evaluations return default values (not needed for this demo).

std::unique_ptr<openfeature::StringResolutionDetails>
FlagdProvider::GetStringEvaluation(std::string_view flag,
                                   std::string_view default_value,
                                   const openfeature::EvaluationContext& ctx) {
  return std::make_unique<openfeature::StringResolutionDetails>(
      std::string(default_value), openfeature::Reason::kDefault,
      "default-variant", openfeature::FlagMetadata(), std::nullopt, "");
}

std::unique_ptr<openfeature::IntResolutionDetails>
FlagdProvider::GetIntegerEvaluation(std::string_view flag, int64_t default_value,
                                    const openfeature::EvaluationContext& ctx) {
  return std::make_unique<openfeature::IntResolutionDetails>(
      default_value, openfeature::Reason::kDefault, "default-variant",
      openfeature::FlagMetadata(), std::nullopt, "");
}

std::unique_ptr<openfeature::DoubleResolutionDetails>
FlagdProvider::GetDoubleEvaluation(std::string_view flag, double default_value,
                                   const openfeature::EvaluationContext& ctx) {
  return std::make_unique<openfeature::DoubleResolutionDetails>(
      default_value, openfeature::Reason::kDefault, "default-variant",
      openfeature::FlagMetadata(), std::nullopt, "");
}

std::unique_ptr<openfeature::ObjectResolutionDetails>
FlagdProvider::GetObjectEvaluation(std::string_view flag,
                                   openfeature::Value default_value,
                                   const openfeature::EvaluationContext& ctx) {
  return std::make_unique<openfeature::ObjectResolutionDetails>(
      default_value, openfeature::Reason::kDefault, "default-variant",
      openfeature::FlagMetadata(), std::nullopt, "");
}

}  // namespace flagdemo