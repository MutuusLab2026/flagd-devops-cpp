#ifndef FLAG_DEMO_SRC_VEHICLE_OBSTACLE_GRID_H_
#define FLAG_DEMO_SRC_VEHICLE_OBSTACLE_GRID_H_

#include <vector>

class ObstacleGridTest;
class AdasControllerTest;

namespace flagdemo::vehicle {

struct Cell {
  int row;
  int col;
};

struct GridResult {
  bool collision;               // Flag OFF: 장애물 셀 진입
  bool path_found;              // Flag ON: DFS 경로 탐색 성공
  int  recommended_lane;        // Flag ON: 다음 권장 레인 (-1 = 없음)
  std::vector<Cell> obstacles;  // 현재 그리드 장애물 위치
  std::vector<Cell> dfs_path;   // DFS 전체 경로 (Flag ON)
};

class ObstacleGrid {
 public:
  static constexpr int    kRows           = 5;
  static constexpr int    kCols           = 3;
  static constexpr double kObstacleChance = 0.20;

  ObstacleGrid();

  // 그리드 한 행 전진: rows shift down, 새 row[4] 생성
  void Advance(int current_lane);

  // Flag OFF: 충돌 체크 / Flag ON: DFS 경로 탐색
  GridResult Evaluate(int current_lane, bool adas_enabled);

 private:
  friend class ::ObstacleGridTest;
  friend class ::AdasControllerTest;

  // DFS: (row,col) → row==kRows-1 도달 목표
  bool DfsFind(int row, int col, std::vector<Cell>& path);
  bool IsValid(int row, int col) const;
  void ResetVisited();
  void GenerateRow(int row, int protected_col);

  bool obstacles_[kRows][kCols];
  bool visited_[kRows][kCols];
  unsigned seed_;
};

}  // namespace flagdemo::vehicle

#endif  // FLAG_DEMO_SRC_VEHICLE_OBSTACLE_GRID_H_
