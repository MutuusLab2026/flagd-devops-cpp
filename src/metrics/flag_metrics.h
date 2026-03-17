#ifndef FLAG_DEMO_SRC_METRICS_FLAG_METRICS_H_
#define FLAG_DEMO_SRC_METRICS_FLAG_METRICS_H_

#include <memory>
#include <sstream>
#include <string>

#include "prometheus/counter.h"
#include "prometheus/gauge.h"
#include "prometheus/registry.h"
#include "prometheus/text_serializer.h"

namespace flagdemo {

// Prometheus metrics for FlagdProvider evaluations.
// Thread-safe: prometheus::Registry handles internal synchronization.
class FlagMetrics {
 public:
  FlagMetrics()
      : registry_(std::make_shared<prometheus::Registry>()),
        eval_counter_(prometheus::BuildCounter()
                          .Name("flagd_evaluation_total")
                          .Help("Total number of flag evaluations")
                          .Register(*registry_)),
        error_counter_(prometheus::BuildCounter()
                           .Name("flagd_evaluation_errors_total")
                           .Help("Total number of flag evaluation errors")
                           .Register(*registry_)),
        flag_status_(prometheus::BuildGauge()
                         .Name("flagd_debug_mode_status")
                         .Help("Current debug-mode flag value (1=on, 0=off)")
                         .Register(*registry_)) {
    // Initialize gauge so it appears in /metrics from the start.
    flag_status_.Add({}).Set(0.0);
  }

  // Records a flag evaluation result.
  // Labels: flag_key, reason, value.
  void RecordEvaluation(const std::string& flag_key,
                        const std::string& reason,
                        bool value) {
    eval_counter_
        .Add({{"flag_key", flag_key},
              {"reason", reason},
              {"value", value ? "true" : "false"}})
        .Increment();
  }

  // Records an evaluation error.
  // Labels: flag_key, error_code.
  void RecordError(const std::string& flag_key,
                   const std::string& error_code) {
    error_counter_
        .Add({{"flag_key", flag_key}, {"error_code", error_code}})
        .Increment();
  }

  // Sets the current flag status gauge (1=on, 0=off).
  void SetFlagStatus(bool value) {
    flag_status_.Add({}).Set(value ? 1.0 : 0.0);
  }

  // Serializes all metrics to Prometheus text format.
  std::string Serialize() const {
    std::ostringstream oss;
    prometheus::TextSerializer serializer;
    serializer.Serialize(oss, registry_->Collect());
    return oss.str();
  }

  std::shared_ptr<prometheus::Registry> registry() const { return registry_; }

 private:
  std::shared_ptr<prometheus::Registry> registry_;
  prometheus::Family<prometheus::Counter>& eval_counter_;
  prometheus::Family<prometheus::Counter>& error_counter_;
  prometheus::Family<prometheus::Gauge>& flag_status_;
};

}  // namespace flagdemo

#endif  // FLAG_DEMO_SRC_METRICS_FLAG_METRICS_H_
