#include "src/provider/flagd_provider.h"

#include <string>

#include "httplib.h"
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

FlagdProvider::FlagdProvider(std::string host, int port)
    : host_(std::move(host)), port_(port) {}

openfeature::Metadata FlagdProvider::GetMetadata() const {
  return openfeature::Metadata{"flagd-http-provider"};
}

std::unique_ptr<openfeature::BoolResolutionDetails>
FlagdProvider::GetBooleanEvaluation(std::string_view flag, bool default_value,
                                    const openfeature::EvaluationContext& ctx) {
  httplib::Client cli(host_, port_);
  cli.set_connection_timeout(3);
  cli.set_read_timeout(3);

  nlohmann::json request_body;
  request_body["flagKey"] = std::string(flag);
  request_body["context"] = nlohmann::json::object();

  auto res = cli.Post(
      "/flagd.evaluation.v1.Service/ResolveBoolean",
      request_body.dump(),
      "application/json");

  if (!res || res->status != 200) {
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

    return std::make_unique<openfeature::BoolResolutionDetails>(
        value, ParseReason(reason_str), variant, openfeature::FlagMetadata(),
        std::nullopt, std::nullopt);
  } catch (const std::exception& e) {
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