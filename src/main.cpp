#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>

#include "httplib.h"
#include "nlohmann/json.hpp"
#include "openfeature/openfeature_api.h"
#include "src/flag/feature_gate.h"
#include "src/metrics/flag_metrics.h"
#include "src/provider/flagd_provider.h"
#include "src/provider/httplib_client.h"
#include "src/vehicle/adas_controller.h"
#include "src/vehicle/vehicle_simulator.h"

namespace {

using json = nlohmann::json;

std::string ReadEnv(const char* key, const char* fallback) {
  const char* val = std::getenv(key);
  return val ? std::string(val) : std::string(fallback);
}

json CellsToJson(const std::vector<flagdemo::vehicle::Cell>& cells) {
  json arr = json::array();
  for (const auto& c : cells) {
    json obj;
    obj["row"] = c.row;
    obj["col"] = c.col;
    arr.push_back(obj);
  }
  return arr;
}

}  // namespace

int main() {
  const std::string flagd_host = ReadEnv("FLAGD_HOST", "localhost");
  const int flagd_port = std::atoi(ReadEnv("FLAGD_PORT", "8013").c_str());

  std::cout << "Connecting to flagd at " << flagd_host << ":" << flagd_port
            << std::endl;

  auto metrics = std::make_shared<flagdemo::FlagMetrics>();
  auto http_client =
      std::make_unique<flagdemo::HttplibClient>(flagd_host, flagd_port);
  auto provider = std::make_shared<flagdemo::FlagdProvider>(
      std::move(http_client), metrics);
  auto& api = openfeature::OpenFeatureAPI::GetInstance();
  api.SetProviderAndWait(provider);

  flagdemo::FeatureGate gate(api.GetClient());
  flagdemo::vehicle::VehicleSimulator simulator;

  httplib::Server svr;
  svr.new_task_queue = [] { return new httplib::ThreadPool(16); };

  // CORS middleware.
  svr.set_pre_routing_handler(
      [](const httplib::Request&, httplib::Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        res.set_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
        res.set_header("Access-Control-Allow-Headers", "Content-Type");
        return httplib::Server::HandlerResponse::Unhandled;
      });

  // OPTIONS preflight.
  svr.Options(".*", [](const httplib::Request&, httplib::Response& res) {
    res.set_header("Access-Control-Allow-Origin", "*");
    res.set_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    res.set_header("Access-Control-Allow-Headers", "Content-Type");
    res.status = 204;
  });

  // POST /api/vehicle/move — keyboard input from frontend.
  svr.Post("/api/vehicle/move",
           [&simulator, &gate](const httplib::Request& req,
                               httplib::Response& res) {
             try {
               auto body = json::parse(req.body);
               const std::string direction =
                   body.at("direction").get<std::string>();
               if (direction == "left") {
                 simulator.MoveLeft();
               } else if (direction == "right") {
                 simulator.MoveRight();
               } else if (direction == "up") {
                 const bool flag_on = gate.IsAdasV2Enabled();
                 const flagdemo::vehicle::SensorData s =
                     simulator.GetSensorData();
                 flagdemo::vehicle::AdasResult pre =
                     flagdemo::vehicle::AdasController::Process(
                         s, simulator.GetObstacleGrid(), flag_on);

                 // Flag OFF + 앞 칸에 장애물 → 전진 차단
                 if (!flag_on && pre.collision) {
                   res.set_content(R"({"ok":false,"blocked":true})",
                                   "application/json");
                   return;
                 }

                 simulator.Advance();

                 // Flag ON: Advance 후 DFS → 자동 레인 변경
                 if (flag_on) {
                   const flagdemo::vehicle::SensorData s2 =
                       simulator.GetSensorData();
                   flagdemo::vehicle::AdasResult r =
                       flagdemo::vehicle::AdasController::Process(
                           s2, simulator.GetObstacleGrid(), true);
                   if (r.recommended_lane >= 0) {
                     simulator.SetLane(r.recommended_lane);
                   }
                 }
               }
               res.set_content(R"({"ok":true})", "application/json");
             } catch (const std::exception& e) {
               res.status = 400;
               json err;
               err["error"] = e.what();
               res.set_content(err.dump(), "application/json");
             }
           });

  // GET /api/vehicle/state — 시각화 데이터 반환 (SetLane 없음)
  svr.Get("/api/vehicle/state",
          [&simulator, &gate, &metrics](const httplib::Request&,
                                        httplib::Response& res) {
            const bool flag_enabled = gate.IsAdasV2Enabled();
            const flagdemo::vehicle::SensorData sensor =
                simulator.GetSensorData();

            flagdemo::vehicle::AdasResult result =
                flagdemo::vehicle::AdasController::Process(
                    sensor, simulator.GetObstacleGrid(), flag_enabled);

            metrics->SetFlagStatus(flag_enabled);

            json response;
            response["car_x"]            = sensor.car_x;
            response["current_lane"]      = sensor.current_lane;
            response["speed_kmh"]         = sensor.speed_kmh;
            response["flag_enabled"]      = flag_enabled;
            response["collision"]         = result.collision;
            response["path_found"]        = result.path_found;
            response["recommended_lane"]  = result.recommended_lane;
            response["obstacles"]         = CellsToJson(result.obstacles);
            response["dfs_path"]          = CellsToJson(result.dfs_path);
            response["action"]            = result.action;
            response["severity"]          = result.severity;
            res.set_content(response.dump(), "application/json");
          });

  // GET /api/flag/adas-v2 — current flag value.
  svr.Get("/api/flag/adas-v2",
          [&gate](const httplib::Request&, httplib::Response& res) {
            json response;
            response["flag_key"] = "adas-v2";
            response["value"]    = gate.IsAdasV2Enabled();
            res.set_content(response.dump(), "application/json");
          });

  // POST /api/flag/toggle — toggle adas-v2 in flags.json.
  svr.Post("/api/flag/toggle",
           [](const httplib::Request&, httplib::Response& res) {
             const std::string flags_path =
                 ReadEnv("FLAGS_PATH", "/etc/flagd/flags.json");
             try {
               std::ifstream ifs(flags_path);
               if (!ifs.is_open()) {
                 throw std::runtime_error("Cannot open " + flags_path);
               }
               json flags_json;
               ifs >> flags_json;
               ifs.close();

               auto& variant =
                   flags_json["flags"]["adas-v2"]["defaultVariant"];
               const std::string current   = variant.get<std::string>();
               const std::string new_value = (current == "off") ? "on" : "off";
               variant = new_value;

               std::ofstream ofs(flags_path);
               if (!ofs.is_open()) {
                 throw std::runtime_error("Cannot write " + flags_path);
               }
               ofs << flags_json.dump(2);
               ofs.close();

               json response;
               response["success"]   = true;
               response["new_value"] = new_value;
               res.set_content(response.dump(), "application/json");
             } catch (const std::exception& e) {
               json response;
               response["success"] = false;
               response["error"]   = e.what();
               res.status = 500;
               res.set_content(response.dump(), "application/json");
             }
           });

  // GET /metrics — Prometheus scrape endpoint.
  svr.Get("/metrics", [&metrics](const httplib::Request&,
                                 httplib::Response& res) {
    res.set_content(metrics->Serialize(), "text/plain; version=0.0.4");
  });

  std::cout << "Server starting on port 8080..." << std::endl;
  svr.listen("0.0.0.0", 8080);

  api.Shutdown();
  return 0;
}
