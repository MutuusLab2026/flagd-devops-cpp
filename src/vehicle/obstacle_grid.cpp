#include "src/vehicle/obstacle_grid.h"

#include <cstdlib>
#include <cstring>

namespace flagdemo::vehicle {

ObstacleGrid::ObstacleGrid() : seed_(42) {
  std::memset(obstacles_, false, sizeof(obstacles_));
  std::memset(visited_,   false, sizeof(visited_));

  // rows 1~4 초기 장애물 생성 (row 0 = 차량 시작 위치, 보호)
  for (int r = 1; r < kRows; ++r) {
    GenerateRow(r, 1);  // 초기 레인 1(중앙) 보호
  }
}

void ObstacleGrid::GenerateRow(int row, int protected_col) {
  for (int c = 0; c < kCols; ++c) {
    obstacles_[row][c] = false;
  }
  // 한 행에 최대 2개 장애물, protected_col은 항상 비워둠
  for (int c = 0; c < kCols; ++c) {
    if (c == protected_col) continue;
    // srand 대신 간단한 LCG로 결정론적 랜덤
    seed_ = seed_ * 1664525u + 1013904223u;
    double chance = static_cast<double>(seed_ & 0xFFFF) / 0xFFFF;
    obstacles_[row][c] = (chance < kObstacleChance);
  }
}

void ObstacleGrid::Advance(int current_lane) {
  // row[i] = row[i+1] (shift down)
  for (int r = 0; r < kRows - 1; ++r) {
    for (int c = 0; c < kCols; ++c) {
      obstacles_[r][c] = obstacles_[r + 1][c];
    }
  }
  // 새 row[4] 생성 (current_lane 보호)
  GenerateRow(kRows - 1, current_lane);
  // row[0]은 항상 비워둠 (차량 위치)
  for (int c = 0; c < kCols; ++c) {
    obstacles_[0][c] = false;
  }
}

bool ObstacleGrid::IsValid(int row, int col) const {
  if (row < 0 || row >= kRows) return false;
  if (col < 0 || col >= kCols) return false;
  if (obstacles_[row][col])    return false;
  if (visited_[row][col])      return false;
  return true;
}

void ObstacleGrid::ResetVisited() {
  std::memset(visited_, false, sizeof(visited_));
}

bool ObstacleGrid::DfsFind(int row, int col, std::vector<Cell>& path) {
  if (!IsValid(row, col)) return false;

  visited_[row][col] = true;
  path.push_back({row, col});

  // 목표: 최전방 행 도달
  if (row == kRows - 1) return true;

  // 이동 방향: 정면(row+1), 좌상(row+1,col-1), 우상(row+1,col+1)
  const int dr[] = {1,  1,  1};
  const int dc[] = {0, -1,  1};

  for (int i = 0; i < 3; ++i) {
    if (DfsFind(row + dr[i], col + dc[i], path)) return true;
  }

  path.pop_back();
  return false;
}

GridResult ObstacleGrid::Evaluate(int current_lane, bool adas_enabled) {
  GridResult result;
  result.collision        = false;
  result.path_found       = false;
  result.recommended_lane = -1;

  // 장애물 목록 수집
  for (int r = 0; r < kRows; ++r) {
    for (int c = 0; c < kCols; ++c) {
      if (obstacles_[r][c]) {
        result.obstacles.push_back({r, c});
      }
    }
  }

  if (!adas_enabled) {
    // Flag OFF: row[1](다음 전진 칸)에 장애물이 있으면 충돌
    result.collision = obstacles_[1][current_lane];
    return result;
  }

  // Flag ON: DFS 경로 탐색
  ResetVisited();
  std::vector<Cell> path;
  result.path_found = DfsFind(0, current_lane, path);

  if (result.path_found && path.size() >= 2) {
    result.dfs_path         = path;
    result.recommended_lane = path[1].col;  // 다음 한 스텝 권장 레인
  }

  return result;
}

}  // namespace flagdemo::vehicle
