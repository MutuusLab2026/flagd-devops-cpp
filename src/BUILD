load("@rules_cc//cc:defs.bzl", "cc_binary")

cc_binary(
    name = "log_demo",
    srcs = ["main.cpp"],
    deps = [
        "//src/provider:flagd_provider",
        "@openfeature_cpp_sdk//openfeature:openfeature_api",
        "//third_party/cpp-httplib",
        "@nlohmann_json//:json",
    ],
)