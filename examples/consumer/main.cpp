#include "document.h"
#include <cstdio>

int main() {
  lexbor::document doc(
      "<html><head><title>Hi</title></head><body><p>text</p></body></html>");
  std::printf("title: %.*s\n", (int)doc.title().size(), doc.title().data());
  return 0;
}
