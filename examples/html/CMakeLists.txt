cmake_minimum_required(VERSION 3.16)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=address")

file(GLOB APP_SOURCES *.cpp)
add_subdirectory(tokenizer)

foreach(testsourcefile ${APP_SOURCES})
  # testcase name is filename without extension
  get_filename_component(testname ${testsourcefile} NAME_WE)
  add_executable(${testname} ${testsourcefile})
  target_link_libraries(${testname} lexbor_wrapper lexbor_static)
  add_test(${testname} ${testname})
endforeach(testsourcefile ${APP_SOURCES})

add_test(NAME html2sexpr_file COMMAND $<TARGET_FILE:html2sexpr> ${CMAKE_CURRENT_SOURCE_DIR}/fixture.html)
