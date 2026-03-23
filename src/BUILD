load("@rules_cc//cc:defs.bzl", "cc_binary")

cc_binary(
    name = "adas_demo",
    srcs = ["main.cpp"],
    deps = [
        "//src/flag:feature_gate",
        "//src/metrics:flag_metrics",
        "//src/provider:flagd_provider",
        "//src/vehicle:adas_controller",
        "//src/vehicle:vehicle_simulator",
        "@openfeature_cpp_sdk//openfeature:openfeature_api",
        "//third_party/cpp-httplib",
        "@nlohmann_json//:json",
    ],
)
