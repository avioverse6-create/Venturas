cmake_minimum_required(VERSION 3.20)
project(Venturas LANGUAGES CXX)

option(VENTURAS_BUILD_TESTS "Build lightweight core tests" ON)

add_library(venturas_core
    src/core/CollisionWorld.cpp
    src/core/PlayerController.cpp
    src/world/CityLayout.cpp
    src/ui/HudModel.cpp
    src/assets/SampTextureCatalog.cpp
)
target_include_directories(venturas_core PUBLIC src)
target_compile_features(venturas_core PUBLIC cxx_std_17)
if(MSVC)
    target_compile_options(venturas_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(venturas_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(VENTURAS_BUILD_TESTS)
    enable_testing()
    add_executable(venturas_core_tests tests/core_tests.cpp)
    target_link_libraries(venturas_core_tests PRIVATE venturas_core)
    add_test(NAME venturas_core_tests COMMAND venturas_core_tests)
endif()
