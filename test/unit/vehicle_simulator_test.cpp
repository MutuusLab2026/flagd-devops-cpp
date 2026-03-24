#include <gtest/gtest.h>

#include "src/vehicle/vehicle_simulator.h"

namespace {

using flagdemo::vehicle::ObstacleGrid;
using flagdemo::vehicle::SensorData;
using flagdemo::vehicle::VehicleSimulator;

// ─────────────────────────────────────────────
// TC 1: SimulatorState_Initial_CenterLane
// Gate: Gate 2 | Fail Oracle: 초기 상태가 중앙 레인이 아닌 경우 FAIL
// 위험: 초기 위치 오류 → 첫 프레임부터 잘못된 센서 데이터
// ─────────────────────────────────────────────
TEST(SimulatorState, Initial_CenterLane) {
  VehicleSimulator sim;
  SensorData sd = sim.GetSensorData();

  EXPECT_EQ(sd.current_lane, 1);
  EXPECT_DOUBLE_EQ(sd.car_x, 0.0);
  EXPECT_DOUBLE_EQ(sd.speed_kmh, 60.0);
}

// ─────────────────────────────────────────────
// TC 2: SimulatorState_MoveLeft_BoundaryClamp
// Gate: Gate 2 | Fail Oracle: current_lane < 0 시 FAIL
// 위험: 경계 초과 → 배열 범위 밖 접근 (obstacles_[][col<0])
// ─────────────────────────────────────────────
TEST(SimulatorState, MoveLeft_BoundaryClamp) {
  VehicleSimulator sim;

  sim.MoveLeft();   // lane 1 → 0
  sim.MoveLeft();   // lane 0 → 0 (clamp)

  EXPECT_EQ(sim.GetSensorData().current_lane, 0);
}

// ─────────────────────────────────────────────
// TC 3: SimulatorState_MoveRight_BoundaryClamp
// Gate: Gate 2 | Fail Oracle: current_lane > 2 시 FAIL
// 위험: 경계 초과 → 배열 범위 밖 접근
// ─────────────────────────────────────────────
TEST(SimulatorState, MoveRight_BoundaryClamp) {
  VehicleSimulator sim;

  sim.MoveRight();  // lane 1 → 2
  sim.MoveRight();  // lane 2 → 2 (clamp)

  EXPECT_EQ(sim.GetSensorData().current_lane, 2);
}

// ─────────────────────────────────────────────
// TC 4: SimulatorState_MoveLeft_UpdatesCarX
// Gate: Gate 2 | Fail Oracle: car_x와 lane 불일치 시 FAIL
// 위험: 위치-레인 불일치 → 프론트엔드 렌더링 오류
// ─────────────────────────────────────────────
TEST(SimulatorState, MoveLeft_UpdatesCarX) {
  VehicleSimulator sim;
  sim.MoveLeft();

  EXPECT_DOUBLE_EQ(sim.GetSensorData().car_x,
                   VehicleSimulator::kLaneCenters[0]);
}

// ─────────────────────────────────────────────
// TC 5: SimulatorState_MoveRight_UpdatesCarX
// Gate: Gate 2 | Fail Oracle: car_x와 lane 불일치 시 FAIL
// 위험: 위치-레인 불일치
// ─────────────────────────────────────────────
TEST(SimulatorState, MoveRight_UpdatesCarX) {
  VehicleSimulator sim;
  sim.MoveRight();

  EXPECT_DOUBLE_EQ(sim.GetSensorData().car_x,
                   VehicleSimulator::kLaneCenters[2]);
}

// ─────────────────────────────────────────────
// TC 6: SimulatorState_SetLane_ClampsOutOfRange
// Gate: Gate 2 | Fail Oracle: clamp 실패 시 FAIL
// 위험: ADAS가 범위 밖 레인 추천 시 배열 OOB
// ─────────────────────────────────────────────
TEST(SimulatorState, SetLane_ClampsOutOfRange) {
  VehicleSimulator sim;

  sim.SetLane(-1);
  EXPECT_EQ(sim.GetSensorData().current_lane, 0);

  sim.SetLane(99);
  EXPECT_EQ(sim.GetSensorData().current_lane, 2);
}

// ─────────────────────────────────────────────
// TC 7: SimulatorState_Advance_GridProgresses
// Gate: Gate 2 | Fail Oracle: Advance() 후 그리드 상태 동일 시 FAIL
// 위험: 그리드 전진 미작동 → 장애물 정체
// ─────────────────────────────────────────────
TEST(SimulatorState, Advance_GridProgresses) {
  VehicleSimulator sim;

  auto before = sim.GetObstacleGrid().Evaluate(1, false);
  sim.Advance();
  auto after = sim.GetObstacleGrid().Evaluate(1, false);

  // Advance 후 obstacles 목록이 변화해야 함 (shift + 새 row 생성)
  // 최소한 obstacles의 개수 또는 위치가 달라야 한다
  bool changed = (before.obstacles.size() != after.obstacles.size());
  if (!changed && !before.obstacles.empty()) {
    // 크기가 같더라도 위치가 다를 수 있음
    for (size_t i = 0; i < before.obstacles.size(); ++i) {
      if (before.obstacles[i].row != after.obstacles[i].row ||
          before.obstacles[i].col != after.obstacles[i].col) {
        changed = true;
        break;
      }
    }
  }
  EXPECT_TRUE(changed) << "Grid should change after Advance()";
}

// ─────────────────────────────────────────────
// TC 8: SimulatorState_GetSensorData_ReturnsCurrentState
// Gate: Gate 2 | Fail Oracle: 내부 상태와 반환값 불일치 시 FAIL
// 위험: stale 센서 데이터 → ADAS 판단 오류
// ─────────────────────────────────────────────
TEST(SimulatorState, GetSensorData_ReturnsCurrentState) {
  VehicleSimulator sim;
  sim.MoveRight();

  SensorData sd = sim.GetSensorData();

  EXPECT_EQ(sd.current_lane, 2);
  EXPECT_DOUBLE_EQ(sd.car_x, VehicleSimulator::kLaneCenters[2]);
  EXPECT_DOUBLE_EQ(sd.speed_kmh, VehicleSimulator::kDefaultSpeed);
}

}  // namespace
