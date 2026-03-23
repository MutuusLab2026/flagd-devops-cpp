#include "src/vehicle/vehicle_simulator.h"

#include <algorithm>

namespace flagdemo::vehicle {

constexpr double VehicleSimulator::kLaneCenters[kNumLanes];

VehicleSimulator::VehicleSimulator()
    : current_lane_(1),
      car_x_(kLaneCenters[1]),
      speed_kmh_(kDefaultSpeed) {}

void VehicleSimulator::MoveLeft() {
  std::lock_guard<std::mutex> lock(mu_);
  current_lane_ = std::max(0, current_lane_ - 1);
  car_x_        = kLaneCenters[current_lane_];
}

void VehicleSimulator::MoveRight() {
  std::lock_guard<std::mutex> lock(mu_);
  current_lane_ = std::min(kNumLanes - 1, current_lane_ + 1);
  car_x_        = kLaneCenters[current_lane_];
}

void VehicleSimulator::Advance() {
  std::lock_guard<std::mutex> lock(mu_);
  grid_.Advance(current_lane_);
}

void VehicleSimulator::SetLane(int lane) {
  std::lock_guard<std::mutex> lock(mu_);
  current_lane_ = std::clamp(lane, 0, kNumLanes - 1);
  car_x_        = kLaneCenters[current_lane_];
}

SensorData VehicleSimulator::GetSensorData() const {
  std::lock_guard<std::mutex> lock(mu_);
  return {current_lane_, car_x_, speed_kmh_};
}

ObstacleGrid& VehicleSimulator::GetObstacleGrid() {
  return grid_;
}

}  // namespace flagdemo::vehicle
