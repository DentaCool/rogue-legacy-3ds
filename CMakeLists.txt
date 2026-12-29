# New 3DS build: sh tools/build_3ds.sh -> build/3ds/rogue-legacy.3dsx and .cia
# (the computer and Miyoo builds use the Makefile)
cmake_minimum_required(VERSION 3.13)
project(rogue-legacy CXX ASM)
set(RL_VERSION 0.9.6)
if(NOT NINTENDO_3DS)
	message(FATAL_ERROR "Configure with the devkitPro toolchain: sh tools/build_3ds.sh")
endif()

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)
list(FILTER SOURCES EXCLUDE REGEX "/platform_[a-z0-9]+\\.cpp$")
add_executable(rogue-legacy ${SOURCES} src/platform_3ds.cpp)
ctr_add_shader_library(sprite src/shaders/sprite.v.pica)
dkp_add_embedded_binary_library(shaders sprite)
target_compile_features(rogue-legacy PRIVATE cxx_std_17)
# Not -ffinite-math-only: a missing font once gave NaN places
target_compile_options(rogue-legacy PRIVATE -O2 -fno-math-errno -fno-signed-zeros -fno-trapping-math -Wall -Wextra -fno-exceptions -fno-rtti)
target_compile_definitions(rogue-legacy PRIVATE _GNU_SOURCE)
if(DEV_SCRIPT)   # the scripted test scenes (DevScript.cpp)
  target_compile_definitions(rogue-legacy PRIVATE RL_DEV_SCRIPT=1)
endif()
target_link_libraries(rogue-legacy PRIVATE shaders citro3d ctru m)
target_link_options(rogue-legacy PRIVATE -Wl,--wrap=__system_allocateHeaps)   # platform_3ds.cpp

ctr_generate_smdh(rogue-legacy.smdh
	NAME "Rogue Legacy 3DS"
	DESCRIPTION "Unofficial port, needs your own copy"
	AUTHOR "Based on Cellar Door Games source"
	ICON "${CMAKE_SOURCE_DIR}/meta/icon.png"
)
ctr_create_3dsx(rogue-legacy SMDH rogue-legacy.smdh)
target_compile_definitions(rogue-legacy PRIVATE RL_VERSION="${RL_VERSION}")
