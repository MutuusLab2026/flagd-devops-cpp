#include <gtest/gtest.h>

#include <cstring>
#include <set>
#include <utility>
#include <vector>

#include "src/vehicle/obstacle_grid.h"

using flagdemo::vehicle::Cell;
using flagdemo::vehicle::GridResult;
using flagdemo::vehicle::ObstacleGrid;

// ─────────────────────────────────────────────
// Helper: DFS 경로 속성 검증 (설계 원칙 5 — 비정상 케이스 포함)
// ─────────────────────────────────────────────
static void AssertPathValid(const std::vector<Cell>& path) {
  ASSERT_GE(path.size(), 2u);

  // (1) 셀 중복 없음
  std::set<std::pair<int,int>> seen;
  for (const auto& c : path) {
    EXPECT_TRUE(seen.insert({c.row, c.col}).second)
        << "Duplicate cell at (" << c.row << "," << c.col << ")";
  }

  // (2) row 단조 증가 (후진 없음)
  for (size_t i = 1; i < path.size(); ++i) {
    EXPECT_EQ(path[i].row, path[i - 1].row + 1)
        << "Row not monotonically increasing at step " << i;
  }

  // (3) 경로 연속성: |col diff| <= 1
  for (size_t i = 1; i < path.size(); ++i) {
    int col_diff = std::abs(path[i].col - path[i - 1].col);
    EXPECT_LE(col_diff, 1)
        << "Col jump > 1 at step " << i;
  }
}

// ─────────────────────────────────────────────
// Fixture: friend class로 obstacles_ 직접 제어
// (글로벌 스코프에 선언하여 friend class ::ObstacleGridTest 와 매칭)
// ─────────────────────────────────────────────
class ObstacleGridTest : public ::testing::Test {
 protected:
  // 모든 장애물 제거 (클리어 그리드)
  void ClearGrid(ObstacleGrid& grid) {
    std::memset(grid.obstacles_, false, sizeof(grid.obstacles_));
  }

  // 특정 셀에 장애물 설정
  void SetObstacle(ObstacleGrid& grid, int row, int col, bool value) {
    grid.obstacles_[row][col] = value;
  }

  // 장애물 읽기
  bool GetObstacle(const ObstacleGrid& grid, int row, int col) const {
    return grid.obstacles_[row][col];
  }
};

