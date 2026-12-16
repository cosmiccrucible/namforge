cmake_minimum_required(VERSION 3.20)
project(namengine_tests CXX)

# Tests for namforge/cpp/nam/NamEngine.h (header-only engine). See README.md.
#
#   NAMFORGE_MODELS_DIR   the namforge-models checkout (descriptors). Default: the sibling folder of the
#                         namforge repo. Override with -DNAMFORGE_MODELS_DIR=<path>.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(NAMFORGE_CPP "${CMAKE_CURRENT_LIST_DIR}/../.." CACHE PATH "namforge/cpp (NamA2Core.h, nam/NamEngine.h)")
set(NAMFORGE_MODELS_DIR "${CMAKE_CURRENT_LIST_DIR}/../../../../namforge-models" CACHE PATH "namforge-models checkout")
get_filename_component(NAMFORGE_CPP "${NAMFORGE_CPP}" ABSOLUTE)
get_filename_component(NAMFORGE_MODELS_DIR "${NAMFORGE_MODELS_DIR}" ABSOLUTE)

if(NOT EXISTS "${NAMFORGE_MODELS_DIR}/cpp/generated")
  message(FATAL_ERROR "NAMFORGE_MODELS_DIR=${NAMFORGE_MODELS_DIR} has no cpp/generated; set -DNAMFORGE_MODELS_DIR=")
endif()

# ---- every shipped descriptor: cpp/generated/*Weights.h and packs/*/src/*Weights.h ---------------------------
file(GLOB GEN_HDRS "${NAMFORGE_MODELS_DIR}/cpp/generated/*Weights.h")
file(GLOB PACK_HDRS "${NAMFORGE_MODELS_DIR}/packs/*/src/*Weights.h")
list(SORT GEN_HDRS)
list(SORT PACK_HDRS)
set(REG_TEXT "")
set(DESC_OBJS "")
function(add_desc hdr kind pack)
  file(STRINGS "${hdr}" nsline REGEX "^namespace namforge::models::")
  list(GET nsline 0 nsline)
  string(REGEX REPLACE "^namespace namforge::models::([A-Za-z0-9_]+).*$" "\\1" ns "${nsline}")
  get_filename_component(fname "${hdr}" NAME)
  if(kind STREQUAL "gen")
    set(id "g_${ns}")
  else()
    set(id "p_${pack}_${ns}")
  endif()
  set(tgt "desc_${id}")
  add_library(${tgt} OBJECT desc_tu.cpp)
  target_include_directories(${tgt} PRIVATE "${NAMFORGE_CPP}" "${NAMFORGE_MODELS_DIR}/cpp/generated")
  target_compile_definitions(${tgt} PRIVATE "MODEL_HDR=\"${hdr}\"" MODEL_NS=${ns} MODEL_ID=${id})
  if(MSVC)
    target_compile_options(${tgt} PRIVATE /O2)
  else()
    target_compile_options(${tgt} PRIVATE -O2)
  endif()
  set(REG_TEXT "${REG_TEXT}NE_MODEL(${id}, \"${kind}\", ${ns}, \"${fname}\")\n" PARENT_SCOPE)
  set(DESC_OBJS ${DESC_OBJS} $<TARGET_OBJECTS:${tgt}> PARENT_SCOPE)
endfunction()
foreach(h ${GEN_HDRS})
  add_desc("${h}" gen "")
endforeach()
foreach(h ${PACK_HDRS})
  string(REGEX REPLACE "^.*/packs/([^/]+)/src/.*$" "\\1" pack "${h}")
  add_desc("${h}" pack "${pack}")
endforeach()
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/models_registry.inc.tmp" "${REG_TEXT}")
configure_file("${CMAKE_CURRENT_BINARY_DIR}/models_registry.inc.tmp" "${CMAKE_CURRENT_BINARY_DIR}/models_registry.inc" COPYONLY)

# ---- flags ----------------------------------------------------------------------------------------------------
if(MSVC)
  set(OPT /O2)
  set(NOARCH_DEFS NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)
else()
  set(OPT -O2)
  set(NOARCH_DEFS "")
endif()

# The harness: every suite in one exe, selected on the command line (see README.md).
function(ne_exe name)
  cmake_parse_arguments(A "" "" "DEFS;OPTS" ${ARGN})
  add_executable(${name} ne_tests.cpp ${DESC_OBJS})
  target_include_directories(${name} PRIVATE "${NAMFORGE_CPP}" "${NAMFORGE_CPP}/nam" "${CMAKE_CURRENT_BINARY_DIR}" "${CMAKE_CURRENT_LIST_DIR}")
  target_compile_definitions(${name} PRIVATE NAMFORGE_ENGINE_TEST_HOOKS ${NOARCH_DEFS} ${A_DEFS})
  target_compile_options(${name} PRIVATE ${OPT} ${A_OPTS})
  if(NOT MSVC)
    target_link_libraries(${name} PRIVATE pthread)
  endif()
endfunction()

# (a) host-like: no arch flags. Must dispatch to AVX2+FMA at run time on an AVX2 machine.
ne_exe(ne_auto)
# (b) forced SSE2 tier (and (b2) forced AVX tier).
ne_exe(ne_sse2 DEFS NAM_A2_SIMD_X86_LEVEL=0)
ne_exe(ne_avx DEFS NAM_A2_SIMD_X86_LEVEL=1)
# (c) scalar kernel.
ne_exe(ne_scalar DEFS NAM_A2_SIMD_SCALAR)
# Bonus: a host that DOES pass arch flags (also the best case for the old NamA2Core, which gates its AVX2 path
# on __AVX2__). Used for the timing comparison.
if(MSVC)
  ne_exe(ne_archavx2 OPTS /arch:AVX2 /fp:fast)
else()
  ne_exe(ne_archavx2 OPTS -mavx2 -mfma -O3 -ffast-math)
endif()

# (d) ODR check: three translation units that all include NamEngine.h, linked into one exe.
add_executable(ne_odr odr_main.cpp odr_a.cpp odr_b.cpp ${DESC_OBJS})
target_include_directories(ne_odr PRIVATE "${NAMFORGE_CPP}" "${CMAKE_CURRENT_BINARY_DIR}" "${CMAKE_CURRENT_LIST_DIR}")
target_compile_definitions(ne_odr PRIVATE ${NOARCH_DEFS})
target_compile_options(ne_odr PRIVATE ${OPT})
if(NOT MSVC)
  target_link_libraries(ne_odr PRIVATE pthread)
endif()

# Sanitizer build (gcc/clang): -DNE_SAN=address,undefined
if(NE_SAN AND NOT MSVC)
  foreach(t ne_auto ne_odr)
    target_compile_options(${t} PRIVATE -fsanitize=${NE_SAN} -fno-sanitize-recover=undefined -O1 -g -fno-omit-frame-pointer)
    target_link_options(${t} PRIVATE -fsanitize=${NE_SAN})
  endforeach()
endif()
