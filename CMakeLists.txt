cmake_minimum_required(VERSION 3.16)
project(lib_lxb_wrapper)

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
target_link_libraries(lexbor_wrapper PUBLIC lexbor_static)


include(CTest)
add_subdirectory(examples)