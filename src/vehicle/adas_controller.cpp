#include "src/vehicle/adas_controller.h"

namespace flagdemo::vehicle {

AdasResult AdasController::ProcessV1(const SensorData& data,
                                      ObstacleGrid& grid) {
  GridResult gr = grid.Evaluate(data.current_lane, false);

  AdasResult result;
  result.collision        = gr.collision;
  result.path_found       = false;
  result.recommended_lane = -1;
  result.obstacles        = gr.obstacles;
  result.action           = gr.collision ? "collision" : "none";
  result.severity         = gr.collision ? "critical"  : "safe";
  return result;
}

AdasResult AdasController::ProcessV2(const SensorData& data,
                                      ObstacleGrid& grid) {
  GridResult gr = grid.Evaluate(data.current_lane, true);

  AdasResult result;
  result.collision        = false;
  result.path_found       = gr.path_found;
  result.recommended_lane = gr.recommended_lane;
  result.obstacles        = gr.obstacles;
  result.dfs_path         = gr.dfs_path;
  result.action           = gr.path_found ? "dfs_navigate" : "none";
  result.severity         = "safe";
  return result;
}

AdasResult AdasController::Process(const SensorData& data,
                                    ObstacleGrid& grid,
                                    bool adas_enabled) {
  return adas_enabled ? ProcessV2(data, grid) : ProcessV1(data, grid);
}

}  // namespace flagdemo::vehicle
