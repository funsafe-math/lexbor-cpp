#include "css.h"
#include "exception.h"

namespace lexbor {

css_selector_list css_selectors_parse(css_parser &parser, const string_view data) {
  auto *list = lxb_css_selectors_parse(parser.get(), data.data(), data.size());
  return css_selector_list(list);
}

} // namespace lexbor
