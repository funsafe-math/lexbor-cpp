#include "css.h"
#include "exception.h"

namespace lexbor {

selector_list css_selectors_parse(css_parser &parser, const string_view data) {
  auto *list = lxb_css_selectors_parse(parser.get(), data.data(), data.size());
  auto status = parser.status();
  if (list == nullptr || status != LXB_STATUS_OK) {
    throw exception(status != LXB_STATUS_OK ? status : LXB_STATUS_ERROR);
  }
  return selector_list(list);
}

} // namespace lexbor
