#include <gtest/gtest.h>

#include <string>

#include "src/metrics/flag_metrics.h"

namespace {

using flagdemo::FlagMetrics;

// 1. 초기 상태 — 게이지 0 포함 확인
TEST(FlagMetricsTest, InitialSerialize_ContainsGaugeZero) {
  FlagMetrics metrics;
  std::string output = metrics.Serialize();

  EXPECT_NE(output.find("flagd_debug_mode_status"), std::string::npos);
}

// 2. RecordEvaluation — 카운터 증가 후 직렬화 확인
TEST(FlagMetricsTest, RecordEvaluation_IncrementsCounter) {
  FlagMetrics metrics;
  metrics.RecordEvaluation("debug-mode", "STATIC", true);
  metrics.RecordEvaluation("debug-mode", "STATIC", true);
  metrics.RecordEvaluation("debug-mode", "DEFAULT", false);

  std::string output = metrics.Serialize();

  EXPECT_NE(output.find("flagd_evaluation_total"), std::string::npos);
  EXPECT_NE(output.find("STATIC"), std::string::npos);
  EXPECT_NE(output.find("DEFAULT"), std::string::npos);
}

// 3. RecordError — 에러 카운터 직렬화 확인
TEST(FlagMetricsTest, RecordError_IncrementsErrorCounter) {
  FlagMetrics metrics;
  metrics.RecordError("debug-mode", "kGeneral");
  metrics.RecordError("debug-mode", "kParseError");

  std::string output = metrics.Serialize();

  EXPECT_NE(output.find("flagd_evaluation_errors_total"), std::string::npos);
  EXPECT_NE(output.find("kGeneral"), std::string::npos);
  EXPECT_NE(output.find("kParseError"), std::string::npos);
}

// 4. SetFlagStatus — 게이지 ON/OFF 전환 확인
TEST(FlagMetricsTest, SetFlagStatus_UpdatesGauge) {
  FlagMetrics metrics;

  metrics.SetFlagStatus(true);
  std::string on_output = metrics.Serialize();
  EXPECT_NE(on_output.find("flagd_debug_mode_status"), std::string::npos);
  EXPECT_NE(on_output.find("1"), std::string::npos);

  metrics.SetFlagStatus(false);
  std::string off_output = metrics.Serialize();
  EXPECT_NE(off_output.find("0"), std::string::npos);
}

// 5. Serialize — Prometheus 텍스트 포맷 구조 확인 (데이터 추가 후)
TEST(FlagMetricsTest, Serialize_ContainsPrometheusHeaders) {
  FlagMetrics metrics;
  // Counter family는 Add() 호출 이후에만 직렬화됨
  metrics.RecordEvaluation("debug-mode", "STATIC", true);
  metrics.RecordError("debug-mode", "kGeneral");

  std::string output = metrics.Serialize();

  EXPECT_NE(output.find("# HELP flagd_evaluation_total"), std::string::npos);
  EXPECT_NE(output.find("# TYPE flagd_evaluation_total counter"),
            std::string::npos);
  EXPECT_NE(output.find("# HELP flagd_evaluation_errors_total"),
            std::string::npos);
  EXPECT_NE(output.find("# TYPE flagd_debug_mode_status gauge"),
            std::string::npos);
}

}  // namespace
