#include "css.h"
#include "exception.h"

namespace lexbor {

css_selector_list css_selectors_parse(css_parser &parser,
                                      const string_view data) {
  auto *raw = parser.get();
  const bool memory_preexisting = raw->memory != nullptr;
  auto *list = lxb_css_selectors_parse(raw, data.data(), data.size());
  if (list == nullptr && !memory_preexisting) {
    // lexbor destroys a half-initialized parser->memory on failure but
    // leaves the dangling pointer; drop it so ~css_parser cannot double-free.
    raw->memory = nullptr;
  }
  return css_selector_list(list);
}

} // namespace lexbor
