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

int main() {
  // HTML data.
  const lexbor::string_view html = "<div class=father>"
                                   "<p class=best>a</p>"
                                   "<p>b</p>"
                                   "<s>c</s>"
                                   "</div>";
  // StyleSheet data.
  const lexbor::string_view slctrs =
      "div.father {width: 30%}"
      "div.father p.best {width: 20px; height: 10pt}";

  // Create HTML document.
  lexbor::document document;

  // Init all CSS objects and memory for document.
  lexbor::style_init(document);

  document.parse(html);

  std::cout << "HTML:\n";
  document.serialize_pretty_to_stdout();

  // Create CSS parser.
  lexbor::css_parser parser;

  // Parse CSS StyleSheet and attach to the document.
  lexbor::stylesheet sst;
  sst.parse(parser, slctrs);

  lexbor::stylesheet_attach(document, sst);

  std::cout << "\n\nStyleSheet:\n";
  if (lexbor::css_rule_serialize(sst.root(), callback, nullptr) !=
      LXB_STATUS_OK)
    return EXIT_FAILURE;

  // Find HTML nodes by CSS selectors.
  lexbor::collection collection(document, 16);
  document.body().elements_by_class_name(collection, "father");

  auto div = collection.at(0);

  // Create new element and append into div as child.
  auto np = document.create_element("p");

  // Add the attribute class="best" to apply the style from the StyleSheet
  // to the element.
  np.set_attribute("class", "best");

  // Add the attribute style="height: 100px".
  np.set_attribute("style", "height: 100px");

  // When an element is added to the current tree, all styles
  // will be applied according to the rules of precedence.
  div.insert_child(np);

  // Let's see what we got in the end.
  std::cout << "\n\nNew element:\n";
  np.serialize_pretty_to_stdout();

  std::cout << "\n\nHTML after insert new element:\n";
  document.serialize_pretty_to_stdout();

  std::cout << "\n\nStyles of new element after insert to tree:\n";
  if (lexbor::element_style_serialize(np, callback, nullptr) != LXB_STATUS_OK)
    return EXIT_FAILURE;
  std::cout << '\n';

  lexbor::style_destroy(document);

  return EXIT_SUCCESS;
}
