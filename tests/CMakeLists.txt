add_executable(hardened_tests hardened.cpp)
target_link_libraries(hardened_tests lexbor_wrapper)
add_test(NAME hardened_tests COMMAND hardened_tests)

add_executable(paths_tests paths.cpp)
target_link_libraries(paths_tests lexbor_wrapper)
add_test(NAME paths_tests COMMAND paths_tests)

add_executable(nav_tests nav.cpp)
target_link_libraries(nav_tests lexbor_wrapper)
add_test(NAME nav_tests COMMAND nav_tests)