namespace {

// ─────────────────────────────────────────────
// TC 1: GridState_InitialGrid_Row0Clear
// Gate: Gate 2 | Fail Oracle: row 0에 장애물 존재 시 FAIL
// 위험: 초기 상태가 오염되면 차량 시작 위치에서 즉시 충돌
// ─────────────────────────────────────────────
TEST_F(ObstacleGridTest, GridState_InitialGrid_Row0Clear) {
  ObstacleGrid grid;

  for (int c = 0; c < ObstacleGrid::kCols; ++c) {
    EXPECT_FALSE(GetObstacle(grid, 0, c))
        << "Row 0, col " << c << " should be clear at init";
  }
}

// ─────────────────────────────────────────────
// TC 2: GridState_Advance_ShiftsRowsDown
// Gate: Gate 2 | Fail Oracle: shift 후 obstacles_[1][0]!=true 시 FAIL
// 위험: Advance 로직 오류 시 장애물이 사라지거나 복제됨
// 주의: row[0]은 Advance() step 3에서 항상 false로 덮어쓰므로
//       row[2]→row[1] shift를 검증한다.
// ─────────────────────────────────────────────
TEST_F(ObstacleGridTest, GridState_Advance_ShiftsRowsDown) {
  ObstacleGrid grid;
  ClearGrid(grid);
  SetObstacle(grid, 2, 0, true);

  grid.Advance(1);

  EXPECT_TRUE(GetObstacle(grid, 1, 0))
      << "Obstacle at row 2 should shift to row 1 after Advance";
}

// ─────────────────────────────────────────────
// TC 3: GridState_Advance_ProtectsCurrentLane
// Gate: Gate 2 | Fail Oracle: 보호 레인에 장애물 생성 시 FAIL
// 위험: 보호 로직 깨지면 현재 차선에 장애물 생성 → 즉시 충돌
// ─────────────────────────────────────────────
TEST_F(ObstacleGridTest, GridState_Advance_ProtectsCurrentLane) {
  ObstacleGrid grid;

  for (int i = 0; i < 10; ++i) {
    grid.Advance(1);
    EXPECT_FALSE(GetObstacle(grid, ObstacleGrid::kRows - 1, 1))
        << "Protected lane (col 1) should never have obstacle at new row, "
        << "iteration " << i;
  }
}

// ─────────────────────────────────────────────
// TC 4: DfsCorrectness_ClearGrid_PathFoundAndValid
// Gate: Gate 2 | Fail Oracle: 경로 미발견 또는 경로 속성 위반 시 FAIL
// 위험: DFS가 정상 그리드에서 실패하면 ADAS 회피 기능 무력화
// ─────────────────────────────────────────────
TEST_F(ObstacleGridTest, DfsCorrectness_ClearGrid_PathFoundAndValid) {
  ObstacleGrid grid;
  ClearGrid(grid);

  GridResult result = grid.Evaluate(1, true);

  EXPECT_TRUE(result.path_found);
  EXPECT_NE(result.recommended_lane, -1);
  ASSERT_NO_FATAL_FAILURE(AssertPathValid(result.dfs_path));
}

// ─────────────────────────────────────────────
// TC 5: DfsCorrectness_BlockedGrid_NoPath
// Gate: Gate 2 | Fail Oracle: 완전 차단 그리드에서 경로 발견 시 FAIL
// 위험: 존재하지 않는 경로를 반환하면 차량이 장애물로 돌진
// ─────────────────────────────────────────────
TEST_F(ObstacleGridTest, DfsCorrectness_BlockedGrid_NoPath) {
  ObstacleGrid grid;
  ClearGrid(grid);

  // row 1~4 모든 셀에 장애물 배치
  for (int r = 1; r < ObstacleGrid::kRows; ++r) {
    for (int c = 0; c < ObstacleGrid::kCols; ++c) {
      SetObstacle(grid, r, c, true);
    }
  }

  GridResult result = grid.Evaluate(1, true);

  EXPECT_FALSE(result.path_found);
  EXPECT_EQ(result.recommended_lane, -1);
}

// ─────────────────────────────────────────────
// TC 6: DfsCorrectness_DiagonalPath_NavigatesAndValid
// Gate: Gate 2 | Fail Oracle: 대각선 경로 미탐색 또는 경로 속성 위반 시 FAIL
// 위험: 대각선 이동이 안 되면 직진만 가능 → 회피 범위 축소
// ─────────────────────────────────────────────
TEST_F(ObstacleGridTest, DfsCorrectness_DiagonalPath_NavigatesAndValid) {
  ObstacleGrid grid;
  ClearGrid(grid);

  // row 1의 col 1(직진 경로)만 차단 → 대각선으로 우회 필요
  SetObstacle(grid, 1, 1, true);

  GridResult result = grid.Evaluate(1, true);

  EXPECT_TRUE(result.path_found);
  ASSERT_NO_FATAL_FAILURE(AssertPathValid(result.dfs_path));

  // 대각선 이동 포함 확인: path에 col 변경이 있어야 함
  bool has_diagonal = false;
  for (size_t i = 1; i < result.dfs_path.size(); ++i) {
    if (result.dfs_path[i].col != result.dfs_path[i - 1].col) {
      has_diagonal = true;
      break;
    }
  }
  EXPECT_TRUE(has_diagonal) << "Path should include diagonal movement";
}

// ─────────────────────────────────────────────
// TC 7: SafetyBoundary_FlagOff_CollisionDetected
// Gate: Gate 2 | Fail Oracle: 장애물 있는데 collision=false 시 FAIL
// 위험: Flag OFF에서 충돌 미감지 → 장애물 경고 없이 주행
// ─────────────────────────────────────────────
TEST_F(ObstacleGridTest, SafetyBoundary_FlagOff_CollisionDetected) {
  ObstacleGrid grid;
  ClearGrid(grid);
  SetObstacle(grid, 1, 1, true);

  GridResult result = grid.Evaluate(1, false);

  EXPECT_TRUE(result.collision);
}

// ─────────────────────────────────────────────
// TC 8: SafetyBoundary_FlagOff_NoObstacle_NoCollision
// Gate: Gate 2 | Fail Oracle: 장애물 없는데 collision=true 시 FAIL
// 위험: 오탐지 → 불필요한 경고로 사용자 신뢰도 하락
// ─────────────────────────────────────────────
TEST_F(ObstacleGridTest, SafetyBoundary_FlagOff_NoObstacle_NoCollision) {
  ObstacleGrid grid;
  ClearGrid(grid);

  GridResult result = grid.Evaluate(1, false);

  EXPECT_FALSE(result.collision);
}

// ─────────────────────────────────────────────
// TC 9: DfsCorrectness_ConsecutiveCalls_ResetVisited
// Gate: Gate 2 | Fail Oracle: 두 번째 호출에서 path_found==false 시 FAIL
// 위험: ResetVisited() 누락 회귀 → 연속 DFS에서 경로 탐색 실패
// 회귀 TC: 원본 예제 버그(ResetVisited 누락) 수정 검증
// ─────────────────────────────────────────────
TEST_F(ObstacleGridTest, DfsCorrectness_ConsecutiveCalls_ResetVisited) {
  ObstacleGrid grid;
  ClearGrid(grid);

  GridResult first = grid.Evaluate(1, true);
  ASSERT_TRUE(first.path_found) << "First call should find path";

  GridResult second = grid.Evaluate(1, true);
  EXPECT_TRUE(second.path_found)
      << "Second consecutive call must also find path (ResetVisited regression)";
}

// ─────────────────────────────────────────────
// TC 10: DfsCorrectness_AllLanesBlocked_Row1_NoPath
// Gate: Gate 2 | Fail Oracle: row 1 완전 차단인데 경로 발견 시 FAIL
// 위험: 첫 번째 행 차단을 무시하면 차량이 장애물 구간 진입
// ─────────────────────────────────────────────
TEST_F(ObstacleGridTest, DfsCorrectness_AllLanesBlocked_Row1_NoPath) {
  ObstacleGrid grid;
  ClearGrid(grid);

  // row 1의 모든 레인 차단
  SetObstacle(grid, 1, 0, true);
  SetObstacle(grid, 1, 1, true);
  SetObstacle(grid, 1, 2, true);

  GridResult result = grid.Evaluate(0, true);

  EXPECT_FALSE(result.path_found);
  EXPECT_EQ(result.recommended_lane, -1);
}

}  // namespace
