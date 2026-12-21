#include "document.h"
#include <cassert>
#include <cctype>
#include <cstdio>
#include <string>
static std::string lower(std::string s) {
  for (auto &c : s)
    c = char(std::tolower((unsigned char)c));
  return s;
}
static std::string sv(lexbor::string_view v) {
  return std::string(reinterpret_cast<const char *>(v.data()), v.size());
}

int main() {
  lexbor::document doc(
      "<html><body><div id='a'><p>one</p><p>two</p></div><span>x</span>"
      "</body></html>");

  auto ps = doc.find_all("p");
  assert(ps.size() == 2);
  assert(doc.find("p").text() == "one");

  auto div = doc.find("div");
  assert(!div.is_null());
  assert(div.first_child().text() == "one");
  assert(div.last_child().next_sibling().is_null());
  assert(lower(sv(div.parent().name())) == "body");

  assert(lower(sv(doc.find("span").previous_sibling().name())) == "div");
  assert(doc.text().find("one") != std::string::npos);

  std::printf("nav ok\n");
  return 0;
}