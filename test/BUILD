load("@rules_cc//cc:defs.bzl", "cc_library", "cc_test")

cc_test(
    name = "flag_metrics_test",
    srcs = ["flag_metrics_test.cpp"],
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
    srcs = ["flagd_provider_test.cpp"],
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
