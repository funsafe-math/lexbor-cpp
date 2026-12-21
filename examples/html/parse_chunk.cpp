#include "parser.h"
#include <iostream>

int main() {
  const char *html[] = {
      "<!DOCT",      "YPE htm",       "l>",           "<html><head>",
      "ti",          "tle>HTML chun", "ks parsing</", "title>",
      "</head><bod", "y><div cla",    "ss=",          "\"bestof",
      "class",       "\">",           "good for me",  "</div>",
  };

  lexbor::parser parser;
  auto document = parser.parse_chunk_begin();

  for (auto chunk : html) {
    parser.parse_chunk(chunk);
  }
  parser.parse_chunk_end();

  document.serialize();
  std::cout << '\n';

  return 0;
}
