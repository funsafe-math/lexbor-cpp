#include "css.h"
#include "document.h"
#include "selectors.h"
#include <iostream>
#include <lexbor/dom/interface.h>

static lxb_status_t callback(const lxb_char_t *data, size_t len, void *) {
  std::cout.write(reinterpret_cast<const char *>(data), len);
  return LXB_STATUS_OK;
}

static lxb_status_t find_callback(lxb_dom_node_t *node,
                                  lxb_css_selector_specificity_t, void *ctx) {
  unsigned *count = static_cast<unsigned *>(ctx);

  (*count)++;

  std::cout << *count << ") ";
  (void)lxb_html_serialize_cb(node, callback, nullptr);
  std::cout << '\n';

  return LXB_STATUS_OK;
}

int main() {
  unsigned count = 0;

  // HTML Data.
  const lexbor::string_view html =
      "<div><p class='x z'></p><p id='y'></p></div>";

  // CSS Data.
  const lexbor::string_view slctrs = ".x, div:has(p[id=Y i])";

  // Create HTML Document.
  lexbor::document document(html);

  // Create CSS parser.
  lexbor::css_parser parser;

  // Selectors.
  lexbor::selectors selectors;

  // Parse and get the list.
  auto list = lexbor::css_selectors_parse(parser, slctrs);
  if (parser.status() != LXB_STATUS_OK) {
    return EXIT_FAILURE;
  }

  // Selector list serialization.
  std::cout << "Selectors: ";
  if (list.serialize_chain(callback, nullptr) != LXB_STATUS_OK) return EXIT_FAILURE;
  std::cout << '\n';

  // Find HTML nodes by CSS selectors.
  std::cout << "Found:\n";

  auto status = selectors.find(
      lxb_dom_interface_node(static_cast<lxb_html_document_t *>(document)),
      list, find_callback, &count);
  if (status != LXB_STATUS_OK) {
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}
