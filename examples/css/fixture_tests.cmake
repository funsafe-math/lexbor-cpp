add_test(NAME css_StyleSheet COMMAND $<TARGET_FILE:StyleSheet> ${CMAKE_CURRENT_SOURCE_DIR}/fixture.css)
add_test(NAME css_structure_parse_file COMMAND $<TARGET_FILE:syntax_structure_parse_file> ${CMAKE_CURRENT_SOURCE_DIR}/fixture.css)
add_test(NAME css_from_file COMMAND $<TARGET_FILE:syntax_tokenizer_from_file> ${CMAKE_CURRENT_SOURCE_DIR}/fixture.css)
add_test(NAME css_print_raw COMMAND $<TARGET_FILE:syntax_tokenizer_print_raw> ${CMAKE_CURRENT_SOURCE_DIR}/fixture.css)
