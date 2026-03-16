load("@rules_cc//cc:defs.bzl", "cc_test")

cc_test(
    name = "flagd_provider_test",
    srcs = ["flagd_provider_test.cpp"],
    deps = [
        "//src/provider:flagd_provider",
        "@openfeature_cpp_sdk//openfeature:openfeature_api",
        "@openfeature_cpp_sdk//openfeature:evaluation_context",
        "@openfeature_cpp_sdk//openfeature:error_code",
        "@openfeature_cpp_sdk//openfeature:reason",
        "@openfeature_cpp_sdk//openfeature/memory_provider:in_memory_provider",
        "@openfeature_cpp_sdk//openfeature/memory_provider:flag",
        "@googletest//:gtest_main",
    ],
)