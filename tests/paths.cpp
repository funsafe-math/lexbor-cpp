// Exercises wrapper paths the example suite never reaches: default-constructed
// document, node destruction APIs, attribute mutation helpers.
#include "document.h"
#include "element.h"
#include "attribute.h"
#include "node.h"
#include <cassert>
#include <cstdio>

int main() {
  lexbor::document doc;
  doc.parse("<html><body></body></html>");
  lexbor::element root = doc.body();
  auto child = doc.create_element("div");
  root.insert_child(child);

  auto attr = child.set_attribute("data-x", "1");
  attr.set_existing_value("2");
  assert(child.get_attribute("data-x") ==
             lexbor::string_view(reinterpret_cast<const lxb_char_t *>("2"), 1));
  attr.interface_destroy();

  child.destroy();
  auto sp = doc.create_element("span");
  root.insert_child(sp);
  sp.destroy_deep();

  std::printf("paths ok\n");
  return 0;
}