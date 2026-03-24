load("@rules_cc//cc:defs.bzl", "cc_library", "cc_test")

cc_test(
    name = "obstacle_grid_test",
    srcs = ["unit/obstacle_grid_test.cpp"],
    deps = [
        "//src/vehicle:obstacle_grid",
        "@googletest//:gtest_main",
    ],
)

cc_test(
    name = "flag_metrics_test",
    srcs = ["unit/flag_metrics_test.cpp"],
    deps = [
        "//src/metrics:flag_metrics",
        "@googletest//:gtest_main",
    ],
)

cc_library(
    name = "mock_http_client",
    hdrs = ["mocks/mock_http_client.h"],
    deps = [
        "//src/provider:http_client",
        "@googletest//:gtest",
    ],
)

cc_test(
    name = "flagd_provider_test",
    srcs = ["unit/flagd_provider_test.cpp"],
    deps = [
        ":mock_http_client",
        "//src/metrics:flag_metrics",
        "//src/provider:flagd_provider",
        "@openfeature_cpp_sdk//openfeature:evaluation_context",
        "@openfeature_cpp_sdk//openfeature:error_code",
        "@openfeature_cpp_sdk//openfeature:reason",
        "@googletest//:gtest_main",
    ],
)

cc_test(
    name = "adas_controller_test",
    srcs = ["unit/adas_controller_test.cpp"],
    deps = [
        "//src/vehicle:adas_controller",
        "@googletest//:gtest_main",
    ],
)

cc_test(
    name = "vehicle_simulator_test",
    srcs = ["unit/vehicle_simulator_test.cpp"],
    deps = [
        "//src/vehicle:vehicle_simulator",
        "@googletest//:gtest_main",
    ],
)

cc_test(
    name = "feature_gate_test",
    srcs = ["unit/feature_gate_test.cpp"],
    deps = [
        ":mock_http_client",
        "//src/flag:feature_gate",
        "//src/metrics:flag_metrics",
        "//src/provider:flagd_provider",
        "@openfeature_cpp_sdk//openfeature:openfeature_api",
        "@googletest//:gtest_main",
    ],
)
