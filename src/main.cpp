#include <atomic>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <deque>
#include <iostream>
#include <memory>
#include <mutex>
#include <random>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "httplib.h"
#include "nlohmann/json.hpp"
#include "openfeature/openfeature_api.h"
#include "src/metrics/flag_metrics.h"
#include "src/provider/flagd_provider.h"
#include "src/provider/httplib_client.h"

namespace {

using json = nlohmann::json;

// Log entry with level and message.
struct LogEntry {
  std::string timestamp;
  std::string level;
  std::string message;
};

// Thread-safe log buffer.
class LogBuffer {
 public:
  void Push(LogEntry entry) {
    std::lock_guard<std::mutex> lock(mu_);
    entries_.push_back(std::move(entry));
    if (entries_.size() > 500) {
      entries_.pop_front();
    }
  }

  std::vector<LogEntry> GetSince(size_t last_id) const {
    std::lock_guard<std::mutex> lock(mu_);
    std::vector<LogEntry> result;
    if (last_id < entries_.size()) {
      for (size_t i = last_id; i < entries_.size(); ++i) {
        result.push_back(entries_[i]);
      }
    }
    return result;
  }

  size_t Size() const {
    std::lock_guard<std::mutex> lock(mu_);
    return entries_.size();
  }

 private:
  mutable std::mutex mu_;
  std::deque<LogEntry> entries_;
};

std::string CurrentTimestamp() {
  auto now = std::chrono::system_clock::now();
  auto t = std::chrono::system_clock::to_time_t(now);
  auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                now.time_since_epoch()) %
            1000;
  std::tm tm_buf;
  localtime_r(&t, &tm_buf);
  char buf[16];
  std::snprintf(buf, sizeof(buf), "%02d:%02d:%02d.%03d", tm_buf.tm_hour,
                tm_buf.tm_min, tm_buf.tm_sec, static_cast<int>(ms.count()));
  return std::string(buf);
}

// Simulates DB replica health check logs.
void LogSimulator(LogBuffer& buffer, std::atomic<bool>& running) {
  std::mt19937 rng(std::random_device{}());
  std::uniform_int_distribution<int> scenario_dist(0, 9);
  int request_counter = 8800;

  while (running.load()) {
    int scenario = scenario_dist(rng);

    if (scenario <= 2) {
      // DB query (DEBUG)
      buffer.Push({CurrentTimestamp(), "DEBUG",
                   "DB query: SELECT * FROM users LIMIT 10"});
      std::this_thread::sleep_for(std::chrono::milliseconds(200));
      buffer.Push(
          {CurrentTimestamp(), "DEBUG", "Query took 12ms, 10 rows returned"});
    } else if (scenario <= 4) {
      // Health check (INFO)
      buffer.Push(
          {CurrentTimestamp(), "INFO", "Health check passed for replica-1"});
      std::this_thread::sleep_for(std::chrono::milliseconds(100));
      buffer.Push(
          {CurrentTimestamp(), "INFO", "Health check passed for replica-2"});
    } else if (scenario <= 5) {
      // Slow health check (WARN)
      buffer.Push(
          {CurrentTimestamp(), "WARN", "replica-3 health check slow (980ms)"});
    } else if (scenario <= 7) {
      // Connection timeout (ERROR + DEBUG retry)
      buffer.Push({CurrentTimestamp(), "DEBUG",
                   "Retrying connection to replica-3..."});
      std::this_thread::sleep_for(std::chrono::milliseconds(300));
      buffer.Push(
          {CurrentTimestamp(), "DEBUG", "TCP handshake attempt #1"});
      std::this_thread::sleep_for(std::chrono::milliseconds(500));
      buffer.Push(
          {CurrentTimestamp(), "ERROR", "Connection timeout to DB replica-3"});
      buffer.Push({CurrentTimestamp(), "DEBUG",
                   "Fallback to replica-1 for read queries"});
    } else {
      // Request routing (INFO)
      ++request_counter;
      buffer.Push({CurrentTimestamp(), "INFO",
                   "Request #" + std::to_string(request_counter) +
                       " routed to replica-1"});
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(800 + (rng() % 400)));
  }
}

}  // namespace

