#ifndef FLAG_DEMO_SRC_VEHICLE_ADAS_CONTROLLER_H_
#define FLAG_DEMO_SRC_VEHICLE_ADAS_CONTROLLER_H_

#include <string>
#include <vector>

#include "src/vehicle/obstacle_grid.h"

namespace flagdemo::vehicle {

struct SensorData {
  int    current_lane;  // 0=좌, 1=중, 2=우
  double car_x;         // 부드러운 애니메이션용 위치 (m)
  double speed_kmh;
};

struct AdasResult {
  bool   collision;           // Flag OFF: 장애물 셀 진입
  bool   path_found;          // Flag ON: DFS 경로 탐색 성공
  int    recommended_lane;    // Flag ON: 다음 권장 레인 (-1 = 없음)
  std::vector<Cell> obstacles;
  std::vector<Cell> dfs_path;
  std::string action;    // "none" | "collision" | "dfs_navigate"
  std::string severity;  // "safe" | "critical"
};

class AdasController {
 public:
  // Flag OFF: 충돌 체크만 (자율 회피 없음)
  static AdasResult ProcessV1(const SensorData& data,
                               ObstacleGrid& grid);

  // Flag ON: DFS 경로 탐색 + 권장 레인 반환
  static AdasResult ProcessV2(const SensorData& data,
                               ObstacleGrid& grid);

  // flag_enabled 값에 따라 V1 또는 V2 호출
  static AdasResult Process(const SensorData& data,
                             ObstacleGrid& grid,
                             bool adas_enabled);
};

}  // namespace flagdemo::vehicle

#endif  // FLAG_DEMO_SRC_VEHICLE_ADAS_CONTROLLER_H_
