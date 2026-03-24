#include <gtest/gtest.h>

#include <cstring>

#include "src/vehicle/adas_controller.h"
#include "src/vehicle/obstacle_grid.h"

using flagdemo::vehicle::AdasController;
using flagdemo::vehicle::AdasResult;
using flagdemo::vehicle::ObstacleGrid;
using flagdemo::vehicle::SensorData;

// ─────────────────────────────────────────────
// Fixture: friend class로 obstacles_ 직접 제어
// ─────────────────────────────────────────────
class AdasControllerTest : public ::testing::Test {
 protected:
  void ClearGrid(ObstacleGrid& grid) {
    std::memset(grid.obstacles_, false, sizeof(grid.obstacles_));
  }

  void SetObstacle(ObstacleGrid& grid, int row, int col, bool value) {
    grid.obstacles_[row][col] = value;
  }

  SensorData MakeSensor(int lane) {
    return SensorData{lane, 0.0, 60.0};
  }
};

namespace {

// ─────────────────────────────────────────────
// TC 1: FlagContract_FlagOff_ObstacleAhead_CollisionDetected
// Gate: Gate 2 | 분기(2) OFF, (5) Kill경로
// Fail Oracle: Flag OFF + 장애물인데 collision=false 시 FAIL
// 위험: Kill-switch 발동 후에도 충돌 미감지 → 안전 사고
// ─────────────────────────────────────────────
TEST_F(AdasControllerTest, FlagContract_FlagOff_ObstacleAhead_CollisionDetected) {
  ObstacleGrid grid;
  ClearGrid(grid);
  SetObstacle(grid, 1, 1, true);

  AdasResult r = AdasController::Process(MakeSensor(1), grid, false);

  EXPECT_TRUE(r.collision);
  EXPECT_EQ(r.action, "collision");
  EXPECT_EQ(r.severity, "critical");
}

// ─────────────────────────────────────────────
// TC 2: FlagContract_FlagOn_ObstacleAhead_DfsNavigate
// Gate: Gate 2 | 분기(2) ON
// Fail Oracle: Flag ON인데 DFS 미작동 시 FAIL
// 위험: ADAS 활성화 상태에서 회피 실패
// ─────────────────────────────────────────────
TEST_F(AdasControllerTest, FlagContract_FlagOn_ObstacleAhead_DfsNavigate) {
  ObstacleGrid grid;
  ClearGrid(grid);
  SetObstacle(grid, 1, 1, true);  // 직진 차단, col 0 열림

  AdasResult r = AdasController::Process(MakeSensor(1), grid, true);

  EXPECT_TRUE(r.path_found);
  EXPECT_EQ(r.action, "dfs_navigate");
  EXPECT_FALSE(r.collision);
}

// ─────────────────────────────────────────────
// TC 3: FlagContract_FlagOff_NoObstacle_ActionNone
// Gate: Gate 2 | 분기(2) OFF
// Fail Oracle: 장애물 없는데 collision=true 시 FAIL
// 위험: 오탐지로 인한 불필요한 경고
// ─────────────────────────────────────────────
TEST_F(AdasControllerTest, FlagContract_FlagOff_NoObstacle_ActionNone) {
  ObstacleGrid grid;
  ClearGrid(grid);

  AdasResult r = AdasController::Process(MakeSensor(1), grid, false);

  EXPECT_FALSE(r.collision);
  EXPECT_EQ(r.action, "none");
  EXPECT_EQ(r.severity, "safe");
}

// ─────────────────────────────────────────────
// TC 4: FlagContract_FlagOn_ClearGrid_PathFound
// Gate: Gate 2 | 분기(2) ON
// Fail Oracle: 클리어 그리드에서 경로 미발견 시 FAIL
// 위험: 정상 상태에서 ADAS 오작동
// ─────────────────────────────────────────────
TEST_F(AdasControllerTest, FlagContract_FlagOn_ClearGrid_PathFound) {
  ObstacleGrid grid;
  ClearGrid(grid);

  AdasResult r = AdasController::Process(MakeSensor(1), grid, true);

  EXPECT_TRUE(r.path_found);
  EXPECT_EQ(r.action, "dfs_navigate");
  EXPECT_GE(r.recommended_lane, 0);
}

// ─────────────────────────────────────────────
// TC 5: FlagContract_SameInput_DifferentFlag_DifferentResult
// Gate: Gate 2 | 분기(2) — Flag 기준 2: 동일 입력 + ON/OFF → 결과 상이
// Fail Oracle: 두 결과가 동일하면 Flag가 무의미 → TC 설계 오류
// 위험: Flag 전환이 동작에 영향을 미치지 않으면 전체 시스템 무의미
// ─────────────────────────────────────────────
TEST_F(AdasControllerTest, FlagContract_SameInput_DifferentFlag_DifferentResult) {
  ObstacleGrid grid_off;
  ClearGrid(grid_off);
  SetObstacle(grid_off, 1, 1, true);

  ObstacleGrid grid_on;
  ClearGrid(grid_on);
  SetObstacle(grid_on, 1, 1, true);

  AdasResult r_off = AdasController::Process(MakeSensor(1), grid_off, false);
  AdasResult r_on  = AdasController::Process(MakeSensor(1), grid_on, true);

  EXPECT_NE(r_off.action, r_on.action)
      << "Same input with different flag must produce different actions";
}

// ─────────────────────────────────────────────
// TC 6: SafetyBoundary_FlagOff_Collision_SeverityCritical
// Gate: Gate 2 | 분기(5) Kill경로
// Fail Oracle: 충돌인데 severity!="critical" 시 FAIL
// 위험: 심각도 미표시 → UI에서 경고 레벨 결정 불가
// ─────────────────────────────────────────────
TEST_F(AdasControllerTest, SafetyBoundary_FlagOff_Collision_SeverityCritical) {
  ObstacleGrid grid;
  ClearGrid(grid);
  SetObstacle(grid, 1, 1, true);

  AdasResult r = AdasController::Process(MakeSensor(1), grid, false);

  EXPECT_TRUE(r.collision);
  EXPECT_EQ(r.severity, "critical");
}

// ─────────────────────────────────────────────
// TC 7: SafetyBoundary_FlagOn_AlwaysSafe
// Gate: Gate 2 | 분기(2) ON
// Fail Oracle: Flag ON인데 severity!="safe" 시 FAIL
// 위험: ADAS 활성 상태에서 잘못된 심각도 표시
// ─────────────────────────────────────────────
TEST_F(AdasControllerTest, SafetyBoundary_FlagOn_AlwaysSafe) {
  ObstacleGrid grid;
  ClearGrid(grid);
  SetObstacle(grid, 1, 1, true);

  AdasResult r = AdasController::Process(MakeSensor(1), grid, true);

  EXPECT_EQ(r.severity, "safe");
}

// ─────────────────────────────────────────────
// TC 8: FlagContract_FlagOn_BlockedGrid_NoPathFound
// Gate: Gate 2 | 분기(2) ON
// Fail Oracle: 완전 차단인데 path_found==true 시 FAIL
// 위험: 불가능한 경로 추천 → 차량 돌진
// ─────────────────────────────────────────────
TEST_F(AdasControllerTest, FlagContract_FlagOn_BlockedGrid_NoPathFound) {
  ObstacleGrid grid;
  ClearGrid(grid);
  for (int r = 1; r < ObstacleGrid::kRows; ++r)
    for (int c = 0; c < ObstacleGrid::kCols; ++c)
      SetObstacle(grid, r, c, true);

  AdasResult result = AdasController::Process(MakeSensor(1), grid, true);

  EXPECT_FALSE(result.path_found);
  EXPECT_EQ(result.action, "none");
  EXPECT_EQ(result.recommended_lane, -1);
}

// ─────────────────────────────────────────────
// TC 9: FlagContract_ProcessDispatch_TrueCallsV2
// Gate: Gate 2 | 분기(2)
// Fail Oracle: dispatch 결과 불일치 시 FAIL
// 위험: Process()가 잘못된 버전을 호출
// ─────────────────────────────────────────────
TEST_F(AdasControllerTest, FlagContract_ProcessDispatch_TrueCallsV2) {
  ObstacleGrid grid1, grid2, grid3, grid4;
  ClearGrid(grid1); ClearGrid(grid2); ClearGrid(grid3); ClearGrid(grid4);

  SensorData sd = MakeSensor(1);

  AdasResult via_process_on = AdasController::Process(sd, grid1, true);
  AdasResult via_v2         = AdasController::ProcessV2(sd, grid2);
  EXPECT_EQ(via_process_on.action, via_v2.action);
  EXPECT_EQ(via_process_on.path_found, via_v2.path_found);

  AdasResult via_process_off = AdasController::Process(sd, grid3, false);
  AdasResult via_v1          = AdasController::ProcessV1(sd, grid4);
  EXPECT_EQ(via_process_off.action, via_v1.action);
  EXPECT_EQ(via_process_off.collision, via_v1.collision);
}

// ─────────────────────────────────────────────
// TC 10: SafetyBoundary_AllLanes_FlagOff_CollisionCheck
// Gate: Gate 2 | 분기(2) OFF — defense in depth
// Fail Oracle: 어떤 레인에서든 collision=false 시 FAIL
// 위험: 특정 레인에서만 충돌 미감지 (경계값 버그)
// ─────────────────────────────────────────────
TEST_F(AdasControllerTest, SafetyBoundary_AllLanes_FlagOff_CollisionCheck) {
  for (int lane = 0; lane < ObstacleGrid::kCols; ++lane) {
    ObstacleGrid grid;
    ClearGrid(grid);
    SetObstacle(grid, 1, lane, true);

    AdasResult r = AdasController::Process(MakeSensor(lane), grid, false);

    EXPECT_TRUE(r.collision)
        << "Collision not detected at lane " << lane;
  }
}

}  // namespace
