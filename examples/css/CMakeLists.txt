# Recursive glob: one executable per .cpp, name prefixed by relative path.
file(GLOB_RECURSE APP_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)
foreach(testsourcefile ${APP_SOURCES})
  file(RELATIVE_PATH rel ${CMAKE_CURRENT_SOURCE_DIR} ${testsourcefile})
  string(REPLACE "/" "_" rel ${rel})
  string(REGEX REPLACE "\\.cpp$" "" testname ${rel})
  add_executable(${testname} ${testsourcefile})
  target_link_libraries(${testname} lexbor_wrapper lexbor_static)
  add_test(${testname} ${testname})
endforeach(testsourcefile ${APP_SOURCES})

# File-argument examples run against a fixture.
include(${CMAKE_CURRENT_SOURCE_DIR}/fixture_tests.cmake)
