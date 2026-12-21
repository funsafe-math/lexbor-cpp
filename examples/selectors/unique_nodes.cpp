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

  (*count) += 1;

  std::cout << *count << ") ";
  (void)lxb_html_serialize_cb(node, callback, nullptr);
  std::cout << '\n';

  return LXB_STATUS_OK;
}

int main() {
  unsigned count;

  // HTML Data.
  const lexbor::string_view html =
      "<div><p class='x z'> </p><p id='y'>abc</p></div>";

  // CSS Data.
  const lexbor::string_view slctrs =
      ".x, div:has(p[id=Y i]), p.x, p:blank, div";

  // Create HTML Document.
  lexbor::document document(html);

  auto *body =
      lxb_dom_interface_node(static_cast<lxb_html_document_t *>(document));

  // Create CSS parser.
  lexbor::css_parser parser;

  // Create CSS selectors cache bound to the parser.
  lexbor::css_selectors css_selectors;
  parser.selectors_set(css_selectors);

  // Selectors.
  lexbor::selectors selectors;

  // Parse and get the list.
  auto list = lexbor::css_selectors_parse(parser, slctrs);
  if (list.get() == nullptr) {
    return EXIT_FAILURE;
  }

  // HTML serialization.
  std::cout << "HTML:\n";
  (void)lxb_html_serialize_pretty_deep_cb(body, 0, 0, callback, nullptr);
  std::cout << '\n';

  // Selector list serialization.
  std::cout << "Selectors: ";
  if (list.serialize_chain(callback, nullptr) != LXB_STATUS_OK) return EXIT_FAILURE;
  std::cout << '\n';

  // Find HTML nodes by CSS selectors.
  std::cout << "\nFound:\n";

  count = 0;

  selectors.opt_set(LXB_SELECTORS_OPT_MATCH_FIRST);

  auto status = selectors.find(body, list, find_callback, &count);
  if (status != LXB_STATUS_OK) {
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}
