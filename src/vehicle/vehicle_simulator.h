#ifndef FLAG_DEMO_SRC_VEHICLE_VEHICLE_SIMULATOR_H_
#define FLAG_DEMO_SRC_VEHICLE_VEHICLE_SIMULATOR_H_

#include <mutex>

#include "src/vehicle/adas_controller.h"
#include "src/vehicle/obstacle_grid.h"

namespace flagdemo::vehicle {

class VehicleSimulator {
 public:
  static constexpr int    kNumLanes        = 3;
  static constexpr double kMoveStep        = 0.3;
  static constexpr double kDefaultSpeed    = 60.0;

  // 레인 0,1,2 의 도로 중심 기준 car_x (m)
  static constexpr double kLaneCenters[kNumLanes] = {-3.5, 0.0, 3.5};

  VehicleSimulator();

  void MoveLeft();
  void MoveRight();
  void Advance();           // ↑ 키: 그리드 한 행 전진
  void SetLane(int lane);   // ADAS 자동 레인 변경

  SensorData   GetSensorData() const;
  ObstacleGrid& GetObstacleGrid();

 private:
  mutable std::mutex mu_;
  int    current_lane_;
  double car_x_;
  double speed_kmh_;
  ObstacleGrid grid_;
};

}  // namespace flagdemo::vehicle

#endif  // FLAG_DEMO_SRC_VEHICLE_VEHICLE_SIMULATOR_H_
