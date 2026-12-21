#include "css.h"
#include <iostream>

static lxb_status_t callback(const lxb_char_t *data, size_t len, void *) {
  std::cout.write(reinterpret_cast<const char *>(data), len);
  return LXB_STATUS_OK;
}

int main() {
  const lexbor::string_view slctrs = ":has(div, :not(as, 1%, .class), #hash)";

  // Create parser.
  lexbor::css_parser parser;

  // Selectors cache owns every parsed list.
  lexbor::css_selectors selectors;
  parser.selectors_set(selectors);

  // Parse and get the list.
  std::cout << "Parse: " << slctrs << '\n';

  auto list = lexbor::css_selectors_parse(parser, slctrs);
  if (parser.status() != LXB_STATUS_OK) {
    std::cout << "Something went wrong\n";
    return EXIT_FAILURE;
  }

  // Selector list serialization.
  std::cout << "Result: ";
  if (list.serialize(callback, nullptr) != LXB_STATUS_OK) return EXIT_FAILURE;
  std::cout << '\n';

  if (lxb_css_log_length(parser.log()) != 0) {
    std::cout << "Log:\n";

    static const lxb_char_t indent[] = "    ";
    (void)lxb_css_log_serialize(parser.log(), callback, nullptr, indent,
                                sizeof(indent) - 1);
    std::cout << '\n';
  }


  return EXIT_SUCCESS;
}
