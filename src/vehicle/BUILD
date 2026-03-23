cc_library(
    name = "obstacle_grid",
    srcs = ["obstacle_grid.cpp"],
    hdrs = ["obstacle_grid.h"],
    visibility = ["//visibility:public"],
)

cc_library(
    name = "adas_controller",
    srcs = ["adas_controller.cpp"],
    hdrs = ["adas_controller.h"],
    visibility = ["//visibility:public"],
    deps = [":obstacle_grid"],
)

cc_library(
    name = "vehicle_simulator",
    srcs = ["vehicle_simulator.cpp"],
    hdrs = ["vehicle_simulator.h"],
    visibility = ["//visibility:public"],
    deps = [":adas_controller"],
)
