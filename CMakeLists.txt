cmake_minimum_required(VERSION 3.24)
project(control_menu LANGUAGES C CXX)

# Path to your SHVI SDK checkout: the same one you built shvi_core.dll from.
set(SHVI_SDK "$ENV{SHVI_SDK}" CACHE PATH "Path to an SHVI SDK checkout")
if(NOT EXISTS "${SHVI_SDK}/sdk/cmake/ShviMod.cmake")
  message(FATAL_ERROR "Set SHVI_SDK to your SHVI SDK checkout, e.g. -DSHVI_SDK=D:/src/shvi-sdk")
endif()
include("${SHVI_SDK}/sdk/cmake/ShviMod.cmake")

enable_testing()
# win64 -> build/shvi/plugins/control_menu.asi ; also adds a control_menu_sim test
shvi_add_mod(control_menu SOURCES src/main.cpp)
