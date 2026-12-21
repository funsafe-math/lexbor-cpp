// Verifies the LEXBOR_HARDENED runtime checks actually fire.
// Without LEXBOR_HARDENED the checks compile away, so the assertions are
// skipped and the binary exits 0.
#include "document.h"
#include "node.h"
#include "element.h"
#include "attribute.h"
#include "body_element.h"
#include <exception>
#include <iostream>

static int failures = 0;

#define EXPECT_THROWS(expr)                                                      \
  do {                                                                           \
    bool threw = false;                                                          \
    try {                                                                        \
      expr;                                                                      \
    }                                                                            \
    catch (const std::exception &) {                                             \
      threw = true;                                                              \
    }                                                                            \
    if (!threw) {                                                                \
      std::cerr << "FAIL: no throw: " << #expr << '\n';                         \
      ++failures;                                                                \
    }                                                                            \
  } while (0)

int main() {
#ifdef LEXBOR_HARDENED
  EXPECT_THROWS(lexbor::document(nullptr));
  EXPECT_THROWS(lexbor::node(nullptr));
  EXPECT_THROWS(lexbor::text_node(nullptr));
  EXPECT_THROWS(lexbor::element(static_cast<lxb_dom_element_t *>(nullptr)));
  EXPECT_THROWS(lexbor::element(static_cast<lxb_html_element_t *>(nullptr)));
  EXPECT_THROWS(lexbor::attribute(nullptr));
  EXPECT_THROWS(lexbor::body_element(nullptr));
  lexbor::document doc;
  EXPECT_THROWS(doc.create_element(""));
  EXPECT_THROWS(doc.body_element().set_attribute("", "v"));
#else
  std::cout << "LEXBOR_HARDENED off: checks compiled away\n";
#endif

  if (failures != 0) {
    std::cerr << failures << " hardened checks did not fire\n";
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}