#include "css.h"
#include <cstdint>

static lxb_status_t cb(const lxb_char_t *, size_t, void *) {
  return LXB_STATUS_OK;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  try {
    lexbor::css_parser parser;
    lexbor::css_selectors cache;
    parser.selectors_set(cache);
    auto list = lexbor::css_selectors_parse(
        parser,
        lexbor::string_view(reinterpret_cast<const lxb_char_t *>(data), size));
    if (list.ok()) {
      (void)list.serialize_chain(cb, nullptr);
    }
  } catch (...) {
  }
  return 0;
}
