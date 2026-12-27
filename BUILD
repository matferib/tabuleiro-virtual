load("@rules_cc//cc:defs.bzl", "cc_binary")

cc_binary(
    name = "tabvirt",
    srcs = ["main.cpp"],
    cxxopts = [
      "-fpic",
      "-Wno-deprecated-declarations",
    ],
    deps = [
      "@abseil-cpp//absl/flags:flag",
      "@abseil-cpp//absl/strings",
      "@boost//:chrono",
      "@boost//:dll",
      "@boost//:filesystem",
      "@boost//:system",
      "@boost//:date_time",
      "@boost//:timer",
      "//ent:ent",
      "//ifg:ifg",
      "//ifg/qt:ifg_qt",
      "//log:log",
      "//m3d:m3d",
      "//net:net",
      "//ntf:ntf",
      "//som:som",
      "//tex:tex",
    ],
    linkopts = select({
      "@platforms//os:osx": [
        "-framework OpenGL",
      ],
      "@platforms//os:linux": [
        "-lGLU",
        "-lGL",
        #"-rdynamic",  // para stack traces de QT.
        #"-lGLESv2",
      ],
      "//conditions:default": [],
    })
)

