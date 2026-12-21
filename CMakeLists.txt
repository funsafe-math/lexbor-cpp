cmake_minimum_required(VERSION 3.16)
project(lib_lxb_wrapper)

# Runtime parameter validation (LEXBOR_CHECK / LEXBOR_CHECK_ARG in src/harden.h).
# On by default for Debug builds, off otherwise.
if(NOT DEFINED LEXBOR_HARDENED)
  if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(LEXBOR_HARDENED ON)
  else()
    set(LEXBOR_HARDENED OFF)
  endif()
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# lexbor is bundled via FetchContent, pinned to the newest release tag.
include(FetchContent)
FetchContent_Declare(
  lexbor
  GIT_REPOSITORY https://github.com/lexbor/lexbor.git
  GIT_TAG v3.0.1
  GIT_SHALLOW TRUE
)
set(LEXBOR_BUILD_SHARED OFF CACHE BOOL "" FORCE)
set(LEXBOR_BUILD_STATIC ON CACHE BOOL "" FORCE)
set(LEXBOR_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(LEXBOR_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(lexbor)

add_library(lexbor_wrapper 
    src/document.cpp
    src/node.cpp
    src/base.cpp
    src/collection.cpp
    src/body_element.cpp
    src/element.cpp
    src/attribute.cpp
    src/utils.cpp
    src/hash.cpp
    src/tag.cpp
    src/exception.cpp
    src/encoding.cpp
    src/parser.cpp
    src/tokenizer.cpp
    src/css.cpp
)
target_include_directories(lexbor_wrapper PUBLIC src)
if(LEXBOR_HARDENED)
  target_compile_definitions(lexbor_wrapper PUBLIC LEXBOR_HARDENED)
endif()
target_link_libraries(lexbor_wrapper PUBLIC lexbor_static)


include(CTest)
add_subdirectory(examples)
add_subdirectory(tests)

if(LEXBOR_FUZZ)
  add_subdirectory(tools/fuzz)
endif()

# ASan/UBSan torture harness (tools/torture.cpp); run manually, not via ctest.
add_executable(torture tools/torture.cpp)
target_link_libraries(torture lexbor_wrapper)
