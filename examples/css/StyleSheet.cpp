#include "stylesheet.h"
#include "css.h"
#include <fstream>
#include <iostream>
#include <sstream>

static lxb_status_t callback(const lxb_char_t *data, size_t len, void *) {
  std::cout.write(reinterpret_cast<const char *>(data), len);
  return LXB_STATUS_OK;
}

int main(int argc, const char *argv[]) {
  if (argc != 2) {
    std::cerr << "Usage:\n\tStyleSheet <file>\n";
    return EXIT_SUCCESS;
  }

  std::ifstream file(argv[1]);
  if (!file) {
    std::cerr << "Failed to read CSS file\n";
    return EXIT_FAILURE;
  }
  std::stringstream ss;
  ss << file.rdbuf();
  auto css = ss.str();

  lexbor::css_parser parser;
  lexbor::stylesheet sst;
  sst.parse(parser, lexbor::string_view(css));

  if (lexbor::css_rule_serialize(sst.root(), callback, nullptr) !=
      LXB_STATUS_OK) {
    return EXIT_FAILURE;
  }
  std::cout << '\n';

  return EXIT_SUCCESS;
}
