#include "css.h"
#include <cstring>
#include <iostream>

static lxb_status_t callback(const lxb_char_t *data, size_t len, void *) {
  std::cout.write(reinterpret_cast<const char *>(data), len);
  return LXB_STATUS_OK;
}

int main() {
  static const char *slctrs[] = {
      ":not()",
      "div #hash [refs=i]",
      "div.class",
      "div + .class > #hash ~ :not(a) || [ref=some]:has(:not(div))",
      ":has(div, :not(as, 1%, .class), #hash)",
      ":has(:has(:has(:has(div))))",
      nullptr,
  };

  // Memory for all parsed structures.
  lexbor::css_memory memory;

  // Create parser.
  lexbor::css_parser parser;

  // Bind memory and selectors to the parser so they are not recreated
  // on every parse call.
  parser.memory_set(memory);
  lexbor::css_selectors selectors;
  parser.selectors_set(selectors);

  // Parse and get the list.
  std::cout << "Parse selectors:\n";

  constexpr size_t count = sizeof(slctrs) / sizeof(const char *) - 1;
  lexbor::selector_list lists[count];

  size_t i = 0;
  do {
    std::cout << i + 1 << ") " << slctrs[i] << " -- ";

    try {
      lists[i] = lexbor::css_selectors_parse(parser, slctrs[i]);
    } catch (const lexbor::exception &) {
      std::cout << "failed\n";

      static const lxb_char_t indent[] = "    ";
      (void)lxb_css_log_serialize(parser.log(), callback, nullptr, indent,
                                  sizeof(indent) - 1);
      std::cout << '\n';
      continue;
    }

    if (lxb_css_log_length(parser.log()) != 0) {
      std::cout << "warning\n";

      static const lxb_char_t indent[] = "    ";
      (void)lxb_css_log_serialize(parser.log(), callback, nullptr, indent,
                                  sizeof(indent) - 1);
      std::cout << '\n';
    } else {
      std::cout << "ok\n";
    }
  } while (slctrs[++i] != nullptr);

  // Selector list serialization.
  std::cout << "\nResult:\n";

  i = 0;
  do {
    std::cout << i + 1 << ") ";

    if (lists[i].get() != nullptr) {
      if (lists[i].serialize(callback, nullptr) != LXB_STATUS_OK) return EXIT_FAILURE;
      std::cout << '\n';
    } else {
      std::cout << "-Empty result-\n";
    }
  } while (slctrs[++i] != nullptr);

  // Destroy all selector list memory via the shared memory object.
  return 0;
}
