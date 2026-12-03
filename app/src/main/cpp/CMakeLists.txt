cmake_minimum_required(VERSION 3.22.1)
project(venturas_android LANGUAGES C CXX)

set(NATIVE_APP_GLUE_DIR "${CMAKE_ANDROID_NDK}/sources/android/native_app_glue")
add_library(android_native_app_glue STATIC "${NATIVE_APP_GLUE_DIR}/android_native_app_glue.c")
target_include_directories(android_native_app_glue PUBLIC "${NATIVE_APP_GLUE_DIR}")

add_library(venturas_core STATIC
    ../../../../src/core/CollisionWorld.cpp
    ../../../../src/core/PlayerController.cpp
    ../../../../src/world/CityLayout.cpp
    ../../../../src/ui/HudModel.cpp
    ../../../../src/assets/SampTextureCatalog.cpp
)
target_include_directories(venturas_core PUBLIC ../../../../src)
target_compile_features(venturas_core PUBLIC cxx_std_17)

add_library(venturas SHARED main.cpp)
target_compile_features(venturas PRIVATE cxx_std_17)
target_compile_options(venturas PRIVATE -Wall -Wextra)
target_link_libraries(venturas PRIVATE venturas_core android_native_app_glue android log EGL GLESv3)
