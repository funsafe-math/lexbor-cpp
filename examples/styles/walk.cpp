#include "collection.h"
#include "css.h"
#include "document.h"
#include "style.h"
#include "stylesheet.h"
#include <iostream>

static lxb_status_t callback(const lxb_char_t *data, size_t len, void *) {
  std::cout.write(reinterpret_cast<const char *>(data), len);
  return LXB_STATUS_OK;
}

static lxb_status_t walk_cb(lxb_dom_element_t *,
                            const lxb_css_rule_declaration_t *declr, void *,
                            lxb_css_selector_specificity_t spec, bool) {
  auto status = lexbor::css_rule_declaration_serialize(declr, callback, nullptr);
  if (status != LXB_STATUS_OK) {
    return status;
  }

  std::cout << '\n';

  std::cout << "    Name: ";

  status = lxb_css_property_serialize_name(declr->u.user, declr->type,
                                           callback, nullptr);
  if (status != LXB_STATUS_OK) {
    return status;
  }

  std::cout << "\n    Value: ";

  status = lxb_css_property_serialize(declr->u.user, declr->type, callback,
                                      nullptr);
  if (status != LXB_STATUS_OK) {
    return status;
  }

  std::cout << "\n    Specificity: " << lxb_css_selector_sp_a(spec) << ','
            << lxb_css_selector_sp_b(spec) << ',' << lxb_css_selector_sp_c(spec)
            << '\n';
  std::cout << "        Important: " << lxb_css_selector_sp_i(spec) << '\n';
  std::cout << "        From style attribute: " << lxb_css_selector_sp_s(spec)
            << '\n';

  std::cout << '\n';

  return LXB_STATUS_OK;
}

int main() {
  // HTML data.
  const lexbor::string_view html =
      "<div style='width: 321px' class=father></div>";

  // StyleSheet data.
  const lexbor::string_view slctrs =
      "div {width: 30%}\n"
      "div.father {width: 20px !important; height: 10pt}";

  // Create HTML document.
  lexbor::document document;

  // Init all CSS objects and memory for document.
  lexbor::style_init(document);

  // Parse HTML.
  document.parse(html);

  // Create CSS parser.
  lexbor::css_parser parser;

  lexbor::stylesheet sst;
  sst.parse(parser, slctrs);

  lexbor::stylesheet_attach(document, sst);

  // Find HTML nodes by CSS selectors.
  lexbor::collection collection(document, 16);
  document.body_element().elements_by_class_name(collection, "father");

  auto div = collection.at(0);

  // Input.
  std::cout << "HTML:\n" << html << "\n\n";
  std::cout << "StyleSheet:\n" << slctrs << "\n\n";
  std::cout << "DIV styles assigned:\n";

  // Walk.
  auto status = lexbor::element_style_walk(div, walk_cb, nullptr, true);
  if (status != LXB_STATUS_OK) {
    return EXIT_FAILURE;
  }

  lexbor::style_destroy(document);

  return EXIT_SUCCESS;
}