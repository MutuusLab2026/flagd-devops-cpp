#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include <memory>
#include <optional>
#include <string>

#include "openfeature/error_code.h"
#include "openfeature/evaluation_context.h"
#include "openfeature/reason.h"
#include "src/metrics/flag_metrics.h"
#include "src/provider/flagd_provider.h"
#include "test/mocks/mock_http_client.h"

namespace {

using ::testing::_;
using ::testing::Return;
using flagdemo::FlagdProvider;
using flagdemo::FlagMetrics;
using flagdemo::HttpResponse;
using flagdemo::MockHttpClient;
using openfeature::EvaluationContext;
using openfeature::Reason;

// ─────────────────────────────────────────────
// TEST_P: 정상 응답 파라미터화 테스트 (6종 자동 생성)
// ─────────────────────────────────────────────

struct EvalTestCase {
  std::string json_response;
  bool        expected_value;
  Reason      expected_reason;
};

class FlagEvaluationTest
    : public ::testing::TestWithParam<EvalTestCase> {
 protected:
  EvaluationContext empty_ctx_ = EvaluationContext::Builder().build();
  std::shared_ptr<FlagMetrics> metrics_ = std::make_shared<FlagMetrics>();
};

TEST_P(FlagEvaluationTest, SuccessfulEvaluation) {
  const auto& tc = GetParam();

  auto mock = std::make_unique<MockHttpClient>();
  EXPECT_CALL(*mock, Post(_, _))
      .WillOnce(Return(HttpResponse{200, tc.json_response}));

  FlagdProvider provider(std::move(mock), metrics_);
  auto result = provider.GetBooleanEvaluation("debug-mode", false, empty_ctx_);

  EXPECT_EQ(result->GetValue(), tc.expected_value);
  EXPECT_EQ(result->GetReason(), tc.expected_reason);
}

INSTANTIATE_TEST_SUITE_P(
    FlagScenarios, FlagEvaluationTest,
    ::testing::Values(
        EvalTestCase{
            R"({"value":true,"variant":"on","reason":"STATIC"})",
            true, Reason::kStatic},
        EvalTestCase{
            R"({"value":false,"variant":"off","reason":"DEFAULT"})",
            false, Reason::kDefault},
        EvalTestCase{
            R"({"value":true,"variant":"on","reason":"TARGETING_MATCH"})",
            true, Reason::kTargetingMatch},
        EvalTestCase{
            R"({"value":true,"variant":"on","reason":"SPLIT"})",
            true, Reason::kSplit},
        EvalTestCase{
            R"({"value":false,"variant":"off","reason":"CACHED"})",
            false, Reason::kCached},
        EvalTestCase{
            R"({"value":false,"variant":"off","reason":"DISABLED"})",
            false, Reason::kDisabled}
    )
);

// ─────────────────────────────────────────────
// TEST_F: 예외 케이스 테스트 (3종 유지)
// ─────────────────────────────────────────────

class FlagdProviderTest : public ::testing::Test {
 protected:
  EvaluationContext empty_ctx_ = EvaluationContext::Builder().build();
  std::shared_ptr<FlagMetrics> metrics_ = std::make_shared<FlagMetrics>();
};

// 연결 실패 → default value, reason=kError, errorCode=kGeneral
TEST_F(FlagdProviderTest, ConnectionFailure_ReturnsDefaultWithError) {
  auto mock = std::make_unique<MockHttpClient>();
  EXPECT_CALL(*mock, Post(_, _)).WillOnce(Return(std::nullopt));

  FlagdProvider provider(std::move(mock), metrics_);
  auto result = provider.GetBooleanEvaluation("debug-mode", false, empty_ctx_);

  EXPECT_FALSE(result->GetValue());
  EXPECT_EQ(result->GetReason(), Reason::kError);
  EXPECT_EQ(result->GetErrorCode(), openfeature::ErrorCode::kGeneral);
}

// JSON 파싱 오류 → default value, errorCode=kParseError
TEST_F(FlagdProviderTest, InvalidJson_ReturnsDefaultWithParseError) {
  auto mock = std::make_unique<MockHttpClient>();
  EXPECT_CALL(*mock, Post(_, _))
      .WillOnce(Return(HttpResponse{200, "not-valid-json{{{"}));

  FlagdProvider provider(std::move(mock), metrics_);
  auto result = provider.GetBooleanEvaluation("debug-mode", false, empty_ctx_);

  EXPECT_FALSE(result->GetValue());
  EXPECT_EQ(result->GetErrorCode(), openfeature::ErrorCode::kParseError);
}

// 메트릭 기록 확인 — 평가 후 /metrics에 반영
TEST_F(FlagdProviderTest, Evaluation_RecordsMetrics) {
  auto mock = std::make_unique<MockHttpClient>();
  EXPECT_CALL(*mock, Post(_, _))
      .WillOnce(Return(HttpResponse{
          200, R"({"value":true,"variant":"on","reason":"STATIC"})"}));

  FlagdProvider provider(std::move(mock), metrics_);
  provider.GetBooleanEvaluation("debug-mode", false, empty_ctx_);

  std::string output = metrics_->Serialize();
  EXPECT_NE(output.find("flagd_evaluation_total"), std::string::npos);
  EXPECT_NE(output.find("STATIC"), std::string::npos);
  EXPECT_NE(output.find("flagd_adas_v2_status"), std::string::npos);
}

// ─────────────────────────────────────────────
// Fallback_Non200Status_ReturnsDefaultWithError
// Gate: Gate 2 | 분기(4) Flag Read 실패 — non-200 응답 경로
// Fail Oracle: 500 응답에서 기본값 미반환 시 FAIL
// 위험: HTTP 4xx/5xx에서 fallback 실패 → 예외 전파 → 서비스 크래시
// ─────────────────────────────────────────────
TEST_F(FlagdProviderTest, Fallback_Non200Status_ReturnsDefaultWithError) {
  auto mock = std::make_unique<MockHttpClient>();
  EXPECT_CALL(*mock, Post(_, _))
      .WillOnce(Return(HttpResponse{500, "Internal Server Error"}));

  FlagdProvider provider(std::move(mock), metrics_);
  auto result = provider.GetBooleanEvaluation("debug-mode", false, empty_ctx_);

  EXPECT_FALSE(result->GetValue());
  EXPECT_EQ(result->GetReason(), Reason::kError);
  EXPECT_EQ(result->GetErrorCode(), openfeature::ErrorCode::kGeneral);
}

// ─────────────────────────────────────────────
// Fallback_ErrorReason_ParsedCorrectly
// Gate: Gate 2 | 분기(1) — ParseReason "ERROR" 분기 커버
// ─────────────────────────────────────────────
TEST_F(FlagdProviderTest, Fallback_ErrorReason_ParsedCorrectly) {
  auto mock = std::make_unique<MockHttpClient>();
  EXPECT_CALL(*mock, Post(_, _))
      .WillOnce(Return(HttpResponse{
          200, R"({"value":false,"variant":"off","reason":"ERROR"})"}));

  FlagdProvider provider(std::move(mock), metrics_);
  auto result = provider.GetBooleanEvaluation("debug-mode", false, empty_ctx_);

  EXPECT_FALSE(result->GetValue());
  EXPECT_EQ(result->GetReason(), Reason::kError);
}

// ─────────────────────────────────────────────
// Fallback_UnknownReason_ParsedAsUnknown
// Gate: Gate 2 | 분기(1) — ParseReason fallthrough 커버
// ─────────────────────────────────────────────
TEST_F(FlagdProviderTest, Fallback_UnknownReason_ParsedAsUnknown) {
  auto mock = std::make_unique<MockHttpClient>();
  EXPECT_CALL(*mock, Post(_, _))
      .WillOnce(Return(HttpResponse{
          200, R"({"value":true,"variant":"on","reason":"SOMETHING_NEW"})"}));

  FlagdProvider provider(std::move(mock), metrics_);
  auto result = provider.GetBooleanEvaluation("debug-mode", false, empty_ctx_);

  EXPECT_TRUE(result->GetValue());
  EXPECT_EQ(result->GetReason(), Reason::kUnknown);
}

}  // namespace
