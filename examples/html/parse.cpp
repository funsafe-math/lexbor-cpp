#include "parser.h"
#include <iostream>

int main() {
  lexbor::parser parser;

  auto doc_one = parser.parse("<div><p>First</div>");
  auto doc_two = parser.parse("<div><p>Second</div>");

  std::cout << "First Document:\n";
  doc_one.serialize_pretty_to_stdout();
  std::cout << "\nSecond Document:\n";
  doc_two.serialize_pretty_to_stdout();

  return 0;
}
