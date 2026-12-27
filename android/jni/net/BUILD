load("@rules_cc//cc:defs.bzl", "cc_library")

package(default_visibility = ["//visibility:public"])

cc_library(
  name = "util",
  srcs = [
    "util.cpp",
  ],
  hdrs = [
    "util.h",
  ],
  copts = ["-Ijni"],
  defines= ['USAR_GFLAGS'],
  deps = [
    "@abseil-cpp//absl/flags:flag",
    "@abseil-cpp//absl/strings",
    "@abseil-cpp//absl/strings:str_format",
    "@boost//:algorithm",
    "@boost//:asio",
    "@boost//:timer",
    "//jni/arq",
    "//jni/log:log",
    "//jni/ntf:ntf",
    "//jni/ntf:ntf_cc_proto",
  ]
)

cc_library(
  name = "net",
  srcs = [
    "cliente.cpp",
    "servidor.cpp",
    "socket.cpp",
  ],
  hdrs = [
    "cliente.h",
    "httplib.h",
    "servidor.h",
    "socket.h",
  ],
  copts = ["-Ijni"],
  deps = [
      ":util",
      "@abseil-cpp//absl/strings",
      "@abseil-cpp//absl/strings:str_format",
      "@boost//:algorithm",
      "@boost//:asio",
      "@boost//:timer",
      "//jni/arq:arq",
      "//jni/log:log",
      "//jni/ntf:ntf",
      "//jni/ntf:ntf_cc_proto",
  ]
)
