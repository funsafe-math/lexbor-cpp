cmake_minimum_required(VERSION 3.16)
project(lexbor_cpp_consumer CXX)

# Point at a local checkout for offline testing:
#   cmake -DLEXBOR_CPP_URL=/path/to/lexbor-cpp ...
set(LEXBOR_CPP_URL "https://github.com/funsafe-math/lexbor-cpp.git"
    CACHE STRING "lexbor-cpp repository URL")
set(LEXBOR_CPP_TAG "master" CACHE STRING "lexbor-cpp git tag or branch")

include(FetchContent)
FetchContent_Declare(lexbor_cpp
  GIT_REPOSITORY ${LEXBOR_CPP_URL}
  GIT_TAG ${LEXBOR_CPP_TAG})
FetchContent_MakeAvailable(lexbor_cpp)

add_executable(consumer main.cpp)
target_link_libraries(consumer PRIVATE lexbor_wrapper)
