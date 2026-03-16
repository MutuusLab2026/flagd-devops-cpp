#include <gtest/gtest.h>

#include <any>
#include <memory>
#include <string>
#include <unordered_map>

#include "openfeature/error_code.h"
#include "openfeature/evaluation_context.h"
#include "openfeature/memory_provider/flag.h"
#include "openfeature/memory_provider/in_memory_provider.h"
#include "openfeature/openfeature_api.h"
#include "openfeature/reason.h"

namespace {

using openfeature::EvaluationContext;
using openfeature::Flag;
using openfeature::FlagMetadata;
using openfeature::InMemoryProvider;
using openfeature::OpenFeatureAPI;
using openfeature::Reason;

class DebugFlagTest : public ::testing::Test {
 protected:
  void SetUp() override {
    api_ = &OpenFeatureAPI::GetInstance();
  }

  void TearDown() override {
    api_->Shutdown();
  }

  EvaluationContext empty_ctx_ = EvaluationContext::Builder().build();
  OpenFeatureAPI* api_ = nullptr;
};

// 1. Flag OFF → false (ERROR only mode)
TEST_F(DebugFlagTest, FlagOff_ReturnsErrorOnly) {
  auto flag = Flag<bool>(
      {{"on", true}, {"off", false}},
      "off",       // defaultVariant = off
      nullptr,
      FlagMetadata{});

  std::unordered_map<std::string, std::any> flags;
  flags["debug-mode"] = flag;

  auto provider = std::make_shared<InMemoryProvider>(flags);
  api_->SetProviderAndWait(provider);

  auto client = api_->GetClient();
  bool value = client->GetBooleanValue("debug-mode", false);
  EXPECT_FALSE(value);
}

// 2. Flag ON → true (all log levels)
TEST_F(DebugFlagTest, FlagOn_ReturnsAllLevels) {
  auto flag = Flag<bool>(
      {{"on", true}, {"off", false}},
      "on",        // defaultVariant = on
      nullptr,
      FlagMetadata{});

  std::unordered_map<std::string, std::any> flags;
  flags["debug-mode"] = flag;

  auto provider = std::make_shared<InMemoryProvider>(flags);
  api_->SetProviderAndWait(provider);

  auto client = api_->GetClient();
  bool value = client->GetBooleanValue("debug-mode", false);
  EXPECT_TRUE(value);
}

// 3. Provider error → fallback to default (false = ERROR only)
TEST_F(DebugFlagTest, ProviderError_FallbackToErrorOnly) {
  // Provider with no flags → querying "debug-mode" returns FlagNotFound error.
  // Test at provider level since Client API only exposes GetBooleanValue (no details).
  auto provider = std::make_shared<InMemoryProvider>(
      std::unordered_map<std::string, std::any>{});
  provider->Init(empty_ctx_);

  auto details =
      provider->GetBooleanEvaluation("debug-mode", false, empty_ctx_);
  ASSERT_NE(details, nullptr);
  EXPECT_FALSE(details->GetValue());
  EXPECT_EQ(details->GetReason(), Reason::kError);
  EXPECT_EQ(details->GetErrorCode(), openfeature::ErrorCode::kFlagNotFound);
}

}  // namespace