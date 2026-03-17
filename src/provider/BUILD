load("@rules_cc//cc:defs.bzl", "cc_library")

cc_library(
    name = "http_client",
    hdrs = [
        "http_client.h",
        "httplib_client.h",
    ],
    visibility = ["//visibility:public"],
    deps = ["//third_party/cpp-httplib"],
)

cc_library(
    name = "flagd_provider",
    srcs = ["flagd_provider.cpp"],
    hdrs = ["flagd_provider.h"],
    visibility = ["//visibility:public"],
    deps = [
        ":http_client",
        "//src/metrics:flag_metrics",
        "@openfeature_cpp_sdk//openfeature:provider",
        "@openfeature_cpp_sdk//openfeature:resolution_details",
        "@openfeature_cpp_sdk//openfeature:reason",
        "@openfeature_cpp_sdk//openfeature:error_code",
        "@openfeature_cpp_sdk//openfeature:flag_metadata",
        "@openfeature_cpp_sdk//openfeature:value",
        "@openfeature_cpp_sdk//openfeature:evaluation_context",
        "@openfeature_cpp_sdk//openfeature:metadata",
        "@nlohmann_json//:json",
    ],
)