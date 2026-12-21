#include "stylesheet.h"
#include "collection.h"
#include "css.h"
#include "document.h"
#include "style.h"
#include <iostream>

static lxb_status_t callback(const lxb_char_t *data, size_t len, void *) {
  std::cout.write(reinterpret_cast<const char *>(data), len);
  return LXB_STATUS_OK;
}

int main() {
  const lexbor::string_view html =
      "<div style='width: 10px; height: 20pt !important'></div>";

  const lexbor::string_view css =
      "div {width: 5pt !important; height: 200px !important}";

  // Create document.
  lexbor::document doc;

  // Init CSS.
  lexbor::style_init(doc);

  // CSS.
  lexbor::css_parser parser;

  lexbor::stylesheet sst;
  sst.parse(parser, css);

  // HTML.
  doc.parse(html);

  // Attach CSS stylesheet to HTML document.
  lexbor::stylesheet_attach(doc, sst);

  // Get <div ...>.
  lexbor::collection collection(doc, 16);
  doc.body().elements_by_tag_name(collection, "div");

  auto div = collection.at(0);

  // Get style (declaration) from div element.
  auto *width = lexbor::element_style_by_name(div, "width");
  if (width == nullptr) {
    std::cerr << "Failed to get style by name\n";
    return EXIT_FAILURE;
  }

  auto *height = lexbor::element_style_by_id(div, LXB_CSS_PROPERTY_HEIGHT);
  if (height == nullptr) {
    std::cerr << "Failed to get style by id\n";
    return EXIT_FAILURE;
  }

  // Serialize.
  std::cout << "Input HTML:\n" << html << "\n\n";
  std::cout << "Input CSS StyleSheet:\n" << css << "\n\n";
  std::cout << "Get CSS property width and height form div element:\n";

  if (lexbor::css_rule_declaration_serialize(width, callback, nullptr) !=
      LXB_STATUS_OK)
    return EXIT_FAILURE;
  std::cout << '\n';

  if (lexbor::css_rule_declaration_serialize(height, callback, nullptr) !=
      LXB_STATUS_OK)
    return EXIT_FAILURE;
  std::cout << '\n';

  lexbor::style_destroy(doc);

  return EXIT_SUCCESS;
}
