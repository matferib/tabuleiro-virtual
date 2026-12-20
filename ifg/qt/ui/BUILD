load("@qt//:qt.bzl", "qt_ui_library")
load("@rules_cc//cc:defs.bzl", "cc_library")

package(default_visibility = ["//visibility:public"])

# UI files compilados.
qt_ui_library(
  name = "entidadeui",
  ui = "entidade.ui",
  deps = [],
)
qt_ui_library(
  name = "opcoesui",
  ui = "opcoes.ui",
  deps = [],
)
qt_ui_library(
  name = "cenarioui",
  ui = "cenario.ui",
  deps = [],
)
qt_ui_library(
  name = "formaui",
  ui = "forma.ui",
  deps = [],
)
qt_ui_library(
  name = "listapaginadaui",
  ui = "listapaginada.ui",
  deps = [],
)
qt_ui_library(
  name = "entradastringui",
  ui = "entradastring.ui",
  deps = [],
)
qt_ui_library(
  name = "dialogobonusui",
  ui = "dialogo_bonus.ui",
  deps = [],
)
qt_ui_library(
  name = "dialogohistoricodvui",
  ui = "dialogo_historico_dv.ui",
  deps = [],
)

cc_library(
  name = "ifg_qt_ui",
  srcs = [
  ],
  deps = [
    ":cenarioui",
    ":dialogobonusui",
    ":dialogohistoricodvui",
    ":entidadeui",
    ":entradastringui",
    ":formaui",
    ":listapaginadaui",
    ":opcoesui",
    "@qt//:qt_core",
    "@qt//:qt_widgets",
    "@qt//:qt_opengl",
  ]
)


