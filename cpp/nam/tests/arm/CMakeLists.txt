cmake_minimum_required(VERSION 3.20)
project(namengine_arm CXX)

# Cross-compile check for arm64 (Android NDK) and a small on-device smoke test. Build only; run the exe on a
# device with:  adb push arm_smoke /data/local/tmp/ && adb shell /data/local/tmp/arm_smoke
#
#   cmake -G Ninja -S . -B build-arm -DCMAKE_BUILD_TYPE=Release \
#     -DCMAKE_TOOLCHAIN_FILE=<ndk>/build/cmake/android.toolchain.cmake -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-29 \
#     [-DNAMFORGE_MODELS_DIR=<path to namforge-models>]
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(NAMFORGE_CPP "${CMAKE_CURRENT_LIST_DIR}/../../.." CACHE PATH "namforge/cpp")
set(NAMFORGE_MODELS_DIR "${CMAKE_CURRENT_LIST_DIR}/../../../../../namforge-models" CACHE PATH "namforge-models checkout")
get_filename_component(NAMFORGE_CPP "${NAMFORGE_CPP}" ABSOLUTE)
get_filename_component(NAMFORGE_MODELS_DIR "${NAMFORGE_MODELS_DIR}" ABSOLUTE)

add_executable(arm_smoke arm_smoke.cpp)
target_include_directories(arm_smoke PRIVATE "${NAMFORGE_CPP}" "${NAMFORGE_MODELS_DIR}/cpp/generated" )
# No arch flags beyond the NDK default (armv8-a with NEON): the host build of a HISE node looks the same.
target_compile_options(arm_smoke PRIVATE -O2 -Wall -Wextra)
