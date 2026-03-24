#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include <memory>
#include <stdexcept>

#include "openfeature/openfeature_api.h"
#include "src/flag/feature_gate.h"
#include "src/metrics/flag_metrics.h"
#include "src/provider/flagd_provider.h"
#include "test/mocks/mock_http_client.h"

namespace {

using ::testing::_;
using ::testing::Return;
using ::testing::Throw;
using flagdemo::FlagdProvider;
using flagdemo::FlagMetrics;
using flagdemo::FeatureGate;
using flagdemo::HttpResponse;
using flagdemo::MockHttpClient;

// ─────────────────────────────────────────────
// Helper: MockHttpClient + FlagdProvider + OpenFeature API → FeatureGate
// ─────────────────────────────────────────────
class FeatureGateTestHelper {
 public:
  // mock을 세팅한 뒤 FeatureGate를 반환한다.
  // mock은 호출자가 EXPECT_CALL을 설정한 뒤에 Build()를 호출해야 한다.
  static std::unique_ptr<MockHttpClient> CreateMock() {
    return std::make_unique<MockHttpClient>();
  }

  // MockHttpClient 소유권을 넘기고 FeatureGate를 구성한다.
  static FeatureGate Build(std::unique_ptr<MockHttpClient> mock) {
    auto metrics = std::make_shared<FlagMetrics>();
    auto provider = std::make_shared<FlagdProvider>(
        std::move(mock), metrics);

    auto& api = openfeature::OpenFeatureAPI::GetInstance();
    api.SetProviderAndWait(provider);
    auto client = api.GetClient();

    return FeatureGate(client);
  }
};

// ─────────────────────────────────────────────
// TC 1: FlagContract_ClientReturnsTrue_EnabledTrue
// Gate: Gate 2 | 분기(2) ON
// Fail Oracle: true 응답인데 false 반환 시 FAIL
// 위험: Flag ON인데 ADAS 비활성화 → 기능 미작동
// ─────────────────────────────────────────────
TEST(FeatureGateTest, FlagContract_ClientReturnsTrue_EnabledTrue) {
  auto mock = FeatureGateTestHelper::CreateMock();
  EXPECT_CALL(*mock, Post(_, _))
      .WillOnce(Return(HttpResponse{
          200, R"({"value":true,"variant":"on","reason":"STATIC"})"}));

  auto gate = FeatureGateTestHelper::Build(std::move(mock));

  EXPECT_TRUE(gate.IsAdasV2Enabled());
}

// ─────────────────────────────────────────────
// TC 2: FlagContract_ClientReturnsFalse_EnabledFalse
// Gate: Gate 2 | 분기(2) OFF
// Fail Oracle: false 응답인데 true 반환 시 FAIL
// 위험: Flag OFF인데 ADAS 활성화 → kill-switch 무력화
// ─────────────────────────────────────────────
TEST(FeatureGateTest, FlagContract_ClientReturnsFalse_EnabledFalse) {
  auto mock = FeatureGateTestHelper::CreateMock();
  EXPECT_CALL(*mock, Post(_, _))
      .WillOnce(Return(HttpResponse{
          200, R"({"value":false,"variant":"off","reason":"STATIC"})"}));

  auto gate = FeatureGateTestHelper::Build(std::move(mock));

  EXPECT_FALSE(gate.IsAdasV2Enabled());
}

// ─────────────────────────────────────────────
// TC 3: Fallback_ConnectionFailure_ReturnsFalse
// 목적: FeatureGate를 통한 end-to-end fallback 검증
//       FlagdProvider 내부에서 nullopt 처리 → default(false) 반환
//       FeatureGate의 catch 블록은 실행되지 않음.
// Gate: Gate 2 + Coverage | 분기(3) Fallback
// Fail Oracle: 연결 실패 상황에서 true 반환 시 FAIL
// 위험: Flagd 장애 시 ADAS가 활성화 상태로 남음
// ─────────────────────────────────────────────
TEST(FeatureGateTest, Fallback_ConnectionFailure_ReturnsFalse) {
  auto mock = FeatureGateTestHelper::CreateMock();
  EXPECT_CALL(*mock, Post(_, _))
      .WillOnce(Return(std::nullopt));

  auto gate = FeatureGateTestHelper::Build(std::move(mock));

  EXPECT_FALSE(gate.IsAdasV2Enabled());
}

// ─────────────────────────────────────────────
// TC 4: Fallback_ClientThrows_ReturnsFalse
// 목적: FeatureGate의 catch 블록 (feature_gate.cpp:13-14) 직접 커버
//       MockHttpClient::Post()가 throw → FlagdProvider의 Post() 호출이
//       try-catch 밖이므로 예외 전파 → SDK도 catch 안 함 →
//       FeatureGate의 catch(const std::exception&)에서 잡힘 → false 반환
// Gate: Gate 2 + Coverage | 분기(3), (4)
// Fail Oracle: 예외 발생 시 true 반환 또는 크래시 시 FAIL
// 위험: 특정 예외 타입에서 catch 실패 → 프로세스 크래시
// ─────────────────────────────────────────────
TEST(FeatureGateTest, Fallback_ClientThrows_ReturnsFalse) {
  auto mock = FeatureGateTestHelper::CreateMock();
  EXPECT_CALL(*mock, Post(_, _))
      .WillOnce(Throw(std::runtime_error("connection refused")));

  auto gate = FeatureGateTestHelper::Build(std::move(mock));

  EXPECT_FALSE(gate.IsAdasV2Enabled());
}

// ─────────────────────────────────────────────
// TC 5: FlagContract_DefaultValueIsFalse_SafeDefault
// Gate: Gate 2 | 분기(5) Kill/Safe Disable
// Fail Oracle: DEFAULT 상태에서 true 반환 시 FAIL
// 위험: 기본값이 안전하지 않으면 신규 배포 시 ADAS 자동 활성화
// ─────────────────────────────────────────────
TEST(FeatureGateTest, FlagContract_DefaultValueIsFalse_SafeDefault) {
  auto mock = FeatureGateTestHelper::CreateMock();
  EXPECT_CALL(*mock, Post(_, _))
      .WillOnce(Return(HttpResponse{
          200, R"({"value":false,"variant":"off","reason":"DEFAULT"})"}));

  auto gate = FeatureGateTestHelper::Build(std::move(mock));

  EXPECT_FALSE(gate.IsAdasV2Enabled());
}

}  // namespace
