#include "parser.h"
#include <iostream>

int main() {
  std::string_view html[] = {
      "<!DOCT",      "YPE htm",       "l>",           "<html><head>",
      "ti",          "tle>HTML chun", "ks parsing</", "title>",
      "</head><bod", "y><div cla",    "ss=",          "\"bestof",
      "class",       "\">",           "good for me",  "</div>",
  };

  lexbor::parser parser;
  auto document = parser.parse_chunk_begin();

  for (auto chunk : html) {
    parser.parse_chunk_process(chunk);
  }
  parser.parse_chunk_end();

  document.serialize_pretty_to_stdout();
  std::cout << '\n';

  return 0;
}
