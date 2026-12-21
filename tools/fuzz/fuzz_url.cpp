#include "url.h"
#include <cstdint>

static lxb_status_t cb(const lxb_char_t *, size_t, void *) {
  return LXB_STATUS_OK;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  try {
    lexbor::url_parser up;
    auto url = lexbor::url::parse(
        up, nullptr,
        lexbor::string_view(reinterpret_cast<const lxb_char_t *>(data), size));
    (void)url.serialize(cb, nullptr);
  } catch (...) {
  }
  return 0;
}