int main() {
  // Read flagd connection info from environment.
  std::string flagd_host =
      std::getenv("FLAGD_HOST") ? std::getenv("FLAGD_HOST") : "localhost";
  int flagd_port =
      std::getenv("FLAGD_PORT") ? std::atoi(std::getenv("FLAGD_PORT")) : 8013;

  std::cout << "Connecting to flagd at " << flagd_host << ":" << flagd_port
            << std::endl;

  // Set up OpenFeature with FlagdProvider + Prometheus metrics.
  auto metrics = std::make_shared<flagdemo::FlagMetrics>();
  auto http_client =
      std::make_unique<flagdemo::HttplibClient>(flagd_host, flagd_port);
  auto provider = std::make_shared<flagdemo::FlagdProvider>(
      std::move(http_client), metrics);
  auto& api = openfeature::OpenFeatureAPI::GetInstance();
  api.SetProviderAndWait(provider);
  auto client = api.GetClient();

  // Start log simulator.
  LogBuffer log_buffer;
  std::atomic<bool> running{true};
  std::thread simulator_thread(LogSimulator, std::ref(log_buffer),
                               std::ref(running));

  httplib::Server svr;
  svr.new_task_queue = [] { return new httplib::ThreadPool(16); };

  // CORS middleware.
  svr.set_pre_routing_handler([](const httplib::Request&, httplib::Response& res) {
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

  // GET /api/flag/debug-mode — query the feature flag.
  svr.Get("/api/flag/debug-mode",
          [&client](const httplib::Request&, httplib::Response& res) {
            bool value = client->GetBooleanValue("debug-mode", false);
            json response;
            response["flag_key"] = "debug-mode";
            response["value"] = value;
            res.set_content(response.dump(), "application/json");
          });

  // GET /api/logs — SSE stream of log entries filtered by flag.
  svr.Get("/api/logs",
          [&client, &log_buffer](const httplib::Request&,
                                 httplib::Response& res) {
            res.set_header("Content-Type", "text/event-stream");
            res.set_header("Cache-Control", "no-cache");
            res.set_header("Connection", "keep-alive");

            size_t last_id = log_buffer.Size();

            res.set_chunked_content_provider(
                "text/event-stream",
                [&client, &log_buffer, last_id](
                    size_t /*offset*/, httplib::DataSink& sink) mutable {
                  while (true) {
                    bool debug_mode =
                        client->GetBooleanValue("debug-mode", false);

                    auto entries = log_buffer.GetSince(last_id);
                    last_id += entries.size();

                    for (const auto& entry : entries) {
                      // Filter: if debug mode is off, only send ERROR.
                      if (!debug_mode && entry.level != "ERROR") {
                        continue;
                      }

                      json log_json;
                      log_json["timestamp"] = entry.timestamp;
                      log_json["level"] = entry.level;
                      log_json["message"] = entry.message;

                      std::string sse =
                          "data: " + log_json.dump() + "\n\n";
                      if (!sink.write(sse.data(), sse.size())) {
                        return false;
                      }
                    }

                    std::this_thread::sleep_for(
                        std::chrono::milliseconds(500));
                  }
                  return true;
                });
          });

  // POST /api/flag/toggle — toggle the flag in flags.json.
  svr.Post("/api/flag/toggle",
           [](const httplib::Request&, httplib::Response& res) {
             std::string flags_path =
                 std::getenv("FLAGS_PATH")
                     ? std::getenv("FLAGS_PATH")
                     : "/etc/flagd/flags.json";

             try {
               std::ifstream ifs(flags_path);
               json flags_json;
               ifs >> flags_json;
               ifs.close();

               auto& variant =
                   flags_json["flags"]["debug-mode"]["defaultVariant"];
               std::string current = variant.get<std::string>();
               std::string new_value = (current == "off") ? "on" : "off";
               variant = new_value;

               std::ofstream ofs(flags_path);
               ofs << flags_json.dump(2);
               ofs.close();

               json response;
               response["success"] = true;
               response["new_value"] = new_value;
               res.set_content(response.dump(), "application/json");
             } catch (const std::exception& e) {
               json response;
               response["success"] = false;
               response["error"] = e.what();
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

  running.store(false);
  simulator_thread.join();
  api.Shutdown();
  return 0;
}
